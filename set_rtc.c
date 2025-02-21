#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/rtc.h"

#define I2C_PORT i2c0
#define I2C_SDA_PIN 20      // I2C serial data (SDA)
#define I2C_SCL_PIN 21      // I2C serial clock (SCL)
#define RTC_MODUEL_ADDR 0x51      // 7-bit I2C address of the rtc module for I2C
uint8_t RTC_MODULE_START_REGISTER = 0x02; // Address of the first time and date register

void set_rtc(void){
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    uint8_t raw_time[7];
    i2c_write_blocking(I2C_PORT, RTC_MODUEL_ADDR, &RTC_MODULE_START_REGISTER, 1, true); // true to keep master control of bus
    i2c_read_blocking(I2C_PORT, RTC_MODUEL_ADDR, raw_time, 7, false);

    rtc_init();
    datetime_t t = {
        .year = 2000 + (10 * (int) ((raw_time[6] & 0xF0) >> 4)) + ((int) (raw_time[6] & 0x0F)),
        .month = (10 * (int) ((raw_time[5] & 0x10) >> 4)) + ((int) (raw_time[5] & 0x0F)),
        .dotw = (int) (raw_time[4] & 0x07),
        .day = (10 * (int) ((raw_time[3] & 0x30) >> 4)) + ((int) (raw_time[3] & 0x0F)),
        .hour = (10 * (int) ((raw_time[2] & 0x30) >> 4)) + ((int) (raw_time[2] & 0x0F)),
        .min = (10 * (int) ((raw_time[1] & 0x70) >> 4)) + ((int) (raw_time[1] & 0x0F)),
        .sec = (10 * (int) ((raw_time[0] & 0x70) >> 4)) + ((int) (raw_time[0] & 0x0F))
    };
    rtc_set_datetime(&t);
}