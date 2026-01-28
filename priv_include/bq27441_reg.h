/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */
#pragma once

// From bq27441-G1 Technical Reference Manual
// Standard Commands
#define COMMAND_CONTROL                 0x00
#define COMMAND_TEMPERATURE             0x02
#define COMMAND_VOLTAGE                 0x04
#define COMMAND_FLAGS                   0x06
#define COMMAND_NOMINAL_AVAILABLE_CAPACITY 0x08
#define COMMAND_FULL_AVAILABLE_CAPACITY 0x0A
#define COMMAND_REMAINING_CAPACITY      0x0C
#define COMMAND_FULL_CHARGE_CAPACITY    0x0E
#define COMMAND_AVERAGE_CURRENT         0x10
#define COMMAND_STANDBY_CURRENT         0x12
#define COMMAND_MAX_LOAD_CURRENT        0x14
#define COMMAND_AVERAGE_POWER           0x18
#define COMMAND_STATE_OF_CHARGE         0x1C
#define COMMAND_INTERNAL_TEMPERATURE    0x1E
#define COMMAND_STATE_OF_HEALTH         0x20
#define COMMAND_REMAINING_CAPACITY_UNFILTERED 0x28
#define COMMAND_REMAINING_CAPACITY_FILTERED 0x2A
#define COMMAND_FULL_CHARGE_CAPACITY_UNFILTERED 0x2C
#define COMMAND_FULL_CHARGE_CAPACITY_FILTERED 0x2E
#define COMMAND_SOC_UNFILTERED          0x30

// Extended Data Commands (Data Memory Access)
#define COMMAND_BLOCK_DATA_CONTROL      0x61
#define COMMAND_DATA_CLASS              0x3E
#define COMMAND_DATA_BLOCK              0x3F
#define COMMAND_BLOCK_DATA              0x40
#define COMMAND_BLOCK_DATA_CHECKSUM     0x60
#define COMMAND_BLOCK_DATA_LEN          0x20 // 32 bytes

// Control() Subcommands
#define CONTROL_CONTROL_STATUS          0x0000
#define CONTROL_DEVICE_TYPE             0x0001
#define CONTROL_FW_VERSION              0x0002
#define CONTROL_DM_CODE                 0x0004
#define CONTROL_PREV_MACWRITE           0x0007
#define CONTROL_CHEM_ID                 0x0008
#define CONTROL_BAT_INSERT              0x000C
#define CONTROL_BAT_REMOVE              0x000D
#define CONTROL_SET_HIBERNATE           0x0011
#define CONTROL_CLEAR_HIBERNATE         0x0012
#define CONTROL_SET_CFGUPDATE           0x0013
#define CONTROL_SHUTDOWN_ENABLE         0x001B
#define CONTROL_SHUTDOWN                0x001C
#define CONTROL_SEALED                  0x0020
#define CONTROL_PULSE_GPIO              0x0023
#define CONTROL_RESET                   0x0041
#define CONTROL_SOFT_RESET              0x0042
#define CONTROL_EXIT_CFG_UPDATE         0x0043
#define CONTROL_EXIT_RESIM              0x0044

// Keys
#define UNSEALKEY1 (0x8000u)
#define UNSEALKEY2 (0x8000u)
#define FULLACCESSKEY (0xffffu)

// Flags
typedef enum {
    OPERATION_STATUS_SEC_SEALED = 0b11,
    OPERATION_STATUS_SEC_UNSEALED = 0b10,
    OPERATION_STATUS_SEC_FULL = 0b01,
} bq27441_operation_status_sec_t;
