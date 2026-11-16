#include <stdint.h>
#include "stm32f103xb.h"
#include "ice_stepper.h"
#include "stepper.h"
#include "selector.h"

void break_ice(void) {
    selectStepper(STEPPER_INDEX);
    enableSelector();
    spinDegrees(DEG_IN, MS_IN, DIR_IN);
}

void pour_ice(void) {
    selectStepper(STEPPER_INDEX);
    enableSelector();
    spinDegrees(DEG_OUT, MS_OUT, DIR_OUT);
}