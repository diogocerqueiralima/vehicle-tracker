# I2C Driver Layer

## Overview

This document defines the interface of the I2C part of the drivers layer in the `vehicle-tracker-embedded` firmware. The I2C driver layer is the only place in the firmware that talks to I2C hardware directly. Upper layers use it through the interface below, so they do not need to know about bus registers, pin numbers or device addresses.

## I2C basics

I2C (Inter-Integrated Circuit) is a synchronous, serial bus that connects one or more chips on a shared two-wire connection.

- **SDA (serial data):** carries the data bits, in both directions.
- **SCL (serial clock):** carries the clock. The master drives it, so the receiver knows when each bit is valid.

Devices play one of two roles:

- **Master:** generates the clock and starts every transaction. The firmware's I2C bus is a master.
- **Slave:** responds only when addressed. Each slave has a 7-bit address that the master sends at the start of a transaction.

A transaction works like this:

1. The master sends a **start condition** (SDA goes low while SCL is high).
2. The master sends the 7-bit address followed by a **read/write bit** (0 = write, 1 = read).
3. The addressed slave answers with an **ACK** bit (SDA low). If no slave answers, the master gets a **NACK** (SDA stays high) and the transaction fails.
4. Data is sent one byte at a time, and the receiver acknowledges each byte.
5. The master ends with a **stop condition** (SDA goes high while SCL is high).

A **repeated start** is a new start condition sent before a stop. It lets the master write a register address and then read the value without releasing the bus.

Standard mode runs at 100 kHz, fast mode at 400 kHz and fast-mode plus at 1 MHz.

## Interface

All functions return `esp_err_t`. Every device is reached through a device handle, which is created on a bus and stores the device's 7-bit address.

### Types

- `i2c_bus_t`: state of an initialized I2C bus, declared as `typedef struct { ... } i2c_bus_t;` in `i2c.h`. Upper layers must not access its fields. The struct holds:
  - the ESP-IDF bus handle (`i2c_master_bus_handle_t`) used by the driver calls;
  - the port number and the SDA and SCL pins, copied from the driver's hardware configuration;
  - the initialization state (`initialized`), used to return `ESP_ERR_INVALID_STATE` after `i2c_bus_deinit`.
- `i2c_device_t`: state of a device registered on a bus, declared as `typedef struct { ... } i2c_device_t;` in `i2c.h`. Upper layers must not access its fields. The struct holds:
  - the bus it belongs to (`i2c_bus_t *bus`);
  - the device's 7-bit address (`addr`);
  - the ESP-IDF device handle (`i2c_master_dev_handle_t`) used by the driver calls.

### Functions

- `esp_err_t i2c_bus_init(i2c_bus_t *bus, i2c_bus_id_t id)`: initializes the bus identified by `id`, using the hardware configuration owned by the driver layer, and writes the result to `bus`.
- `esp_err_t i2c_bus_deinit(i2c_bus_t *bus)`: releases the bus and its resources. All devices on the bus must be removed first.
- `esp_err_t i2c_device_init(i2c_bus_t *bus, uint8_t addr, i2c_device_t *dev)`: registers the device at `addr` on the bus and writes the result to `dev`.
- `esp_err_t i2c_device_deinit(i2c_device_t *dev)`: removes the device from the bus and releases its resources.
- `esp_err_t i2c_write(i2c_device_t *dev, const uint8_t *data, size_t len)`: writes `len` bytes to the device. Uses the default timeout.
- `esp_err_t i2c_read(i2c_device_t *dev, uint8_t *data, size_t len)`: reads `len` bytes from the device. Uses the default timeout.
- `esp_err_t i2c_write_timeout(i2c_device_t *dev, const uint8_t *data, size_t len, uint32_t timeout_ms)`: writes `len` bytes to the device, failing with `ESP_ERR_TIMEOUT` after `timeout_ms`.
- `esp_err_t i2c_read_timeout(i2c_device_t *dev, uint8_t *data, size_t len, uint32_t timeout_ms)`: reads `len` bytes from the device, failing with `ESP_ERR_TIMEOUT` after `timeout_ms`.

### Errors

- `ESP_OK`: the transaction completed.
- `ESP_ERR_INVALID_ARG`: a null pointer, zero length or an address outside the 7-bit range.
- `ESP_ERR_INVALID_STATE`: the bus is not initialized or has been deinitialized.
- `ESP_ERR_TIMEOUT`: the bus or device did not respond in time.
- `ESP_FAIL`: the device did not acknowledge or the bus reported an error.

### Usage

```c
i2c_bus_t bus;
ESP_ERROR_CHECK(i2c_bus_init(&bus, I2C_BUS_BOARD));

i2c_device_t dev;
ESP_ERROR_CHECK(i2c_device_init(&bus, 0x48, &dev));

uint8_t reg = 0x00;
uint8_t value;
ESP_ERROR_CHECK(i2c_write(&dev, &reg, 1));
esp_err_t err = i2c_read(&dev, &value, 1);
```

## Bus configuration

Buses are identified by an ID, not by a hardware port. The ID is the only bus detail upper layers see. The driver maps it to the port and pins in its own configuration table.

```c
typedef enum {
    I2C_BUS_BOARD = 0,   // the only bus used on the T-SIM7600G
} i2c_bus_id_t;

static const i2c_bus_config_t bus_configs[] = {
    [I2C_BUS_BOARD] = {
        .port = I2C_NUM_0,
        .sda_gpio = 21,
        .scl_gpio = 22,
        .clk_speed_hz = 400000,
    },
};
```

- **Port:** `I2C_NUM_0`.
- **SDA:** GPIO 21. **SCL:** GPIO 22.
- **Clock speed:** 400 kHz (fast mode). Both devices below support it, so the bus runs at the highest speed they share.
- **Default timeout:** 100 ms per transaction.

## Devices

| Device | Function | 7-bit address |
|---|---|---|
| SSD1306 | OLED display | `0x3C` |
| ADXL345 | Accelerometer | `0x53` |

## References

- [ESP-IDF I2C API reference (stable)](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/i2c.html)
