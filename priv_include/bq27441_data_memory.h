/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdint.h>

// Placeholder for BQ27441 Data Memory Map
// BQ27441 uses Class/Block/Offset addressing.
// Currently minimal support.

typedef struct {
    const char *class_name;
    uint8_t class_id;
    uint8_t block_id;
    uint8_t offset;
    const char *type;
} bq27441_data_memory_entry_t;

// Empty table for now as we disabled complex config update
const bq27441_data_memory_entry_t dm_table[] = {
    // Example: Design Capacity is Class 82 (State), Block 0 (offset 0-31), Offset 10
    {"State", 82, 0, 10, "I2"}, 
};
