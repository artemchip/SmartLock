#include "secrets.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"

#pragma once

#define SPI_HOST_X HSPI_HOST
#define SPI_MISO_PIN 12
#define SPI_MOSI_PIN 13
#define SPI_CLK_PIN 14
#define PN532_CS_PIN 15

#define DOOR_POWER_PIN GPIO_NUM_4
#define DOOR_OPEN_INSIDE_PIN GPIO_NUM_21 // J2
#define REED_SWITCH_PIN GPIO_NUM_22 // J3

#define ISENSEA_PIN 34
#define ISENSEB_PIN 35

#define MOTOR_SPIN_FW_PIN 27
#define MOTOR_SPIN_BW_PIN 26
#define MOTOR_ENABLE_PIN 25