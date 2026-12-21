/*
 * For definitions, see lcd_gpio.h
 */
#include "stm32f103xb.h"
#include "lcd_gpio.h"
#include "delay.h"
#include <stdint.h>

static volatile lcd_state_t lcd_state = LCD_IDLE;
static volatile lcd_transaction lcd_queue[LCD_QUEUE_SIZE];
static volatile uint16_t q_head = 0;
static volatile uint16_t q_tail = 0;
static volatile lcd_transaction current_transaction;

static void lcd_timer_start(uint16_t us);

static inline void lcd_write_pin(GPIO_TypeDef *port, uint32_t pin, uint8_t set_to) {
    port->BSRR = set_to ? pin : (pin << 16U);
}

static uint8_t lcd_enqueue(uint8_t data, uint8_t rs) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint16_t next = (q_tail + 1) % LCD_QUEUE_SIZE;

    if (next == q_head) {
        __set_PRIMASK(primask);
        return 0;  // Queue full
    }

    lcd_queue[q_tail].data = data;
    lcd_queue[q_tail].rs = rs;
    q_tail = next;

    if (lcd_state == LCD_IDLE) {
        lcd_state = LCD_START_BYTE;
        lcd_timer_start(5);
    }

    __set_PRIMASK(primask);
    return 1;
}

static uint8_t lcd_dequeue(void) {
    if (q_head == q_tail) {
        return 0;  // Queue empty
    }

    current_transaction = lcd_queue[q_head];
    q_head = (q_head + 1) % LCD_QUEUE_SIZE;

    return 1;
}

static void lcd_gpio_set_nibble(uint8_t nibble) {
    lcd_write_pin(D4_PORT, D4_PIN, (nibble & D4_MSK));
    lcd_write_pin(D5_PORT, D5_PIN, (nibble & D5_MSK));
    lcd_write_pin(D6_PORT, D6_PIN, (nibble & D6_MSK));
    lcd_write_pin(D7_PORT, D7_PIN, (nibble & D7_MSK)); 
}

static void lcd_gpio_send_nibble(uint8_t nibble) {
    lcd_gpio_set_nibble(nibble);

    // Flip EN on-off
    delayStkUs(1);
    lcd_write_pin(E_PORT, E_PIN, WRITE_HIGH);
    delayStkUs(1);
    lcd_write_pin(E_PORT, E_PIN, WRITE_LOW);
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
// END initialization helper functions

static void lcd_timer_start(uint16_t us) {
    TIM4->ARR = us - 1;
    TIM4->CNT = 0;
    TIM4->SR = 0;
    TIM4->CR1 |= TIM_CR1_CEN;
}

void lcd_gpio_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN_Msk;
    RCC->APB2ENR |= (RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN);

    AFIO->MAPR = (AFIO->MAPR & ~AFIO_MAPR_SWJ_CFG) | AFIO_MAPR_SWJ_CFG_JTAGDISABLE; // Serial wire

    GPIOA->CRH &= ~(0xFUL << GPIO_CRH_MODE15_Pos);
    GPIOA->CRH |= 0x3 << GPIO_CRH_MODE15_Pos;   //0x3 is output, max speed, push-pull

    GPIOB->CRL &= ~PB7_3_CLEAR;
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
    lcd_write_pin(RS_PORT, RS_PIN, WRITE_LOW);
    lcd_write_pin(E_PORT, E_PIN, WRITE_LOW);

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
    lcd_gpio_command(0x01U);
    lcd_gpio_command(0x06);
    lcd_gpio_command(0x0C);
}

uint8_t lcd_gpio_clear(void) {
    return lcd_enqueue(0x01U, 0);
}

// row 0 or 1, col 0-15. (0,0) at top left
void lcd_gpio_set_cursor(uint8_t row, uint8_t column) {
    if (row >= 2 || column >= 16) { return; }
    lcd_enqueue(0x80U | (row == 0 ? column : 0x40U + column), 0);
}

uint8_t lcd_gpio_write_char(char character) {
    return lcd_enqueue((uint8_t)character, 1);
}

void lcd_write_string(const char *str) {
    while (*str != '\0') { lcd_enqueue(*str++, 1); }
}

void TIM4_IRQHandler(void) {
    if (!(TIM4->SR & TIM_SR_UIF)) return;

    TIM4->SR = ~TIM_SR_UIF;

    switch (lcd_state) {
        case LCD_UPPER_HIGH:
            lcd_write_pin(E_PORT, E_PIN, WRITE_HIGH);
            lcd_state = LCD_UPPER_LOW;
            lcd_timer_start(5);
            break;

        case LCD_UPPER_LOW:
            lcd_write_pin(E_PORT, E_PIN, WRITE_LOW);
            lcd_state = LCD_LOWER_SETUP;
            lcd_timer_start(5);
            break;

        case LCD_LOWER_SETUP:
            lcd_gpio_set_nibble(current_transaction.data);
            lcd_state = LCD_LOWER_HIGH;
            lcd_timer_start(5);
            break;

        case LCD_LOWER_HIGH:
            lcd_write_pin(E_PORT, E_PIN, WRITE_HIGH);
            lcd_state = LCD_LOWER_LOW;
            lcd_timer_start(5);
            break;

        case LCD_LOWER_LOW:
            lcd_write_pin(E_PORT, E_PIN, WRITE_LOW);
            lcd_state = LCD_START_BYTE;

            if (!current_transaction.rs &&
                (current_transaction.data == 0x01U ||
                current_transaction.data == 0x02U)) {   // Reset position and clear commands. Requries longer pause
                lcd_timer_start(3000);
            } else {
                lcd_timer_start(60);
            }
            break;

        case LCD_START_BYTE:
            if (!lcd_dequeue()) {
                lcd_state = LCD_IDLE;
                break;
            }

            lcd_write_pin(RS_PORT, RS_PIN, current_transaction.rs);
            lcd_gpio_set_nibble(current_transaction.data >> 4U);

            lcd_state = LCD_UPPER_HIGH;
            lcd_timer_start(5);
            break;

        case LCD_IDLE: 
            break;
    }
}