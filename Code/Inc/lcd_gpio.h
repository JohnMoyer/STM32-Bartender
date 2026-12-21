#ifndef LCD_GPIO_H_
#define LCD_GPIO_H_

/*
 * tim4 to handle individual write ticks
 * PB7: D7
 * PB6: D6
 * PB5: D5
 * PB4: D4
 * PB3: E
 * PA15: RS
 */

#include <stdint.h>
#include "stm32f103xb.h"

typedef struct {
    uint8_t data;
    uint8_t rs
} lcd_transaction

typedef enum {
    LCD_IDLE,
    LCD_START_BYTE,
    LCD_UPPER_HIGH,
    LCD_UPPER_LOW,
    LCD_LOWER_SETUP,
    LCD_LOWER_HIGH,
    LCD_LOWER_LOW
} lcd_state;    
// Allows TIM4 interrupt handler to step through each write quickly

#define D7_PORT         GPIOB
#define D6_PORT         GPIOB
#define D5_PORT         GPIOB
#define D4_PORT         GPIOB
#define E_PORT          GPIOB
#define RS_PORT         GPIOA

#define D7_PIN          ((uint16_t)0x0080)
#define D6_PIN          ((uint16_t)0x0040)
#define D5_PIN          ((uint16_t)0x0020)
#define D4_PIN          ((uint16_t)0x0010)
#define E_PIN           ((uint16_t)0x0008)
#define RS_PIN          ((uint16_t)0x8000)

#define D7_MSK          ((uint8_t)0x08U)
#define D6_MSK          ((uint8_t)0x04U)
#define D5_MSK          ((uint8_t)0x02U)
#define D4_MSK          ((uint8_t)0x01U)

#define WRITE_LOW       0
#define WRITE_HIGH      1

#define PB7_3_OUT_PP    ((uint32_t)0x3333 << 12UL)

extern void lcd_gpio_init(void);
extern void lcd_gpio_clear(void);
extern void lcd_gpio_set_cursor(uint8_t row, uint8_t column);
extern void lcd_gpio_write_char(char character);
extern void lcd_write_string(const char *str);

#endif