#include <limits.h>
#include <malloc.h>
#include <string.h>

#include "esp_err.h"
#include "esp_log.h"
#include "unity.h"
#include "i2c.h"

#define TEST_TAG "[i2c]"

// --- Fake of the ESP-IDF driver ---

static i2c_master_bus_config_t last_cfg;
static int new_bus_calls;
static esp_err_t new_bus_result;
static char fake_bus_storage;

static int del_bus_calls;
static esp_err_t del_bus_result;
static i2c_master_bus_handle_t last_deleted_handle;

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t* bus_config, i2c_master_bus_handle_t* ret_bus_handle)
{
    new_bus_calls++;
    last_cfg = *bus_config;
    if (new_bus_result != ESP_OK) {
        return new_bus_result;
    }
    *ret_bus_handle = (i2c_master_bus_handle_t)&fake_bus_storage;
    return ESP_OK;
}

esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t bus_handle)
{
    del_bus_calls++;
    last_deleted_handle = bus_handle;
    return del_bus_result;
}

static int add_dev_calls;
static esp_err_t add_dev_result;
static i2c_master_bus_handle_t last_add_bus_handle;
static i2c_device_config_t last_dev_cfg;
static char fake_dev_storage;

static int rm_dev_calls;
static esp_err_t rm_dev_result;
static i2c_master_dev_handle_t last_removed_handle;

static int transmit_calls;
static int receive_calls;
static esp_err_t transfer_result;
static i2c_master_dev_handle_t last_xfer_handle;
static const uint8_t* last_write_buffer;
static uint8_t* last_read_buffer;
static size_t last_xfer_size;
static int last_xfer_timeout;
static uint8_t first_written_byte;
static uint8_t read_response[8];

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus_handle, const i2c_device_config_t* dev_config,
                                    i2c_master_dev_handle_t* ret_handle)
{
    add_dev_calls++;
    last_add_bus_handle = bus_handle;
    last_dev_cfg = *dev_config;
    if (add_dev_result != ESP_OK) {
        return add_dev_result;
    }
    *ret_handle = (i2c_master_dev_handle_t)&fake_dev_storage;
    return ESP_OK;
}

esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t handle)
{
    rm_dev_calls++;
    last_removed_handle = handle;
    return rm_dev_result;
}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t i2c_dev, const uint8_t* write_buffer, size_t write_size,
                              int xfer_timeout_ms)
{
    transmit_calls++;
    last_xfer_handle = i2c_dev;
    last_write_buffer = write_buffer;
    last_xfer_size = write_size;
    last_xfer_timeout = xfer_timeout_ms;
    if (write_buffer != NULL && write_size > 0) {
        first_written_byte = write_buffer[0];
    }
    return transfer_result;
}

esp_err_t i2c_master_receive(i2c_master_dev_handle_t i2c_dev, uint8_t* read_buffer, size_t read_size,
                             int xfer_timeout_ms)
{
    receive_calls++;
    last_xfer_handle = i2c_dev;
    last_read_buffer = read_buffer;
    last_xfer_size = read_size;
    last_xfer_timeout = xfer_timeout_ms;
    if (transfer_result == ESP_OK && read_buffer != NULL && read_size <= sizeof(read_response)) {
        memcpy(read_buffer, read_response, read_size);
    }
    return transfer_result;
}

static void reset_fake(void)
{
    last_cfg = (i2c_master_bus_config_t){0};
    new_bus_calls = 0;
    new_bus_result = ESP_OK;
    del_bus_calls = 0;
    del_bus_result = ESP_OK;
    last_deleted_handle = NULL;

    add_dev_calls = 0;
    add_dev_result = ESP_OK;
    last_add_bus_handle = NULL;
    last_dev_cfg = (i2c_device_config_t){0};
    rm_dev_calls = 0;
    rm_dev_result = ESP_OK;
    last_removed_handle = NULL;
    transmit_calls = 0;
    receive_calls = 0;
    transfer_result = ESP_OK;
    last_xfer_handle = NULL;
    last_write_buffer = NULL;
    last_read_buffer = NULL;
    last_xfer_size = 0;
    last_xfer_timeout = 0;
    first_written_byte = 0xFF;
    memset(read_response, 0, sizeof(read_response));
}

// --- Bus helpers ---

// Handles distinct from the ones the fakes hand out, to prove they are read from the structs.
static char stored_bus_storage;
static char stored_dev_storage;

#define STORED_BUS_HANDLE ((i2c_master_bus_handle_t)&stored_bus_storage)
#define STORED_DEV_HANDLE ((i2c_master_dev_handle_t)&stored_dev_storage)

// A pointer value that no allocation can return, to detect writes to the output parameter.
#define UNTOUCHED_BUS ((i2c_bus_t*)&stored_bus_storage)

#define LEAK_ITERATIONS 1000

// A leak of one bus struct per iteration exceeds this limit; unrelated one-off allocations do not.
#define LEAK_LIMIT (LEAK_ITERATIONS * sizeof(i2c_bus_t) / 2)

static size_t heap_in_use(void)
{
    return mallinfo2().uordblks;
}

// --- i2c_bus_init ---

TEST_CASE("bus init rejects a null output pointer", TEST_TAG) {
    reset_fake();
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_bus_init(NULL, I2C_BUS_BOARD));
    TEST_ASSERT_EQUAL(0, new_bus_calls);
}

TEST_CASE("bus init rejects ids outside the table and leaves the output unmodified", TEST_TAG) {
    reset_fake();
    const int ids[] = {I2C_BUS_BOARD + 1, 99, -1};

    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); i++) {
        i2c_bus_t* bus = UNTOUCHED_BUS;
        TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_bus_init(&bus, (i2c_bus_id_t)ids[i]));
        TEST_ASSERT_EQUAL_PTR(UNTOUCHED_BUS, bus);
    }
    TEST_ASSERT_EQUAL(0, new_bus_calls);
}

TEST_CASE("bus init configures the board bus", TEST_TAG) {
    reset_fake();
    i2c_bus_t* bus = NULL;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));

    TEST_ASSERT_EQUAL(1, new_bus_calls);
    TEST_ASSERT_EQUAL(I2C_NUM_0, last_cfg.i2c_port);
    TEST_ASSERT_EQUAL(GPIO_NUM_21, last_cfg.sda_io_num);
    TEST_ASSERT_EQUAL(GPIO_NUM_22, last_cfg.scl_io_num);
    TEST_ASSERT_EQUAL(I2C_CLK_SRC_DEFAULT, last_cfg.clk_source);
    TEST_ASSERT_EQUAL(7, last_cfg.glitch_ignore_cnt);
    TEST_ASSERT_EQUAL(0, last_cfg.flags.enable_internal_pullup);

    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&bus));
}

TEST_CASE("bus init allocates a bus and fills its state", TEST_TAG) {
    reset_fake();
    i2c_bus_t* bus = NULL;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));

    TEST_ASSERT_NOT_NULL(bus);
    TEST_ASSERT_EQUAL_PTR(&fake_bus_storage, bus->handle);
    TEST_ASSERT_EQUAL(I2C_BUS_BOARD, bus->id);

    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&bus));
}

TEST_CASE("bus init allocates a separate struct on each call", TEST_TAG) {
    reset_fake();
    i2c_bus_t* first = NULL;
    i2c_bus_t* second = NULL;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&first, I2C_BUS_BOARD));
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&second, I2C_BUS_BOARD));

    TEST_ASSERT_TRUE(first != second);

    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&second));
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&first));
}

TEST_CASE("bus init returns the driver error and leaves the output unmodified", TEST_TAG) {
    const esp_err_t errors[] = {ESP_ERR_NO_MEM, ESP_ERR_NOT_FOUND, ESP_ERR_INVALID_ARG};

    for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
        reset_fake();
        new_bus_result = errors[i];
        i2c_bus_t* bus = UNTOUCHED_BUS;

        TEST_ASSERT_EQUAL(errors[i], i2c_bus_init(&bus, I2C_BUS_BOARD));
        TEST_ASSERT_EQUAL_PTR(UNTOUCHED_BUS, bus);
    }
}

TEST_CASE("bus init does not leak memory when the driver fails", TEST_TAG) {
    reset_fake();
    new_bus_result = ESP_ERR_NO_MEM;
    i2c_bus_t* bus = NULL;
    const size_t before = heap_in_use();

    // The driver layer logs every failure; mute it so the loop does not flood the output.
    esp_log_level_set("i2c", ESP_LOG_NONE);
    for (int i = 0; i < LEAK_ITERATIONS; i++) {
        TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, i2c_bus_init(&bus, I2C_BUS_BOARD));
    }
    esp_log_level_set("i2c", ESP_LOG_INFO);

    TEST_ASSERT_LESS_THAN_size_t(before + LEAK_LIMIT, heap_in_use());
    TEST_ASSERT_NULL(bus);
}

TEST_CASE("bus init can be retried after a driver error", TEST_TAG) {
    reset_fake();
    i2c_bus_t* bus = NULL;
    new_bus_result = ESP_ERR_NOT_FOUND;
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, i2c_bus_init(&bus, I2C_BUS_BOARD));

    new_bus_result = ESP_OK;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));
    TEST_ASSERT_NOT_NULL(bus);
    TEST_ASSERT_EQUAL_PTR(&fake_bus_storage, bus->handle);

    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&bus));
}

// --- i2c_bus_deinit ---

TEST_CASE("bus deinit rejects a null pointer", TEST_TAG) {
    reset_fake();
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_bus_deinit(NULL));
    TEST_ASSERT_EQUAL(0, del_bus_calls);
}

TEST_CASE("bus deinit rejects a null bus without calling the driver", TEST_TAG) {
    reset_fake();
    i2c_bus_t* bus = NULL;

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, i2c_bus_deinit(&bus));
    TEST_ASSERT_EQUAL(0, del_bus_calls);
    TEST_ASSERT_NULL(bus);
}

TEST_CASE("bus deinit deletes the stored handle and clears the pointer", TEST_TAG) {
    reset_fake();
    i2c_bus_t* bus = NULL;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));
    // A handle other than the one the fake init hands out proves it is read from the bus struct.
    bus->handle = STORED_BUS_HANDLE;

    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&bus));
    TEST_ASSERT_EQUAL(1, del_bus_calls);
    TEST_ASSERT_EQUAL_PTR(STORED_BUS_HANDLE, last_deleted_handle);
    TEST_ASSERT_NULL(bus);
}

TEST_CASE("bus deinit frees the bus struct", TEST_TAG) {
    reset_fake();
    const size_t before = heap_in_use();

    // Mute the driver layer logs so the loop does not flood the output.
    esp_log_level_set("i2c", ESP_LOG_NONE);
    for (int i = 0; i < LEAK_ITERATIONS; i++) {
        i2c_bus_t* bus = NULL;
        TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));
        TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&bus));
    }
    esp_log_level_set("i2c", ESP_LOG_INFO);

    TEST_ASSERT_LESS_THAN_size_t(before + LEAK_LIMIT, heap_in_use());
}

TEST_CASE("bus deinit rejects a second deinit without calling the driver again", TEST_TAG) {
    reset_fake();
    i2c_bus_t* bus = NULL;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&bus));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, i2c_bus_deinit(&bus));
    TEST_ASSERT_EQUAL(1, del_bus_calls);
    TEST_ASSERT_NULL(bus);
}

TEST_CASE("bus deinit returns the driver error, keeps the bus unchanged and can be retried", TEST_TAG) {
    const esp_err_t errors[] = {ESP_ERR_INVALID_STATE, ESP_ERR_INVALID_ARG, ESP_FAIL};

    for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
        reset_fake();
        i2c_bus_t* bus = NULL;
        TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));
        i2c_bus_t* const allocated = bus;

        // 1. The driver refuses, for example while devices remain on the bus.
        del_bus_result = errors[i];
        TEST_ASSERT_EQUAL(errors[i], i2c_bus_deinit(&bus));
        TEST_ASSERT_EQUAL(1, del_bus_calls);
        TEST_ASSERT_EQUAL_PTR(allocated, bus);
        TEST_ASSERT_EQUAL_PTR(&fake_bus_storage, bus->handle);

        // 2. Once the driver accepts, the same handle is deleted and the bus is released.
        del_bus_result = ESP_OK;
        last_deleted_handle = NULL;
        TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&bus));
        TEST_ASSERT_EQUAL(2, del_bus_calls);
        TEST_ASSERT_EQUAL_PTR(&fake_bus_storage, last_deleted_handle);
        TEST_ASSERT_NULL(bus);
    }
}

// --- Device and transfer helpers ---

// The structs are built by hand so a test does not depend on the init functions.
static i2c_bus_t ready_bus(void)
{
    return (i2c_bus_t){.handle = STORED_BUS_HANDLE};
}

static i2c_device_t ready_device(i2c_bus_t* bus)
{
    return (i2c_device_t){.bus = bus, .addr = 0x53, .handle = STORED_DEV_HANDLE};
}

// Calls all four transfer functions on the device and expects each to fail without reaching the driver.
static void assert_all_transfers_rejected(esp_err_t expected, i2c_device_t* dev)
{
    uint8_t data[2] = {0};
    TEST_ASSERT_EQUAL(expected, i2c_write(dev, data, sizeof(data)));
    TEST_ASSERT_EQUAL(expected, i2c_read(dev, data, sizeof(data)));
    TEST_ASSERT_EQUAL(expected, i2c_write_timeout(dev, data, sizeof(data), 10));
    TEST_ASSERT_EQUAL(expected, i2c_read_timeout(dev, data, sizeof(data), 10));
    TEST_ASSERT_EQUAL(0, transmit_calls);
    TEST_ASSERT_EQUAL(0, receive_calls);
}

// --- i2c_device_init ---

// A pointer value that no allocation can return, to detect writes to the output parameter.
#define UNTOUCHED_DEVICE ((i2c_device_t*)&stored_dev_storage)

TEST_CASE("device init rejects null pointers without calling the driver", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t* dev = UNTOUCHED_DEVICE;

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_device_init(NULL, 0x53, &dev));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_device_init(&bus, 0x53, NULL));
    TEST_ASSERT_EQUAL_PTR(UNTOUCHED_DEVICE, dev);
    TEST_ASSERT_EQUAL(0, add_dev_calls);
}

TEST_CASE("device init rejects a deinitialized bus", TEST_TAG) {
    reset_fake();
    i2c_bus_t* bus = NULL;
    i2c_device_t* dev = NULL;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&bus));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_device_init(bus, 0x53, &dev));
    TEST_ASSERT_NULL(dev);
    TEST_ASSERT_EQUAL(0, add_dev_calls);
}

TEST_CASE("device init rejects addresses outside the 7-bit range", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t* dev = UNTOUCHED_DEVICE;

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_device_init(&bus, 0x80, &dev));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_device_init(&bus, 0xFF, &dev));
    TEST_ASSERT_EQUAL_PTR(UNTOUCHED_DEVICE, dev);
    TEST_ASSERT_EQUAL(0, add_dev_calls);
}

TEST_CASE("device init accepts the limits of the 7-bit range", TEST_TAG) {
    const uint8_t addresses[] = {0x00, 0x7F};

    for (size_t i = 0; i < sizeof(addresses) / sizeof(addresses[0]); i++) {
        reset_fake();
        i2c_bus_t bus = ready_bus();
        i2c_device_t* dev = NULL;

        TEST_ASSERT_EQUAL(ESP_OK, i2c_device_init(&bus, addresses[i], &dev));
        TEST_ASSERT_EQUAL(1, add_dev_calls);
        TEST_ASSERT_EQUAL_HEX16(addresses[i], last_dev_cfg.device_address);
        TEST_ASSERT_EQUAL_HEX8(addresses[i], dev->addr);

        TEST_ASSERT_EQUAL(ESP_OK, i2c_device_deinit(&dev));
    }
}

TEST_CASE("device init registers a 7-bit 400 kHz device on the bus handle", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t* dev = NULL;

    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_init(&bus, 0x3C, &dev));

    TEST_ASSERT_EQUAL(1, add_dev_calls);
    TEST_ASSERT_EQUAL_PTR(STORED_BUS_HANDLE, last_add_bus_handle);
    TEST_ASSERT_EQUAL(I2C_ADDR_BIT_LEN_7, last_dev_cfg.dev_addr_length);
    TEST_ASSERT_EQUAL_HEX16(0x3C, last_dev_cfg.device_address);
    TEST_ASSERT_EQUAL_UINT32(400000, last_dev_cfg.scl_speed_hz);
    // A missing device must be reported, so the ACK check stays enabled.
    TEST_ASSERT_EQUAL(0, last_dev_cfg.flags.disable_ack_check);

    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_deinit(&dev));
}

TEST_CASE("device init allocates a device and fills its state", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t* first = NULL;
    i2c_device_t* second = NULL;

    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_init(&bus, 0x3C, &first));
    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_init(&bus, 0x53, &second));

    TEST_ASSERT_NOT_NULL(first);
    TEST_ASSERT_TRUE(first != second);
    TEST_ASSERT_EQUAL_PTR(&bus, first->bus);
    TEST_ASSERT_EQUAL_HEX8(0x3C, first->addr);
    TEST_ASSERT_EQUAL_PTR(&fake_dev_storage, first->handle);
    TEST_ASSERT_EQUAL_HEX8(0x53, second->addr);

    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_deinit(&second));
    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_deinit(&first));
}

TEST_CASE("device init returns the driver error and leaves the output unmodified", TEST_TAG) {
    const esp_err_t errors[] = {ESP_ERR_NO_MEM, ESP_ERR_INVALID_ARG, ESP_FAIL};

    for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
        reset_fake();
        add_dev_result = errors[i];
        i2c_bus_t bus = ready_bus();
        i2c_device_t* dev = UNTOUCHED_DEVICE;

        TEST_ASSERT_EQUAL(errors[i], i2c_device_init(&bus, 0x53, &dev));
        TEST_ASSERT_EQUAL(1, add_dev_calls);
        TEST_ASSERT_EQUAL_PTR(UNTOUCHED_DEVICE, dev);
    }
}

TEST_CASE("device init does not leak memory when the driver fails", TEST_TAG) {
    reset_fake();
    add_dev_result = ESP_ERR_NO_MEM;
    i2c_bus_t bus = ready_bus();
    i2c_device_t* dev = NULL;
    const size_t before = heap_in_use();

    // The driver layer logs every failure; mute it so the loop does not flood the output.
    esp_log_level_set("i2c", ESP_LOG_NONE);
    for (int i = 0; i < LEAK_ITERATIONS; i++) {
        TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, i2c_device_init(&bus, 0x53, &dev));
    }
    esp_log_level_set("i2c", ESP_LOG_INFO);

    TEST_ASSERT_LESS_THAN_size_t(before + LEAK_ITERATIONS * sizeof(i2c_device_t) / 2, heap_in_use());
}

// --- i2c_device_deinit ---

TEST_CASE("device deinit rejects a null pointer", TEST_TAG) {
    reset_fake();
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_device_deinit(NULL));
    TEST_ASSERT_EQUAL(0, rm_dev_calls);
}

TEST_CASE("device deinit rejects a null device without calling the driver", TEST_TAG) {
    reset_fake();
    i2c_device_t* dev = NULL;

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, i2c_device_deinit(&dev));
    TEST_ASSERT_EQUAL(0, rm_dev_calls);
    TEST_ASSERT_NULL(dev);
}

TEST_CASE("device deinit removes the stored handle and clears the pointer", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t* dev = NULL;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_init(&bus, 0x53, &dev));
    // A handle other than the one the fake init hands out proves it is read from the device struct.
    dev->handle = STORED_DEV_HANDLE;

    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_deinit(&dev));
    TEST_ASSERT_EQUAL(1, rm_dev_calls);
    TEST_ASSERT_EQUAL_PTR(STORED_DEV_HANDLE, last_removed_handle);
    TEST_ASSERT_NULL(dev);
}

TEST_CASE("device deinit frees the device struct", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    const size_t before = heap_in_use();

    // Mute the driver layer logs so the loop does not flood the output.
    esp_log_level_set("i2c", ESP_LOG_NONE);
    for (int i = 0; i < LEAK_ITERATIONS; i++) {
        i2c_device_t* dev = NULL;
        TEST_ASSERT_EQUAL(ESP_OK, i2c_device_init(&bus, 0x53, &dev));
        TEST_ASSERT_EQUAL(ESP_OK, i2c_device_deinit(&dev));
    }
    esp_log_level_set("i2c", ESP_LOG_INFO);

    TEST_ASSERT_LESS_THAN_size_t(before + LEAK_ITERATIONS * sizeof(i2c_device_t) / 2, heap_in_use());
}

TEST_CASE("device deinit rejects a second deinit without calling the driver again", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t* dev = NULL;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_init(&bus, 0x53, &dev));
    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_deinit(&dev));

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, i2c_device_deinit(&dev));
    TEST_ASSERT_EQUAL(1, rm_dev_calls);
}

TEST_CASE("device deinit returns the driver error, keeps the device unchanged and can be retried", TEST_TAG) {
    const esp_err_t errors[] = {ESP_ERR_INVALID_STATE, ESP_ERR_INVALID_ARG, ESP_FAIL};

    for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
        reset_fake();
        i2c_bus_t bus = ready_bus();
        i2c_device_t* dev = NULL;
        TEST_ASSERT_EQUAL(ESP_OK, i2c_device_init(&bus, 0x53, &dev));
        i2c_device_t* const allocated = dev;

        rm_dev_result = errors[i];
        TEST_ASSERT_EQUAL(errors[i], i2c_device_deinit(&dev));
        TEST_ASSERT_EQUAL(1, rm_dev_calls);
        TEST_ASSERT_EQUAL_PTR(allocated, dev);
        TEST_ASSERT_EQUAL_PTR(&bus, dev->bus);
        TEST_ASSERT_EQUAL_HEX8(0x53, dev->addr);
        TEST_ASSERT_EQUAL_PTR(&fake_dev_storage, dev->handle);

        rm_dev_result = ESP_OK;
        last_removed_handle = NULL;
        TEST_ASSERT_EQUAL(ESP_OK, i2c_device_deinit(&dev));
        TEST_ASSERT_EQUAL(2, rm_dev_calls);
        TEST_ASSERT_EQUAL_PTR(&fake_dev_storage, last_removed_handle);
        TEST_ASSERT_NULL(dev);
    }
}

// --- Transfers ---

TEST_CASE("transfers reject a null device", TEST_TAG) {
    reset_fake();
    assert_all_transfers_rejected(ESP_ERR_INVALID_ARG, NULL);
}

TEST_CASE("transfers reject a null buffer", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t dev = ready_device(&bus);

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_write(&dev, NULL, 1));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_read(&dev, NULL, 1));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_write_timeout(&dev, NULL, 1, 10));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_read_timeout(&dev, NULL, 1, 10));
    TEST_ASSERT_EQUAL(0, transmit_calls);
    TEST_ASSERT_EQUAL(0, receive_calls);
}

TEST_CASE("transfers reject a zero length", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t dev = ready_device(&bus);
    uint8_t data = 0;

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_write(&dev, &data, 0));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_read(&dev, &data, 0));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_write_timeout(&dev, &data, 0, 10));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_read_timeout(&dev, &data, 0, 10));
    TEST_ASSERT_EQUAL(0, transmit_calls);
    TEST_ASSERT_EQUAL(0, receive_calls);
}

TEST_CASE("write passes the device handle, buffer and length and waits forever", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t dev = ready_device(&bus);
    const uint8_t data[] = {0x2D, 0x08, 0x00};

    TEST_ASSERT_EQUAL(ESP_OK, i2c_write(&dev, data, sizeof(data)));
    TEST_ASSERT_EQUAL(1, transmit_calls);
    TEST_ASSERT_EQUAL(0, receive_calls);
    TEST_ASSERT_EQUAL_PTR(STORED_DEV_HANDLE, last_xfer_handle);
    TEST_ASSERT_EQUAL_PTR(data, last_write_buffer);
    TEST_ASSERT_EQUAL_size_t(sizeof(data), last_xfer_size);
    TEST_ASSERT_EQUAL_INT(-1, last_xfer_timeout);
}

TEST_CASE("read passes the device handle, buffer and length and waits forever", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t dev = ready_device(&bus);
    const uint8_t expected[] = {0x11, 0x22, 0x33};
    memcpy(read_response, expected, sizeof(expected));
    uint8_t data[3] = {0};

    TEST_ASSERT_EQUAL(ESP_OK, i2c_read(&dev, data, sizeof(data)));
    TEST_ASSERT_EQUAL(1, receive_calls);
    TEST_ASSERT_EQUAL(0, transmit_calls);
    TEST_ASSERT_EQUAL_PTR(STORED_DEV_HANDLE, last_xfer_handle);
    TEST_ASSERT_EQUAL_PTR(data, last_read_buffer);
    TEST_ASSERT_EQUAL_size_t(sizeof(data), last_xfer_size);
    TEST_ASSERT_EQUAL_INT(-1, last_xfer_timeout);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, data, sizeof(expected));
}

TEST_CASE("timed transfers reject timeouts below -1 without calling the driver", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = ready_bus();
    i2c_device_t dev = ready_device(&bus);
    uint8_t data = 0;
    const int timeouts[] = {-2, INT_MIN};

    for (size_t i = 0; i < sizeof(timeouts) / sizeof(timeouts[0]); i++) {
        TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_write_timeout(&dev, &data, 1, timeouts[i]));
        TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_read_timeout(&dev, &data, 1, timeouts[i]));
    }
    TEST_ASSERT_EQUAL(0, transmit_calls);
    TEST_ASSERT_EQUAL(0, receive_calls);
}

TEST_CASE("timed transfers pass the timeout to the driver unchanged", TEST_TAG) {
    // -1 is the driver value for waiting forever.
    const int timeouts[] = {-1, 0, 2500, INT_MAX};

    for (size_t i = 0; i < sizeof(timeouts) / sizeof(timeouts[0]); i++) {
        reset_fake();
        i2c_bus_t bus = ready_bus();
        i2c_device_t dev = ready_device(&bus);
        uint8_t data[2] = {0};

        TEST_ASSERT_EQUAL(ESP_OK, i2c_write_timeout(&dev, data, sizeof(data), timeouts[i]));
        TEST_ASSERT_EQUAL(1, transmit_calls);
        TEST_ASSERT_EQUAL_PTR(STORED_DEV_HANDLE, last_xfer_handle);
        TEST_ASSERT_EQUAL_PTR(data, last_write_buffer);
        TEST_ASSERT_EQUAL_size_t(sizeof(data), last_xfer_size);
        TEST_ASSERT_EQUAL_INT(timeouts[i], last_xfer_timeout);

        last_xfer_handle = NULL;
        last_xfer_size = 0;
        last_xfer_timeout = -2;
        TEST_ASSERT_EQUAL(ESP_OK, i2c_read_timeout(&dev, data, sizeof(data), timeouts[i]));
        TEST_ASSERT_EQUAL(1, receive_calls);
        TEST_ASSERT_EQUAL(1, transmit_calls);
        TEST_ASSERT_EQUAL_PTR(STORED_DEV_HANDLE, last_xfer_handle);
        TEST_ASSERT_EQUAL_PTR(data, last_read_buffer);
        TEST_ASSERT_EQUAL_size_t(sizeof(data), last_xfer_size);
        TEST_ASSERT_EQUAL_INT(timeouts[i], last_xfer_timeout);
    }
}

TEST_CASE("transfers return driver errors unchanged", TEST_TAG) {
    const esp_err_t errors[] = {ESP_OK, ESP_ERR_TIMEOUT, ESP_ERR_INVALID_RESPONSE, ESP_ERR_INVALID_STATE, ESP_ERR_NO_MEM,
                                ESP_FAIL};

    for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
        reset_fake();
        transfer_result = errors[i];
        i2c_bus_t bus = ready_bus();
        i2c_device_t dev = ready_device(&bus);
        uint8_t data = 0;

        TEST_ASSERT_EQUAL(errors[i], i2c_write(&dev, &data, 1));
        TEST_ASSERT_EQUAL(errors[i], i2c_read(&dev, &data, 1));
        TEST_ASSERT_EQUAL(errors[i], i2c_write_timeout(&dev, &data, 1, 10));
        TEST_ASSERT_EQUAL(errors[i], i2c_read_timeout(&dev, &data, 1, 10));
        // Errors are not retried inside the driver layer.
        TEST_ASSERT_EQUAL(2, transmit_calls);
        TEST_ASSERT_EQUAL(2, receive_calls);
    }
}

TEST_CASE("reading ADXL345 register 0x00 returns its device id", TEST_TAG) {
    reset_fake();
    read_response[0] = 0xE5;
    i2c_bus_t* bus = NULL;
    i2c_device_t* dev = NULL;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));
    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_init(bus, 0x53, &dev));
    TEST_ASSERT_EQUAL_HEX16(0x53, last_dev_cfg.device_address);

    const uint8_t reg = 0x00;
    uint8_t value = 0;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_write(dev, &reg, 1));
    TEST_ASSERT_EQUAL_PTR(&reg, last_write_buffer);
    TEST_ASSERT_EQUAL_size_t(1, last_xfer_size);
    TEST_ASSERT_EQUAL_HEX8(0x00, first_written_byte);
    TEST_ASSERT_EQUAL(ESP_OK, i2c_read(dev, &value, 1));
    TEST_ASSERT_EQUAL_PTR(&value, last_read_buffer);
    TEST_ASSERT_EQUAL_size_t(1, last_xfer_size);
    TEST_ASSERT_EQUAL_HEX8(0xE5, value);
    TEST_ASSERT_EQUAL(1, transmit_calls);
    TEST_ASSERT_EQUAL(1, receive_calls);

    TEST_ASSERT_EQUAL(ESP_OK, i2c_device_deinit(&dev));
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_deinit(&bus));
    TEST_ASSERT_EQUAL(1, rm_dev_calls);
    TEST_ASSERT_EQUAL(1, del_bus_calls);
}
