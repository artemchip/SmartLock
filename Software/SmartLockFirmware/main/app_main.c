#include "spi_devices.h"
#include "pn532nfc.h"
#include "bmc_gpio.h"
#include "esp_log.h"

const char* TAGMAIN = "SmartLock-Main";

void app_main(void)
{
    bmc_gpio_init();
    spi_devices_init();
    bmc_gpio_main_loop(NULL);
    spi_devices_destroy();
    bmc_gpio_destroy();
}
