/*
 * For definitions, see lcd_gpio.h
 */
#include "stm32f103xb.h"
#include "lcd_gpio.h"
#include "delay.h"
#include <stdint.h>

static volatile lcd_state lcd_state = LCD_IDLE;

static inline void lcd_write_pin(GPIO_TypeDef *port, uint32_t pin, uint8_t write) {
    port->BSRR = write ? pin : (pin << 16U);
}

static void lcd_gpio_send_nibble(uint8_t nibble) {
    lcd_write_pin(D4_PORT, D4_PIN, (nibble & D4_MSK));
    lcd_write_pin(D5_PORT, D5_PIN, (nibble & D5_MSK));
    lcd_write_pin(D6_PORT, D6_PIN, (nibble & D6_MSK));
    lcd_write_pin(D7_PORT, D7_PIN, (nibble & D7_MSK));

    // Flip EN on-off
    delayStkUs(1);
    lcd_write_pin(LCD_EN_GPIO_Port, LCD_EN_Pin, WRITE_HIGH);
    delayStkUs(1);
    lcd_write_pin(LCD_EN_GPIO_Port, LCD_EN_Pin, WRITE_LOW);
    delayStkUs(1);
}

static void lcd_gpio_send_byte(uint8_t byte, uint8_t isdata) {
    lcd_write_pin(RS_PORT, RS_PIN, isdata);
    lcd_gpio_send_nibble(byte >> 4U);
    lcd_gpio_send_nibble(byte);  // Masking of top bits done in function
    delayStkUs(50);
}

static void lcd_gpio_command(uint8_t cmd) {
    lcd_gpio_send_byte(cmd, 0);
    if (cmd == 0x01U || cmd == 0x02U) {
        delayStkMs(2);
    }
}

static void lcd_timer_start(uint16_t us) {
    TIM4->ARR = us - 1;
    TIM4->CNT = 0;
    TIM4->SR = 0;
    TIM4->CR1 |= TIM_CR1_CEN;
}

void lcd_gpio_init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN_Msk;
    RCC->APB2ENR |= (RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN);

    GPIOA->CRH |= 0x3 << GPIO_CRH_MODE15_Pos;   //0x3 is output, max speed, push-pull
    GPIOB->CRL |= PB7_3_OUT_PP;

    TIM4->CR1 = TIM_CR1_OPM | TIM_CR1_URS;
    TIM4->PSC = 7;
    TIM4->EGR = TIM_EGR_UG;
    TIM4->SR = 0;
    TIM4->DIER = TIM_DIER_UIE;

    NVIC_SetPriority(TIM4_IRQn, 5);
    NVIC_EnableIRQ(TIM4_IRQn);
    
    
    lcd_write_pin(D4_PORT, D4_PIN, WRITE_LOW);
    lcd_write_pin(D5_PORT, D5_PIN, WRITE_LOW);
    lcd_write_pin(D6_PORT, D6_PIN, WRITE_LOW);
    lcd_write_pin(D7_PORT, D7_PIN, WRITE_LOW);

    delayStkMs(50);

    lcd_gpio_send_nibble(0x03);
    delayStkMs(5);
    lcd_gpio_send_nibble(0x03);
    delayStkUs(150);
    lcd_gpio_send_nibble(0x03);
    delayStkUs(150);
    lcd_gpio_send_nibble(0x02);
    delayStkUs(50);

    lcd_gpio_command(0x28);
    lcd_gpio_command(0x08);
    lcd_gpio_clear();
    lcd_gpio_command(0x06);
    lcd_gpio_command(0x0C);
}

void lcd_gpio_clear(void) {
    lcd_gpio_command(0x01);
}

// row 0 or 1, col 0-15. (0,0) at top left
void lcd_gpio_set_cursor(uint8_t row, uint8_t column) {
    if (row >= 2 || col >= 16) { return; }
    lcd_gpio_command(0x80U | (row == 0 ? column : 0x40U + column));
}

void lcd_gpio_write_char(char character) {
    lcd_gpio_send_byte((uint8_t)character, 1);
}

void lcd_write_string(const char *str) {
    while (*str != '\0') { lcd_gpio_write_char(*str++); }
}