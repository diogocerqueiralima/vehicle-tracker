#include "esp_err.h"
#include "unity.h"
#include "i2c.h"

#define TEST_TAG "[i2c]"

// --- Fake of the ESP-IDF driver ---

static i2c_master_bus_config_t last_cfg;
static int new_bus_calls;
static esp_err_t new_bus_result;
static char fake_bus_storage;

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

static void reset_fake(void)
{
    last_cfg = (i2c_master_bus_config_t){0};
    new_bus_calls = 0;
    new_bus_result = ESP_OK;
}

// --- i2c_bus_init ---

TEST_CASE("bus init rejects a null bus", TEST_TAG) {
    reset_fake();
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_bus_init(NULL, I2C_BUS_BOARD));
    TEST_ASSERT_EQUAL(0, new_bus_calls);
}

TEST_CASE("bus init rejects an unknown id", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = {0};
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_bus_init(&bus, (i2c_bus_id_t)99));
    TEST_ASSERT_EQUAL(0, new_bus_calls);
    TEST_ASSERT_FALSE(bus.initialized);
}

TEST_CASE("bus init configures the board bus", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = {0};
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));

    TEST_ASSERT_EQUAL(1, new_bus_calls);
    TEST_ASSERT_EQUAL(I2C_NUM_0, last_cfg.i2c_port);
    TEST_ASSERT_EQUAL(GPIO_NUM_21, last_cfg.sda_io_num);
    TEST_ASSERT_EQUAL(GPIO_NUM_22, last_cfg.scl_io_num);
    TEST_ASSERT_EQUAL(I2C_CLK_SRC_DEFAULT, last_cfg.clk_source);
    TEST_ASSERT_EQUAL(7, last_cfg.glitch_ignore_cnt);
    TEST_ASSERT_EQUAL(0, last_cfg.flags.enable_internal_pullup);
}

TEST_CASE("bus init fills the bus state", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = {0};
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));

    TEST_ASSERT_TRUE(bus.initialized);
    TEST_ASSERT_EQUAL_PTR(&fake_bus_storage, bus.handle);
    TEST_ASSERT_EQUAL(I2C_NUM_0, bus.port);
    TEST_ASSERT_EQUAL(GPIO_NUM_21, bus.sda_gpio);
    TEST_ASSERT_EQUAL(GPIO_NUM_22, bus.scl_gpio);
}

TEST_CASE("bus init returns the driver error and leaves the bus uninitialized", TEST_TAG) {
    reset_fake();
    new_bus_result = ESP_ERR_NO_MEM;
    i2c_bus_t bus = {.initialized = true};

    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, i2c_bus_init(&bus, I2C_BUS_BOARD));
    TEST_ASSERT_FALSE(bus.initialized);
    TEST_ASSERT_NULL(bus.handle);
}

TEST_CASE("bus init rejects ids just outside the table", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = {0};

    // 1. First value past the last ID, then a negative one, which must not index before the table.
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_bus_init(&bus, (i2c_bus_id_t)(I2C_BUS_BOARD + 1)));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, i2c_bus_init(&bus, (i2c_bus_id_t)-1));
    TEST_ASSERT_EQUAL(0, new_bus_calls);
}

TEST_CASE("bus init can be retried after a driver error", TEST_TAG) {
    reset_fake();
    i2c_bus_t bus = {0};
    new_bus_result = ESP_ERR_NOT_FOUND;
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, i2c_bus_init(&bus, I2C_BUS_BOARD));

    new_bus_result = ESP_OK;
    TEST_ASSERT_EQUAL(ESP_OK, i2c_bus_init(&bus, I2C_BUS_BOARD));
    TEST_ASSERT_TRUE(bus.initialized);
    TEST_ASSERT_EQUAL_PTR(&fake_bus_storage, bus.handle);
}
