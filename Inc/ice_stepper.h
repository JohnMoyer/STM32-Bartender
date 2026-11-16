#ifndef ICE_STEPPER_H_
#define ICE_STEPPER_H_

#include <stdint.h>

#define STEPPER_INDEX 4

#define DIR_IN 0
#define DIR_OUT 1

#define DEG_IN 90
#define DEG_OUT 1080
#define MS_IN 512
#define MS_OUT 3200

extern void break_ice(void);
extern void pour_ice(void);

#endif /* ICE_STEPPER_H_ */
