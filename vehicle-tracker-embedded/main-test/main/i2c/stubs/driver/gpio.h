#pragma once

// Host-test stub: the linux target has no GPIO driver, so only the types used by the I2C driver layer are declared.
typedef enum
{
    GPIO_NUM_21 = 21,
    GPIO_NUM_22 = 22,
} gpio_num_t;
