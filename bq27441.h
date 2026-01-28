/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "i2c_bus.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t design_cap;
    uint16_t full_charge_cap;
    uint16_t design_energy;
} bq27441_config_params_t;

typedef struct {
    i2c_bus_handle_t i2c_bus;
    const bq27441_config_params_t *params; // Optional initial parameters
} bq27441_config_t;

typedef void *bq27441_handle_t;

/**
 * @brief Create a new BQ27441 handle
 * @param config[in] Configuration structure
 * @return bq27441_handle_t Handle or NULL
 */
bq27441_handle_t bq27441_create(const bq27441_config_t *config);

/**
 * @brief Delete a BQ27441 handle
 * @param bq_handle[in] Handle
 * @return ESP_OK if successful
 */
esp_err_t bq27441_delete(bq27441_handle_t bq_handle);

/**
 * @brief Get device type (ID)
 * @param bq_handle[in] Handle
 * @return Device Type (e.g. 0x0421)
 */
uint16_t bq27441_get_device_type(bq27441_handle_t bq_handle);

/**
 * @brief Get voltage in mV
 */
uint16_t bq27441_get_voltage(bq27441_handle_t bq_handle);

/**
 * @brief Get average current in mA
 */
int16_t bq27441_get_avg_current(bq27441_handle_t bq_handle);

/**
 * @brief Get state of charge in %
 */
uint16_t bq27441_get_state_of_charge(bq27441_handle_t bq_handle);

/**
 * @brief Get full charge capacity in mAh
 */
uint16_t bq27441_get_full_charge_capacity(bq27441_handle_t bq_handle);

/**
 * @brief Get remaining capacity in mAh
 */
uint16_t bq27441_get_remaining_capacity(bq27441_handle_t bq_handle);

/**
 * @brief Get temperature in 0.1K
 */
uint16_t bq27441_get_temperature(bq27441_handle_t bq_handle);

#ifdef __cplusplus
}
#endif
