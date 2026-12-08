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

Both types are opaque: `i2c.h` declares them and `i2c.c` defines them. Upper layers hold pointers only, created by the init functions.

- `i2c_bus_t`: an initialized I2C bus.
- `i2c_device_t`: a device registered on a bus.

### Functions

- `esp_err_t i2c_bus_init(i2c_bus_t **bus, i2c_bus_id_t id)`: allocates and initializes the bus identified by `id`, using the hardware configuration owned by the driver layer, and writes its address to `*bus`.
- `esp_err_t i2c_bus_deinit(i2c_bus_t **bus)`: releases and frees the bus and sets `*bus` to `NULL`. All devices on the bus must be removed first.
- `esp_err_t i2c_device_init(i2c_bus_t *bus, uint8_t addr, i2c_device_t **dev)`: allocates a device, registers it at `addr` on the bus and writes its address to `*dev`. The device uses a 7-bit address, the bus clock speed and has the ACK check enabled.
- `esp_err_t i2c_device_deinit(i2c_device_t **dev)`: removes the device from the bus, frees it and sets `*dev` to `NULL`.
- `esp_err_t i2c_write(i2c_device_t *dev, const uint8_t *data, size_t len)`: writes `len` bytes to the device. Waits forever.
- `esp_err_t i2c_read(i2c_device_t *dev, uint8_t *data, size_t len)`: reads `len` bytes from the device. Waits forever.
- `esp_err_t i2c_write_timeout(i2c_device_t *dev, const uint8_t *data, size_t len, int timeout_ms)`: writes `len` bytes to the device, failing with `ESP_ERR_TIMEOUT` after `timeout_ms`.
- `esp_err_t i2c_read_timeout(i2c_device_t *dev, uint8_t *data, size_t len, int timeout_ms)`: reads `len` bytes from the device, failing with `ESP_ERR_TIMEOUT` after `timeout_ms`.

`i2c_write` and `i2c_read` have no time limit: the call blocks until the driver finishes the transaction, so a stuck bus can hang the calling task. Use the `_timeout` variants where the wait must be bounded.

A `timeout_ms` of `-1` waits forever. Values below `-1` return `ESP_ERR_INVALID_ARG`.

### Ownership

The init functions allocate the objects and the deinit functions free them. A failed init allocates nothing for the caller and leaves the output unmodified. A failed deinit keeps the object, so the call can be retried.

Remove all devices before the bus. Do not deinitialize a device or bus while another task is using it, and do not keep copies of a pointer after its deinit.

### Errors

- `ESP_OK`: the call succeeded.
- `ESP_ERR_INVALID_ARG`: a null pointer, zero length, an unknown bus ID, a timeout below `-1` or an address outside the 7-bit range.
- `ESP_ERR_INVALID_STATE`: a deinit function was called with `*bus` or `*dev` equal to `NULL`.
- `ESP_ERR_NO_MEM`: an init function could not allocate memory.
- `ESP_ERR_TIMEOUT`: a transfer got no response from the bus or device in time.
- `ESP_ERR_INVALID_RESPONSE`: the device did not acknowledge (NACK) a transfer.

All functions return ESP-IDF driver errors unchanged.

### Usage

```c
i2c_bus_t *bus = NULL;
ESP_ERROR_CHECK(i2c_bus_init(&bus, I2C_BUS_BOARD));

i2c_device_t *dev = NULL;
ESP_ERROR_CHECK(i2c_device_init(bus, 0x53, &dev));

uint8_t reg = 0x00;
uint8_t value;
esp_err_t err = i2c_write(dev, &reg, 1);
if (err == ESP_OK) {
    err = i2c_read(dev, &value, 1);
}

// Remove the devices before the bus.
ESP_ERROR_CHECK(i2c_device_deinit(&dev));
ESP_ERROR_CHECK(i2c_bus_deinit(&bus));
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
- **Default timeout:** none. `i2c_write` and `i2c_read` wait forever.

## Pull-up resistors

SDA and SCL need pull-up resistors to 3.3 V.

**Test board:** the T-SIM7600G is the board used for testing, and it does not provide them. On the [LilyGO ESP32 schematic](https://github.com/Xinyuan-LilyGO/LilyGo-Modem-Series/blob/main/schematic/esp32/T-SIM7600X-V1.3.pdf), the footprints for GPIO 21 (R9) and GPIO 22 (R10) are marked NC (not fitted). The driver also leaves the ESP32 internal pull-ups disabled, because they are too weak for a reliable bus at 400 kHz.

On this board the pull-ups must therefore come from the connected modules or from external resistors. Check that at least one module on the bus has them fitted.

## Devices

| Device | Function | 7-bit address |
|---|---|---|
| SSD1306 | OLED display | `0x3C` |
| ADXL345 | Accelerometer | `0x53` |

## References

- [ESP-IDF I2C API reference (stable)](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/i2c.html)
