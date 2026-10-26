#include "bmc_constants.h"

#pragma once
void spi_devices_init(void);
esp_err_t pn532_read(uint8_t *read_buffer, size_t read_size, int xfer_timeout_ms);
esp_err_t pn532_write(const uint8_t *write_buffer, size_t write_size, int xfer_timeout_ms);
esp_err_t pn532_is_ready();
void spi_devices_destroy(void);