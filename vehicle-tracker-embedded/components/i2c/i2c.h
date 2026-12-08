#ifndef I2C_H

#define I2C_H

#include <stddef.h>
#include <stdint.h>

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

    /** ID the bus was initialized with, used to look up its hardware configuration. */
    i2c_bus_id_t id;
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
 * @brief Allocates and initializes the bus identified by @p id, using the hardware configuration owned by the driver
 * layer. Release it with i2c_bus_deinit().
 *
 * @param bus Output parameter that receives the new bus. Must not be null. Unmodified on failure.
 * @param id Bus to initialize.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG on a null pointer or unknown ID, ESP_ERR_NO_MEM when allocation
 * fails, or the driver error.
 */
esp_err_t i2c_bus_init(i2c_bus_t** bus, i2c_bus_id_t id);

/**
 * @brief Releases the bus, frees it and sets @p *bus to null. All devices on the bus must be removed first.
 *
 * @param bus Pointer to the bus to release.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG on a null pointer, ESP_ERR_INVALID_STATE when @p *bus is null, or the
 * driver error (for example when devices remain). On a driver error the bus is kept.
 */
esp_err_t i2c_bus_deinit(i2c_bus_t** bus);

/**
 * @brief Allocates a device and registers it at @p addr on the bus, with the bus clock speed and ACK check enabled.
 * Release it with i2c_device_deinit().
 *
 * @param bus Bus the device is connected to. Must not be null and must outlive the device.
 * @param addr 7-bit device address. Must be in the range 0x00 to 0x7F.
 * @param dev Output parameter that receives the new device. Must not be null. Unmodified on failure.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG on a null pointer or an address outside the 7-bit range,
 * ESP_ERR_NO_MEM when allocation fails, or the driver error.
 */
esp_err_t i2c_device_init(i2c_bus_t* bus, uint8_t addr, i2c_device_t** dev);

/**
 * @brief Removes the device from the bus, frees it and sets @p *dev to null.
 *
 * @param dev Pointer to the device to remove.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG on a null pointer, ESP_ERR_INVALID_STATE when @p *dev is null, or the
 * driver error. On a driver error the device is kept.
 */
esp_err_t i2c_device_deinit(i2c_device_t** dev);

/**
 * @brief Writes @p len bytes to the device. Waits forever: the call blocks until the driver finishes the
 * transaction. Use the _timeout variant to bound the wait.
 *
 * @param dev Target device.
 * @param data Bytes to write. Must not be null.
 * @param len Number of bytes to write. Must be greater than zero.
 * @return ESP_OK when the transaction completes, ESP_ERR_INVALID_ARG on invalid arguments,
 * ESP_ERR_TIMEOUT when the device or bus does not respond in time, ESP_ERR_INVALID_RESPONSE when the device does not
 * acknowledge, or any other ESP-IDF driver error, returned unchanged.
 */
esp_err_t i2c_write(i2c_device_t* dev, const uint8_t* data, size_t len);

/**
 * @brief Reads @p len bytes from the device. Waits forever: the call blocks until the driver finishes the
 * transaction. Use the _timeout variant to bound the wait.
 *
 * @param dev Source device.
 * @param data Buffer that receives the bytes. Must not be null and must hold at least @p len bytes.
 * @param len Number of bytes to read. Must be greater than zero.
 * @return ESP_OK when the transaction completes, ESP_ERR_INVALID_ARG on invalid arguments,
 * ESP_ERR_TIMEOUT when the device or bus does not respond in time, ESP_ERR_INVALID_RESPONSE when the device does not
 * acknowledge, or any other ESP-IDF driver error, returned unchanged.
 */
esp_err_t i2c_read(i2c_device_t* dev, uint8_t* data, size_t len);

/**
 * @brief Writes @p len bytes to the device, failing after @p timeout_ms.
 *
 * @param dev Target device.
 * @param data Bytes to write. Must not be null.
 * @param len Number of bytes to write. Must be greater than zero.
 * @param timeout_ms Maximum time to wait for the transaction, in milliseconds. -1 waits forever; values below -1 are invalid.
 * @return Same error codes as i2c_write().
 */
esp_err_t i2c_write_timeout(i2c_device_t* dev, const uint8_t* data, size_t len, int timeout_ms);

/**
 * @brief Reads @p len bytes from the device, failing after @p timeout_ms.
 *
 * @param dev Source device.
 * @param data Buffer that receives the bytes. Must not be null and must hold at least @p len bytes.
 * @param len Number of bytes to read. Must be greater than zero.
 * @param timeout_ms Maximum time to wait for the transaction, in milliseconds. -1 waits forever; values below -1 are invalid.
 * @return Same error codes as i2c_read().
 */
esp_err_t i2c_read_timeout(i2c_device_t* dev, uint8_t* data, size_t len, int timeout_ms);

#endif
