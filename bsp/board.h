/* Хардуерна карта. Важи за КОРИГИРАНАТА схема.
 *  PA2  USART2_TX -> MAX-M10S RXD      PA3  USART2_RX <- MAX-M10S TXD
 *  PA9  USART1_TX -> RAK3172 PA3 (RX2) PA10 USART1_RX <- RAK3172 PA2 (TX2)
 *  PB6  I2C1_SCL  -> BMI270 SCx        PB7  I2C1_SDA <-> BMI270 SDx  (4.7k pull-up!)
 *  PB1  BMI270 INT1 (не се ползва: IMU се чете периодично)
 *  PB0  TIM3_CH3  -> 100R -> AO3400A gate (100k gate->GND)
 *  PA13 SWDIO, PA14 SWCLK */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "stm32c0xx.h"

#define BOARD_SYSCLK_HZ 48000000u

void     clock_init(void);
uint32_t millis(void);
void     delay_ms(uint32_t ms);

void gpio_init(void);

typedef enum { UART_LORA = 0, UART_GNSS = 1, UART_COUNT } uart_id_t;
void uart_init(uart_id_t id, uint32_t baud);
bool uart_read(uart_id_t id, uint8_t *byte);
bool uart_write(uart_id_t id, const void *data, size_t len); /* блокира с timeout */
uint32_t uart_errors(uart_id_t id);

void i2c_init(void);
bool i2c_write(uint8_t addr, uint8_t reg, const uint8_t *data, size_t len); /* len <= 254 */
bool i2c_read(uint8_t addr, uint8_t reg, uint8_t *data, size_t len);       /* len <= 255 */

void motor_init(void);
void motor_set(uint8_t duty_percent);

void watchdog_init(void);
void watchdog_kick(void);
