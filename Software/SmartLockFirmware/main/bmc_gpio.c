#include "bmc_gpio.h"
#include "pn532nfc.h"
#include "driver/gpio.h"

bool should_cancel = false;
bool cancelled = false;

bool doorState = false;
int timePassed = 0;

void bmc_gpio_init(void) {
    // Door power input pin (from wireless charge coil, 1 means that the door is closed)
    gpio_config_t io_conf;
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = ((1ULL) << DOOR_POWER_PIN);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    // Door open from inside button pin (0 means button pressed)
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = ((1ULL) << DOOR_OPEN_INSIDE_PIN);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    // Reed switch input (0 means the magnet is here = door is closed)
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = ((1ULL) << REED_SWITCH_PIN);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    // Motor spin 1
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = ((1ULL) << MOTOR_SPIN_FW_PIN);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    // Motor spin 2
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = ((1ULL) << MOTOR_SPIN_BW_PIN);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    // Motor enable
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = ((1ULL) << MOTOR_ENABLE_PIN);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    ESP_ERROR_CHECK(gpio_config(&io_conf));
}

void bmc_spin_motor(bool direction) {
    // Start motor
    gpio_set_level(MOTOR_SPIN_FW_PIN, direction);
    gpio_set_level(MOTOR_SPIN_BW_PIN, !direction);
    gpio_set_level(MOTOR_ENABLE_PIN, 1);

    // Wait
    vTaskDelay(pdMS_TO_TICKS(3000));

    // Stop
    gpio_set_level(MOTOR_ENABLE_PIN, 0);
    gpio_set_level(MOTOR_SPIN_FW_PIN, 0);
    gpio_set_level(MOTOR_SPIN_BW_PIN, 0);
}

void bmc_gpio_main_loop(void *pvParameters) {
    int btnCounter = 0;
    while (true) {
        // Check NFC card
        bool should_open = false;
        uint8_t uid[] = {0, 0, 0, 0, 0, 0, 0};
        uint8_t uid_length;
        esp_err_t err = pn532_read_passive_target_id(PN532_BRTY_ISO14443A_106KBPS, uid, &uid_length, 100);
        if (err == ESP_OK && uid_length == 7) {
            ESP_LOGI("Main", "NFC read!");
            bool matches1 = true;
            for (int i = 0; i < 7; i++) {
                if (uid[i] != MY_DESFIRE_CARD_ID_1[i] && uid[i] != MY_DESFIRE_CARD_ID_2[i]) {
                    matches1 = false;
                }
            }
            if (matches1) {
                bool matches2 = true;
                err = ntag2xx_get_model();
                if (err != ESP_OK) {
                    matches2 = false;
                }
                if (matches2) {
                    // Open, emulate keyboard
                    ESP_LOGI("Main", "NFC match!");
                    should_open = true;
                }
            }
        }

        // Check button press
        if (gpio_get_level(DOOR_OPEN_INSIDE_PIN) == 0) {
            btnCounter++;
            if (btnCounter > 3) {
                should_open = true;
            }
        } else {
            btnCounter = 0;
        }

        // Spin motor if needed
        if (should_open) {
            // Spin
            bmc_spin_motor(true);
            doorState = true;
            timePassed = 0;
            btnCounter = 0;
        } else {
            // Door closed?
            bool door_closed = (gpio_get_level(DOOR_POWER_PIN) > 0) || (gpio_get_level(REED_SWITCH_PIN) < 1);
            if (door_closed) {
                // Count time
                if (timePassed < 100) {
                    timePassed += 1;

                } else {
                    if (doorState) {
                        // Lock door
                        bmc_spin_motor(false);
                        door_closed = (gpio_get_level(DOOR_POWER_PIN) > 0) || (gpio_get_level(REED_SWITCH_PIN) < 1);
                        if (!door_closed) {
                            // Failed, user opened door in process of spinning
                            timePassed = 0;
                        } else {
                            // Succeeded
                            doorState = false;
                        }
                    }
                }
            } else {
                // Do nothing, opened successfully
                timePassed = 0;
            }
        }

        // Delay
        //vTaskDelay(pdMS_TO_TICKS(100));
    }
    vTaskDelete(NULL);
    cancelled = true;
}

void bmc_gpio_destroy(void) {
    should_cancel = true;
    while (!cancelled) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
