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
    uint8_t rs;
} lcd_transaction;

typedef enum {
    LCD_IDLE,           // If clearning and returning to (0,0), 3ms
    LCD_START_BYTE,     // Set RS and upper nibble, 5us
    LCD_UPPER_HIGH,     // Bring E high, 5us
    LCD_UPPER_LOW,      // Bring E low, 5us
    LCD_LOWER_SETUP,    // Set lower nibble, 5us
    LCD_LOWER_HIGH,     // Bring E high, 5us
    LCD_LOWER_LOW       // Bring E low, 5us
} lcd_state_t;    
// Allows TIM4 interrupt handler to step through each write quickly
#define LCD_QUEUE_SIZE      161UL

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

#define PB7_3_CLEAR     ((uint32_t)0xFFFFF << 12UL)
#define PB7_3_OUT_PP    ((uint32_t)0x33333 << 12UL)

extern void lcd_gpio_init(void);
extern uint8_t lcd_gpio_clear(void);
extern void lcd_gpio_set_cursor(uint8_t row, uint8_t column);
extern uint8_t lcd_gpio_write_char(char character);
extern void lcd_write_string(const char *str);

#endif