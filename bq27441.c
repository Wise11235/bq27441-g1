/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_check.h"
#include "bq27441.h"
#include "priv_include/bq27441_reg.h"
#include "priv_include/bq27441_data_memory.h"

static const char *TAG = "bq27441";

// device addr
#define BQ27441_I2C_ADDRESS 0x55
// device id for BQ27441-G1A
#define BQ27441_DEVICE_ID 0x0421

#define delay_ms(x) vTaskDelay(pdMS_TO_TICKS(x))

#define PRINT_ERROR(err) \
    if (err != ESP_OK) { \
        ESP_LOGE(TAG, "(%s:%d) 错误: %s", __func__, __LINE__, esp_err_to_name(err)); \
    }

typedef struct {
    i2c_bus_device_handle_t i2c_device_handle;
} bq27441_data_t;

static uint16_t bq27441_read_u16(bq27441_handle_t bq_handle, uint8_t address)
{
    ESP_RETURN_ON_FALSE(bq_handle, 0, TAG, "句柄无效");
    bq27441_data_t *bq_data = (bq27441_data_t *)bq_handle;
    uint16_t buf = 0;

    esp_err_t res = i2c_bus_read_bytes(bq_data->i2c_device_handle, address, 2, (uint8_t *)&buf);
    PRINT_ERROR(res);
    return buf;
}

static esp_err_t bq27441_control(bq27441_handle_t bq_handle, uint16_t control)
{
    bq27441_data_t *bq_data = (bq27441_data_t *)bq_handle;
    // Control command is little endian
    uint8_t buffer[2];
    buffer[0] = control & 0xFF;
    buffer[1] = (control >> 8) & 0xFF;
    esp_err_t res = i2c_bus_write_bytes(bq_data->i2c_device_handle, COMMAND_CONTROL, 2, buffer);
    PRINT_ERROR(res);
    return res;
}

static esp_err_t bq27441_unseal(bq27441_handle_t bq_handle)
{
    // Write unseal key twice
    ESP_RETURN_ON_ERROR(bq27441_control(bq_handle, UNSEALKEY1), TAG, "Failed to send UNSEALKEY1");
    ESP_RETURN_ON_ERROR(bq27441_control(bq_handle, UNSEALKEY2), TAG, "Failed to send UNSEALKEY2");
    return ESP_OK;
}

static esp_err_t bq27441_set_config_update_mode(bq27441_handle_t bq_handle, bool enter)
{
    uint16_t flags = 0;
    int timeout = 50;

    if (enter) {
        ESP_RETURN_ON_ERROR(bq27441_control(bq_handle, CONTROL_SET_CFGUPDATE), TAG, "Failed to set CFGUPDATE");
        do {
            delay_ms(50);
            flags = bq27441_read_u16(bq_handle, COMMAND_FLAGS);
            if (flags & 0x0010) return ESP_OK; // CFGUPMODE bit 4
        } while (timeout-- > 0);
        return ESP_ERR_TIMEOUT;
    } else {
        ESP_RETURN_ON_ERROR(bq27441_control(bq_handle, CONTROL_SOFT_RESET), TAG, "Failed to SOFT_RESET");
        do {
            delay_ms(50);
            flags = bq27441_read_u16(bq_handle, COMMAND_FLAGS);
            if (!(flags & 0x0010)) return ESP_OK;
        } while (timeout-- > 0);
        return ESP_ERR_TIMEOUT;
    }
}

static esp_err_t bq27441_write_extended_data(bq27441_handle_t bq_handle, uint8_t class_id, uint8_t offset, uint8_t *data, uint8_t len)
{
    bq27441_data_t *bq_data = (bq27441_data_t *)bq_handle;
    uint8_t block_buffer[32];
    uint8_t checksum = 0;
    uint8_t old_checksum = 0;
    uint8_t temp_byte = 0;
    
    // Enable Block Data Control
    temp_byte = 0x00;
    ESP_RETURN_ON_ERROR(i2c_bus_write_bytes(bq_data->i2c_device_handle, COMMAND_BLOCK_DATA_CONTROL, 1, &temp_byte), TAG, "Failed to enable block data");
    
    // Set Class ID
    ESP_RETURN_ON_ERROR(i2c_bus_write_bytes(bq_data->i2c_device_handle, COMMAND_DATA_CLASS, 1, &class_id), TAG, "Failed to set class ID");
    
    // Set Block Offset (0 for 0-31, 1 for 32-63)
    uint8_t block = offset / 32;
    ESP_RETURN_ON_ERROR(i2c_bus_write_bytes(bq_data->i2c_device_handle, COMMAND_DATA_BLOCK, 1, &block), TAG, "Failed to set block");
    
    // Read Block Data
    ESP_RETURN_ON_ERROR(i2c_bus_read_bytes(bq_data->i2c_device_handle, COMMAND_BLOCK_DATA, 32, block_buffer), TAG, "Failed to read block data");
    
    // Read Old Checksum
    ESP_RETURN_ON_ERROR(i2c_bus_read_bytes(bq_data->i2c_device_handle, COMMAND_BLOCK_DATA_CHECKSUM, 1, &old_checksum), TAG, "Failed to read checksum");
    
    // Modify Data
    uint8_t start_index = offset % 32;
    for (int i = 0; i < len; i++) {
        if (start_index + i < 32) {
            block_buffer[start_index + i] = data[i];
        }
    }
    
    // Calculate New Checksum
    uint8_t sum = 0;
    for (int i = 0; i < 32; i++) {
        sum += block_buffer[i];
    }
    checksum = 255 - sum;
    
    // Write Block Data
    ESP_RETURN_ON_ERROR(i2c_bus_write_bytes(bq_data->i2c_device_handle, COMMAND_BLOCK_DATA, 32, block_buffer), TAG, "Failed to write block data");
    
    // Write New Checksum
    ESP_RETURN_ON_ERROR(i2c_bus_write_bytes(bq_data->i2c_device_handle, COMMAND_BLOCK_DATA_CHECKSUM, 1, &checksum), TAG, "Failed to write checksum");
    
    return ESP_OK;
}

static esp_err_t bq27441_set_configuration(bq27441_handle_t bq_handle, const bq27441_config_params_t *params)
{
    if (!params) return ESP_OK;

    ESP_LOGI(TAG, "Configuring BQ27441: Design Cap=%d, Energy=%d", params->design_cap, params->design_energy);
    
    ESP_RETURN_ON_ERROR(bq27441_unseal(bq_handle), TAG, "Failed to unseal");
    ESP_RETURN_ON_ERROR(bq27441_set_config_update_mode(bq_handle, true), TAG, "Failed to enter update mode");
    
    uint8_t data[4];
    
    if (params->design_cap > 0) {
        data[0] = (params->design_cap >> 8) & 0xFF;
        data[1] = params->design_cap & 0xFF;
        ESP_RETURN_ON_ERROR(bq27441_write_extended_data(bq_handle, 82, 10, data, 2), TAG, "Failed to set Design Capacity");
    }
    
    if (params->design_energy > 0) {
        data[0] = (params->design_energy >> 8) & 0xFF;
        data[1] = params->design_energy & 0xFF;
        ESP_RETURN_ON_ERROR(bq27441_write_extended_data(bq_handle, 82, 12, data, 2), TAG, "Failed to set Design Energy");
    }

    ESP_RETURN_ON_ERROR(bq27441_set_config_update_mode(bq_handle, false), TAG, "Failed to exit update mode");
    
    return ESP_OK;
}

uint16_t bq27441_get_device_type(bq27441_handle_t bq_handle)
{
    uint16_t devid = 0;
    bq27441_control(bq_handle, CONTROL_DEVICE_TYPE);
    delay_ms(15);
    devid = bq27441_read_u16(bq_handle, COMMAND_CONTROL);
    return devid;
}

bq27441_handle_t bq27441_create(const bq27441_config_t *config)
{
    ESP_RETURN_ON_FALSE(config != NULL, NULL, TAG, "配置无效");
    ESP_RETURN_ON_FALSE(config->i2c_bus != NULL, NULL, TAG, "i2c总线无效");

    bq27441_data_t *handle = (bq27441_data_t *)calloc(1, sizeof(bq27441_data_t));
    if (!handle) {
        ESP_LOGE(TAG, "内存分配失败");
        return NULL;
    }
    handle->i2c_device_handle = i2c_bus_device_create(config->i2c_bus, BQ27441_I2C_ADDRESS, 0);
    if (handle->i2c_device_handle == NULL) {
        ESP_LOGE(TAG, "i2c总线设备创建失败");
        goto err;
    }

    // Check Device ID
    uint16_t data = bq27441_get_device_type(handle);
    ESP_LOGI(TAG, "设备ID: %04x", data);
    
    // Allow G1A (0x0421) and others. Warning if not match but proceed for now.
    if (data != BQ27441_DEVICE_ID) {
        ESP_LOGW(TAG, "设备ID不匹配: %04x (期望 0x0421)", data);
    }

    // Initialize config if needed
    if (config->params) {
        ESP_LOGI(TAG, "配置 BQ27441 参数...");
        esp_err_t err = bq27441_set_configuration(handle, config->params);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "配置失败: %s", esp_err_to_name(err));
            // Optional: goto err; or just warn
        }
    }

    ESP_LOGI(TAG, "BQ27441 初始化完成");

    return handle;
err:
    if (handle->i2c_device_handle) {
        i2c_bus_device_delete(&handle->i2c_device_handle);
    }
    free(handle);
    return NULL;
}

esp_err_t bq27441_delete(bq27441_handle_t bq_handle)
{
    ESP_RETURN_ON_FALSE(bq_handle, ESP_ERR_INVALID_ARG, TAG, "句柄无效");
    bq27441_data_t *bq_data = (bq27441_data_t *)bq_handle;

    if (bq_data->i2c_device_handle) {
        ESP_RETURN_ON_ERROR(i2c_bus_device_delete(&bq_data->i2c_device_handle), TAG, "删除i2c设备失败");
    }
    free(bq_handle);
    return ESP_OK;
}

uint16_t bq27441_get_voltage(bq27441_handle_t bq_handle)
{
    return bq27441_read_u16(bq_handle, COMMAND_VOLTAGE);
}

int16_t bq27441_get_avg_current(bq27441_handle_t bq_handle)
{
    return (int16_t)bq27441_read_u16(bq_handle, COMMAND_AVERAGE_CURRENT);
}

uint16_t bq27441_get_state_of_charge(bq27441_handle_t bq_handle)
{
    return bq27441_read_u16(bq_handle, COMMAND_STATE_OF_CHARGE);
}

uint16_t bq27441_get_full_charge_capacity(bq27441_handle_t bq_handle)
{
    return bq27441_read_u16(bq_handle, COMMAND_FULL_CHARGE_CAPACITY);
}

uint16_t bq27441_get_remaining_capacity(bq27441_handle_t bq_handle)
{
    return bq27441_read_u16(bq_handle, COMMAND_REMAINING_CAPACITY);
}

uint16_t bq27441_get_temperature(bq27441_handle_t bq_handle)
{
    return bq27441_read_u16(bq_handle, COMMAND_TEMPERATURE);
}
