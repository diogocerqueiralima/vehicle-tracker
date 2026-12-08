#include <stdint.h>
#include <stdlib.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

#include "i2c.h"

static const char* TAG = "i2c";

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

struct i2c_bus
{
    /** ESP-IDF bus handle used by the driver calls. */
    i2c_master_bus_handle_t handle;

    /** ID the bus was initialized with, used to look up its hardware configuration. */
    i2c_bus_id_t id;
};

struct i2c_device
{
    /** Bus the device belongs to. */
    i2c_bus_t* bus;

    /** 7-bit device address. */
    uint8_t addr;

    /** ESP-IDF device handle used by the driver calls. */
    i2c_master_dev_handle_t handle;
};

/** Timeout used by i2c_write() and i2c_read(). The ESP-IDF driver reads -1 as wait forever. */
#define I2C_WAIT_FOREVER (-1)

/**
 * Pulses on SDA or SCL shorter than this many I2C source clock cycles are filtered out as noise. 7 is the typical value
 * given by the ESP-IDF documentation.
 */
#define I2C_GLITCH_IGNORE_COUNT 7

/** Highest 7-bit device address. */
#define I2C_MAX_ADDR 0x7F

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

esp_err_t i2c_bus_init(i2c_bus_t** bus, i2c_bus_id_t id)
{
    // 1. Reject a null output pointer or an ID outside the configuration table.
    if (bus == nullptr || (size_t)id >= sizeof(bus_configs) / sizeof(bus_configs[0])) {
        return ESP_ERR_INVALID_ARG;
    }

    // 2. Look up the hardware configuration for this bus ID.
    const i2c_bus_config_t* cfg = &bus_configs[id];

    // 3. Allocate the bus struct before touching the hardware, so there is nothing to undo if it fails.
    i2c_bus_t* new_bus = malloc(sizeof(*new_bus));
    if (new_bus == nullptr) {
        ESP_LOGE(TAG, "No memory for bus %d", (int)id);
        return ESP_ERR_NO_MEM;
    }

    // 4. Build the ESP-IDF bus configuration.
    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = cfg->port,
        .sda_io_num = cfg->sda_gpio,
        .scl_io_num = cfg->scl_gpio,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = I2C_GLITCH_IGNORE_COUNT,
        .flags.enable_internal_pullup = false,
    };

    // 5. Create the ESP-IDF bus. On failure, free the struct and leave the output unmodified.
    const esp_err_t err = i2c_new_master_bus(&bus_cfg, &new_bus->handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create bus on port %d: %s", (int)cfg->port, esp_err_to_name(err));
        free(new_bus);
        return err;
    }

    // 6. Store the bus ID and hand the bus to the caller.
    new_bus->id = id;
    *bus = new_bus;
    ESP_LOGI(TAG, "Bus on port %d initialized (SDA %d, SCL %d)", (int)cfg->port, (int)cfg->sda_gpio, (int)cfg->scl_gpio);
    return ESP_OK;
}

esp_err_t i2c_bus_deinit(i2c_bus_t** bus)
{
    // 1. Reject a null pointer.
    if (bus == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    // 2. Reject a bus that was never initialized or was already released.
    if (*bus == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    // 3. Delete the ESP-IDF bus. On failure, keep the object so the call can be retried.
    const esp_err_t err = i2c_del_master_bus((*bus)->handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to delete bus on port %d: %s", (int)bus_configs[(*bus)->id].port, esp_err_to_name(err));
        return err;
    }

    // 4. Free the struct and clear the caller's pointer.
    ESP_LOGI(TAG, "Bus on port %d released", (int)bus_configs[(*bus)->id].port);
    free(*bus);
    *bus = nullptr;
    return ESP_OK;
}

esp_err_t i2c_device_init(i2c_bus_t* bus, uint8_t addr, i2c_device_t** dev)
{
    // 1. Reject null pointers and addresses outside the 7-bit range.
    if (bus == nullptr || dev == nullptr || addr > I2C_MAX_ADDR) {
        return ESP_ERR_INVALID_ARG;
    }

    // 2. Look up the bus configuration, which defines the clock speed of its devices.
    const i2c_bus_config_t* cfg = &bus_configs[bus->id];

    // 3. Allocate the device struct.
    i2c_device_t* new_dev = malloc(sizeof(*new_dev));
    if (new_dev == nullptr) {
        ESP_LOGE(TAG, "No memory for device 0x%02X", addr);
        return ESP_ERR_NO_MEM;
    }

    // 4. Register the device with the ACK check enabled, so a missing device is reported.
    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = addr,
        .scl_speed_hz = cfg->clk_speed_hz,
        .flags.disable_ack_check = false,
    };
    const esp_err_t err = i2c_master_bus_add_device(bus->handle, &dev_cfg, &new_dev->handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add device 0x%02X: %s", addr, esp_err_to_name(err));
        free(new_dev);
        return err;
    }

    // 5. Store the device state and hand the device to the caller.
    new_dev->bus = bus;
    new_dev->addr = addr;
    *dev = new_dev;
    ESP_LOGI(TAG, "Device 0x%02X added", addr);
    return ESP_OK;
}

esp_err_t i2c_device_deinit(i2c_device_t** dev)
{
    // 1. Reject a null pointer.
    if (dev == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    // 2. Reject a device that was never initialized or was already removed.
    if (*dev == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    // 3. Remove the device from the bus. On failure, keep the object so the call can be retried.
    const esp_err_t err = i2c_master_bus_rm_device((*dev)->handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to remove device 0x%02X: %s", (*dev)->addr, esp_err_to_name(err));
        return err;
    }

    // 4. Free the struct and clear the caller's pointer.
    ESP_LOGI(TAG, "Device 0x%02X removed", (*dev)->addr);
    free(*dev);
    *dev = nullptr;
    return ESP_OK;
}

esp_err_t i2c_write(i2c_device_t* dev, const uint8_t* data, size_t len)
{
    return i2c_write_timeout(dev, data, len, I2C_WAIT_FOREVER);
}

esp_err_t i2c_read(i2c_device_t* dev, uint8_t* data, size_t len)
{
    return i2c_read_timeout(dev, data, len, I2C_WAIT_FOREVER);
}

esp_err_t i2c_write_timeout(i2c_device_t* dev, const uint8_t* data, size_t len, int timeout_ms)
{
    // -1 means wait forever in the driver; any other negative value is invalid.
    if (dev == nullptr || data == nullptr || len == 0 || timeout_ms < -1) {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t err = i2c_master_transmit(dev->handle, data, len, timeout_ms);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "Write on device 0x%02X failed: %s", dev->addr, esp_err_to_name(err));
    }
    return err;
}

esp_err_t i2c_read_timeout(i2c_device_t* dev, uint8_t* data, size_t len, int timeout_ms)
{
    // -1 means wait forever in the driver; any other negative value is invalid.
    if (dev == nullptr || data == nullptr || len == 0 || timeout_ms < -1) {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t err = i2c_master_receive(dev->handle, data, len, timeout_ms);
    if (err != ESP_OK) {
        ESP_LOGD(TAG, "Read on device 0x%02X failed: %s", dev->addr, esp_err_to_name(err));
    }
    return err;
}
