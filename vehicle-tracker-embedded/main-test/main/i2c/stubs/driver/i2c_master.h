#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"

// Host-test stub: declares the subset of the ESP-IDF i2c_master API used by the driver layer.
// i2c_new_master_bus and i2c_del_master_bus are fakes defined in i2c_test.c that record their arguments and return a
// configurable result.

typedef int i2c_port_num_t;
typedef struct i2c_master_bus_t* i2c_master_bus_handle_t;
typedef struct i2c_master_dev_t* i2c_master_dev_handle_t;

#define I2C_NUM_0 0
#define I2C_CLK_SRC_DEFAULT 0

typedef struct
{
    i2c_port_num_t i2c_port;
    gpio_num_t sda_io_num;
    gpio_num_t scl_io_num;
    int clk_source;
    uint8_t glitch_ignore_cnt;
    struct
    {
        uint32_t enable_internal_pullup : 1;
    } flags;
} i2c_master_bus_config_t;

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t* bus_config, i2c_master_bus_handle_t* ret_bus_handle);
esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t bus_handle);
