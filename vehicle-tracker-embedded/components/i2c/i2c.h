#ifndef I2C_H

#define I2C_H

#include <stddef.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_err.h"

/**
 * @brief Identifies an I2C bus. Upper layers use the ID only; the driver maps it to a hardware port and pins.
 */
typedef enum
{
    /** The only bus used on the T-SIM7600G (port 0, SDA GPIO 21, SCL GPIO 22, 400 kHz). */
    I2C_BUS_BOARD = 0,
} i2c_bus_id_t;

/**
 * @brief State of an initialized I2C bus. Upper layers must not access its fields.
 */
typedef struct
{
    /** ESP-IDF bus handle used by the driver calls. */
    i2c_master_bus_handle_t handle;

    /** Port number, copied from the hardware configuration. */
    i2c_port_num_t port;

    /** SDA GPIO, copied from the hardware configuration. */
    gpio_num_t sda_gpio;

    /** SCL GPIO, copied from the hardware configuration. */
    gpio_num_t scl_gpio;

    /** True after i2c_bus_init and false after i2c_bus_deinit. Calls on a bus that is not initialized return ESP_ERR_INVALID_STATE. */
    bool initialized;
} i2c_bus_t;

/**
 * @brief State of a device registered on a bus. Upper layers must not access its fields.
 */
typedef struct
{
    /** Bus the device belongs to. */
    i2c_bus_t* bus;

    /** 7-bit device address. */
    uint8_t addr;

    /** ESP-IDF device handle used by the driver calls. */
    i2c_master_dev_handle_t handle;
} i2c_device_t;

/**
 * @brief Initializes the bus identified by @p id, using the hardware configuration owned by the driver layer.
 *
 * @param bus Output parameter that receives the initialized bus. Must not be null.
 * @param id Bus to initialize.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG on a null pointer or unknown ID, or an appropriate error code on failure.
 */
esp_err_t i2c_bus_init(i2c_bus_t* bus, i2c_bus_id_t id);

/**
 * @brief Releases the bus and its resources. All devices on the bus must be removed first.
 *
 * @param bus Bus to release.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG on a null bus, ESP_ERR_INVALID_STATE when the bus is not initialized
 * or still has devices, or an appropriate error code on failure.
 */
esp_err_t i2c_bus_deinit(i2c_bus_t* bus);

/**
 * @brief Registers the device at @p addr on the bus.
 *
 * @param bus Bus the device is connected to.
 * @param addr 7-bit device address. Must be in the range 0x00 to 0x7F.
 * @param dev Output parameter that receives the initialized device. Must not be null.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG on a null pointer or an address outside the 7-bit range,
 * ESP_ERR_INVALID_STATE when the bus is not initialized, or an appropriate error code on failure.
 */
esp_err_t i2c_device_init(i2c_bus_t* bus, uint8_t addr, i2c_device_t* dev);

/**
 * @brief Removes the device from the bus and releases its resources.
 *
 * @param dev Device to remove.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG on a null device, ESP_ERR_INVALID_STATE when the bus is not
 * initialized, or an appropriate error code on failure.
 */
esp_err_t i2c_device_deinit(i2c_device_t* dev);

/**
 * @brief Writes @p len bytes to the device. Uses the default timeout (100 ms).
 *
 * @param dev Target device.
 * @param data Bytes to write. Must not be null.
 * @param len Number of bytes to write. Must be greater than zero.
 * @return ESP_OK when the transaction completes, ESP_ERR_INVALID_ARG on invalid arguments,
 * ESP_ERR_INVALID_STATE when the bus is not initialized or has been deinitialized, ESP_ERR_TIMEOUT when the
 * device or bus does not respond in time, or ESP_FAIL when the device does not acknowledge or the bus reports an error.
 */
esp_err_t i2c_write(i2c_device_t* dev, const uint8_t* data, size_t len);

/**
 * @brief Reads @p len bytes from the device. Uses the default timeout (100 ms).
 *
 * @param dev Source device.
 * @param data Buffer that receives the bytes. Must not be null and must hold at least @p len bytes.
 * @param len Number of bytes to read. Must be greater than zero.
 * @return ESP_OK when the transaction completes, ESP_ERR_INVALID_ARG on invalid arguments,
 * ESP_ERR_INVALID_STATE when the bus is not initialized or has been deinitialized, ESP_ERR_TIMEOUT when the
 * device or bus does not respond in time, or ESP_FAIL when the device does not acknowledge or the bus reports an error.
 */
esp_err_t i2c_read(i2c_device_t* dev, uint8_t* data, size_t len);

/**
 * @brief Writes @p len bytes to the device, failing after @p timeout_ms.
 *
 * @param dev Target device.
 * @param data Bytes to write. Must not be null.
 * @param len Number of bytes to write. Must be greater than zero.
 * @param timeout_ms Maximum time to wait for the transaction, in milliseconds.
 * @return Same error codes as i2c_write().
 */
esp_err_t i2c_write_timeout(i2c_device_t* dev, const uint8_t* data, size_t len, uint32_t timeout_ms);

/**
 * @brief Reads @p len bytes from the device, failing after @p timeout_ms.
 *
 * @param dev Source device.
 * @param data Buffer that receives the bytes. Must not be null and must hold at least @p len bytes.
 * @param len Number of bytes to read. Must be greater than zero.
 * @param timeout_ms Maximum time to wait for the transaction, in milliseconds.
 * @return Same error codes as i2c_read().
 */
esp_err_t i2c_read_timeout(i2c_device_t* dev, uint8_t* data, size_t len, uint32_t timeout_ms);

#endif
