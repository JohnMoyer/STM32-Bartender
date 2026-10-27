#include <stdint.h>
#include "stepper.h"
#include "delay.h"
#include "i2c.h"
#include "lcd.h"
#include "ledtest.h"
#include "button.h"
#include "motor.h"
#include "drinks.h"
#include "valve.h"
#include "stm32f103xb.h"

#define CCW 					1
#define CW  					0
#define ONE_SECOND 				1000
#define ONE_AND_HALF_SECOND 	1500
#define TWO_SECOND 				2000
#define THREE_SECOND 			3000

#define PURGE_MS 				3000
#define VALVE_MS 				8000

#define ICE_MACHINE_MM 			225
#define VALVE_1_MM 				533

extern volatile uint8_t stepper_done;
extern volatile uint32_t steps_remaining;
extern volatile uint32_t steps_total;

static volatile uint8_t btn8 = 0;
static volatile uint8_t btn9 = 0;

typedef enum {
    STATE_IDLE,
	STATE_MOVING_TO_VALVE,
	STATE_MOVING_TO_ICE,
    STATE_ICE_BREAK,      // CCW for 1 second
    STATE_ICE_DISPENSE,   // CW for 4 seconds
    STATE_POURING,
	STATE_OPENING_VALVE,
    STATE_PURGING,
    STATE_MOVING_TO_NEXT,
    STATE_RETURNING_HOME
} MachineState;

static MachineState state = STATE_IDLE;
static uint8_t selected_drink = 0;
static uint8_t current_ingredient = 0;
static uint32_t bar_counter = 0;
static uint16_t current_pos_mm = 0;  				//track position from home

static void move_to(uint16_t position_mm, MachineState next_state,
		const char *message) {
	uint16_t dist = (position_mm > current_pos_mm) ?
			position_mm - current_pos_mm : current_pos_mm - position_mm;
	uint8_t dir = (position_mm > current_pos_mm) ? CW : CCW;

	state = next_state;
	i2c_clear_queue();
	lcd_clear_nb();
	lcd_set_cursor_nb(0, 0);
	lcd_print_nb(message);
	bar_counter = 0;
	moveMM(dist, TWO_SECOND, dir);
}

static void move_to_first_ingredient(void) {
	const Ingredient *ing = &drink_menu[selected_drink].ingredients[0];
	move_to(ing->position_mm, STATE_MOVING_TO_NEXT, "Moving...");
}

static void updateProgressBar(void) {
	bar_counter++;
	if (bar_counter >= 5000) {
		bar_counter = 0;
		if (state == STATE_POURING || state == STATE_PURGING) {
			lcd_progress_bar(pourElapsedMs(), pourDurationMs());
		} else {
			lcd_progress_bar(steps_total - steps_remaining, steps_total);
		}
	}
}

static void show_idle_screen(void) {
	i2c_clear_queue();
	lcd_clear_nb();
	lcd_set_cursor_nb(0, 0);
	lcd_print_nb(drink_menu[selected_drink].name);
	lcd_set_cursor_nb(1, 0);
	lcd_print_nb("Pour      Next>>");
}

int main(void) {
	initLed();
	initI2C();
	lcd_init();
	stepperInit();
	initButtons();
	motorControlInit();
	valveInit();

	show_idle_screen();

	for (;;) {
		i2c_process();

		//btn8 = cycle through drinks
		if (btn8 && state == STATE_IDLE) {
			btn8 = 0;
			selected_drink = (selected_drink + 1) % num_drinks;
			show_idle_screen();
			EXTI->PR = EXTI_PR_PR8;
			EXTI->IMR |= EXTI_IMR_MR8;
		}

		//btn9 = start pouring sequence at the ice machine
		if (btn9 && state == STATE_IDLE) {
		    btn9 = 0;
		    current_ingredient = 0;
		    move_to(ICE_MACHINE_MM, STATE_MOVING_TO_ICE, "Moving to ice...");
		}

		//update progress bar while moving
		if (state == STATE_MOVING_TO_VALVE || state == STATE_MOVING_TO_ICE
				|| state == STATE_MOVING_TO_NEXT
		        || state == STATE_RETURNING_HOME || state == STATE_POURING
		        || state == STATE_PURGING) {
			if (!stepper_done && steps_remaining > 50) {
				updateProgressBar();
			}
		}

		if (state == STATE_POURING) {

			if (stepper_done) {

				stepper_done = 0;
				state = STATE_PURGING;
				const Ingredient *ing =
				&drink_menu[selected_drink].ingredients[current_ingredient];

				i2c_clear_queue();
				lcd_clear_nb();
				lcd_set_cursor_nb(0, 0);
				lcd_print_nb("Clear hose...");
				bar_counter = 0;

				spin_stepper_ms(ing->motor_id, PURGE_MS, 0);

			}

		}

		if (state == STATE_PURGING) {

			if (stepper_done) {

				stepper_done = 0;
				const Drink *drink = &drink_menu[selected_drink];
				current_ingredient++;

				if (current_ingredient < drink->num_ingredients) {

					state = STATE_MOVING_TO_NEXT;
					const Ingredient *ing =
					&drink->ingredients[current_ingredient];

					uint16_t dist =
							(ing->position_mm > current_pos_mm) ?
							  ing->position_mm - current_pos_mm :
							   current_pos_mm - ing->position_mm;

					uint8_t dir =
							(ing->position_mm > current_pos_mm) ? CW : CCW;

					i2c_clear_queue();
					lcd_clear_nb();
					lcd_set_cursor_nb(0, 0);
					lcd_print_nb("Moving...");

					bar_counter = 0;
					moveMM(dist, TWO_SECOND, dir);

				} else {

					state = STATE_RETURNING_HOME;

					i2c_clear_queue();
					lcd_clear_nb();
					lcd_set_cursor_nb(0, 0);
					lcd_print_nb("Returning...");

					bar_counter = 0;
					moveMM(current_pos_mm, THREE_SECOND, CCW);
				}
			}
		}

		if (stepper_done && state != STATE_IDLE && state != STATE_POURING
				&& state != STATE_PURGING) {
			stepper_done = 0;

			    if (state == STATE_MOVING_TO_VALVE) {
					current_pos_mm = VALVE_1_MM;

					lcd_set_cursor_nb(0, 0);
					lcd_print_nb("Dispensing...   ");
					valveOn(1);
					delayStkMs(VALVE_MS);
					valveOff(1);

					move_to_first_ingredient();

			    } else if (state == STATE_MOVING_TO_ICE) {
			        // Arrived at ice machine
			        current_pos_mm = ICE_MACHINE_MM;

			        // Break up ice - CCW 1 second
			        lcd_set_cursor_nb(0, 0);
			        lcd_print_nb("Breaking ice... ");
			        setMotorSpeed(50);
			        motorRunMS(CCW, 1000);

			        // Dispense ice - CW 4 seconds
			        lcd_set_cursor_nb(0, 0);
			        lcd_print_nb("Dispensing ice..");
			        setMotorSpeed(100);
			        motorRunMS(CW, 4000);

			        motorOff();

			        if (drink_menu[selected_drink].includes_valve_1) {
						move_to(VALVE_1_MM, STATE_MOVING_TO_VALVE,
								"Moving to valve");
			        } else {
						move_to_first_ingredient();
			        }

			    } else if (state == STATE_RETURNING_HOME) {
			        current_pos_mm = 0;
			        state = STATE_IDLE;
			        show_idle_screen();

			    } else {
			        // STATE_MOVING_TO_NEXT — arrived at ingredient
			        const Ingredient *ing =
			                &drink_menu[selected_drink].ingredients[current_ingredient];

			        current_pos_mm = ing->position_mm;
			        state = STATE_POURING;

			        i2c_clear_queue();
			        lcd_clear_nb();
			        lcd_set_cursor_nb(0, 0);
			        lcd_print_nb("Pouring...");
			        bar_counter = 0;

			        spin_stepper_ms(ing->motor_id, ing->pour_ms, 1);
			    }
			}
	}
}

void EXTI9_5_IRQHandler(void) {
	if (EXTI->PR & EXTI_PR_PR8) {
		EXTI->PR = EXTI_PR_PR8;
		if (!(GPIOB->IDR & (1 << EXTI_PR_PR8_Pos))) {
			EXTI->IMR &= ~EXTI_IMR_MR8;
			btn8 = 1;
		}
	}
	if (EXTI->PR & EXTI_PR_PR9) {
		EXTI->PR = EXTI_PR_PR9;
		if (!(GPIOB->IDR & (1 << EXTI_PR_PR9_Pos))) {
			EXTI->IMR &= ~EXTI_IMR_MR9;
			btn9 = 1;
		}
	}
}

