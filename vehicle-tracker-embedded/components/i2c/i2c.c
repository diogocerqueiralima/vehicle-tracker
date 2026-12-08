#include <stdint.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"

#include "i2c.h"

/**
 * @brief Hardware configuration of one bus, owned by the driver layer. Never exposed through i2c.h.
 */
typedef struct
{
    /** I2C hardware port. */
    i2c_port_num_t port;

    /** GPIO used for SDA. */
    gpio_num_t sda_gpio;

    /** GPIO used for SCL. */
    gpio_num_t scl_gpio;

    /** Bus clock speed in Hz. */
    uint32_t clk_speed_hz;
} i2c_bus_config_t;

/**
 * @brief Hardware configuration for each bus ID. Indexed by i2c_bus_id_t.
 */
static const i2c_bus_config_t bus_configs[] = {
    [I2C_BUS_BOARD] = {
        .port = I2C_NUM_0,
        .sda_gpio = GPIO_NUM_21,
        .scl_gpio = GPIO_NUM_22,
        .clk_speed_hz = 400000,
    },
};

esp_err_t i2c_bus_init(i2c_bus_t* bus, i2c_bus_id_t id)
{
    // 1. Reject a null output pointer or an ID outside the configuration table.
    if (bus == NULL || (size_t)id >= sizeof(bus_configs) / sizeof(bus_configs[0])) {
        return ESP_ERR_INVALID_ARG;
    }

    // 2. Look up the hardware configuration for this bus ID.
    const i2c_bus_config_t* cfg = &bus_configs[id];

    // 3. Build the ESP-IDF bus configuration from it.
    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = cfg->port,
        .sda_io_num = cfg->sda_gpio,
        .scl_io_num = cfg->scl_gpio,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false,
    };

    // 4. Create the ESP-IDF bus. On failure, mark the bus as not initialized and return the error.
    i2c_master_bus_handle_t handle;
    const esp_err_t err = i2c_new_master_bus(&bus_cfg, &handle);
    if (err != ESP_OK) {
        bus->initialized = false;
        return err;
    }

    // 5. Store the handle and the hardware settings in the caller's bus struct.
    bus->handle = handle;
    bus->port = cfg->port;
    bus->sda_gpio = cfg->sda_gpio;
    bus->scl_gpio = cfg->scl_gpio;

    // 6. Mark the bus as initialized and return success.
    bus->initialized = true;
    return ESP_OK;
}

esp_err_t i2c_bus_deinit(i2c_bus_t* bus)
{
    // 1. Reject a null bus.
    if (bus == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // 2. Reject a bus that is not initialized, so the driver never receives a stale handle.
    if (!bus->initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    // 3. Delete the ESP-IDF bus. On failure, keep the bus initialized so the call can be retried.
    const esp_err_t err = i2c_del_master_bus(bus->handle);
    if (err != ESP_OK) {
        return err;
    }

    // 4. Mark the bus as not initialized and return success.
    bus->initialized = false;
    return ESP_OK;
}
