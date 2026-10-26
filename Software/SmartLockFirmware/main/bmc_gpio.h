#include "bmc_constants.h"
#include <cJSON.h>
#include "soc/soc_caps.h"

#pragma once
void bmc_gpio_init(void);
void bmc_spin_motor(bool direction);
void bmc_gpio_main_loop(void *pvParameters);
void bmc_gpio_destroy(void);