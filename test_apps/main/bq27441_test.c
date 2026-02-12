/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "unity.h"
#include "string.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "bq27441.h"

#define I2C_MASTER_SCL_IO          GPIO_NUM_6         /*!< gpio number for I2C master clock */
#define I2C_MASTER_SDA_IO          GPIO_NUM_7         /*!< gpio number for I2C master data  */

#define TEST_MEMORY_LEAK_FIRST_THRESHOLD (-110)

static i2c_bus_handle_t i2c_bus = NULL;
static bq27441_handle_t bq27441 = NULL;

static const char *TAG = "bq27441_test";

static void test_bq27441_init()
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 400 * 1000,
    };
    i2c_bus = i2c_bus_create(I2C_NUM_0, &conf);

    // Default to 2000mAh for basic test as requested by user
    static bq27441_config_params_t params = {
        .design_cap = 2000,
        .design_energy = 2000 * 3.7,
        .full_charge_cap = 2000,
    };

    bq27441_config_t bq27441_cfg = {
        .i2c_bus = i2c_bus,
        .params = &params,
    };
    bq27441 = bq27441_create(&bq27441_cfg);
    TEST_ASSERT_NOT_NULL(bq27441);
}

static void test_bq27441_deinit()
{
    TEST_ASSERT(bq27441_delete(bq27441) == ESP_OK);
    bq27441 = NULL;
    TEST_ASSERT(i2c_bus_delete(&i2c_bus) == ESP_OK);
}

static void test_bq27441_print_info(bq27441_handle_t bqHandle)
{
    uint16_t vol = bq27441_get_voltage(bqHandle);
    int16_t current = bq27441_get_avg_current(bqHandle);
    uint16_t rc = bq27441_get_remaining_capacity(bqHandle);
    uint16_t full_cap = bq27441_get_full_charge_capacity(bqHandle);
    uint16_t temp = bq27441_get_temperature(bqHandle) / 10 - 273; // Convert from 0.1K to Celsius
    uint16_t soc = bq27441_get_state_of_charge(bqHandle);
    uint16_t dev_type = bq27441_get_device_type(bqHandle);

    ESP_LOGI(TAG, "电池信息 - 类型: %04x, 电压: %dmV, 平均电流: %dmA, 剩余容量: %dmAh, 满充容量: %dmAh, 温度: %dC, SOC: %d%%",
             dev_type, vol, current, rc, full_cap, temp, soc);
}

TEST_CASE("bq27441 basic information query test", "[voltage][percent][charge_rate]")
{
    test_bq27441_init();
    test_bq27441_print_info(bq27441);
    test_bq27441_deinit();
}

TEST_CASE("bq27441 custom capacity init test", "[capacity]")
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 400 * 1000,
    };
    i2c_bus = i2c_bus_create(I2C_NUM_0, &conf);

    bq27441_config_params_t params = {
        .design_cap = 2000, // 2000 mAh
        .design_energy = 2000 * 3.7, // 7400 mWh
        .full_charge_cap = 2000,
    };

    bq27441_config_t bq27441_cfg = {
        .i2c_bus = i2c_bus,
        .params = &params,
    };
    
    printf("Testing with custom capacity: 2000mAh\n");
    bq27441 = bq27441_create(&bq27441_cfg);
    TEST_ASSERT_NOT_NULL(bq27441);
    
    test_bq27441_print_info(bq27441);

    test_bq27441_deinit();
}

static size_t before_free_8bit;
static size_t before_free_32bit;

static void check_leak(size_t before_free, size_t after_free, ssize_t threshold, const char *type)
{
    ssize_t delta = after_free - before_free;
    printf("MALLOC_CAP_%s: Before %u bytes free, After %u bytes free (delta %d)\n", type, before_free, after_free, delta);
    if (!(delta >= threshold)) {
        ESP_LOGE(TAG, "Memory leak detected, delta: %d bytes, threshold: %d bytes", delta, threshold);
    }
}

void setUp(void)
{
    before_free_8bit = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    before_free_32bit = heap_caps_get_free_size(MALLOC_CAP_32BIT);
}

void tearDown(void)
{
    ssize_t threshold = TEST_MEMORY_LEAK_FIRST_THRESHOLD;
    static bool is_first = true;
    if (is_first) {
        is_first = false;
    } else {
        threshold = 0;
    }
    size_t after_free_8bit = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    size_t after_free_32bit = heap_caps_get_free_size(MALLOC_CAP_32BIT);
    check_leak(before_free_8bit, after_free_8bit, threshold, "8BIT");
    check_leak(before_free_32bit, after_free_32bit, threshold, "32BIT");
}

void app_main(void)
{
    printf("BQ27441 TEST \n");
    unity_run_menu();
}
