/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define STEPPER_DIR_Pin GPIO_PIN_0
#define STEPPER_DIR_GPIO_Port GPIOA
#define STEPPER_STEP_Pin GPIO_PIN_1
#define STEPPER_STEP_GPIO_Port GPIOA
#define A11B11_Pin GPIO_PIN_2
#define A11B11_GPIO_Port GPIOA
#define A12B12_Pin GPIO_PIN_3
#define A12B12_GPIO_Port GPIOA
#define VALVE_TOGGLE_1_Pin GPIO_PIN_4
#define VALVE_TOGGLE_1_GPIO_Port GPIOA
#define DEC_EN_Pin GPIO_PIN_12
#define DEC_EN_GPIO_Port GPIOB
#define DEC_0_Pin GPIO_PIN_13
#define DEC_0_GPIO_Port GPIOB
#define DEC_1_Pin GPIO_PIN_14
#define DEC_1_GPIO_Port GPIOB
#define DEC_2_Pin GPIO_PIN_15
#define DEC_2_GPIO_Port GPIOB
#define PWM_A_B_Pin GPIO_PIN_8
#define PWM_A_B_GPIO_Port GPIOA
#define LCD_RS_Pin GPIO_PIN_15
#define LCD_RS_GPIO_Port GPIOA
#define LCD_E_Pin GPIO_PIN_3
#define LCD_E_GPIO_Port GPIOB
#define LCD_D4_Pin GPIO_PIN_4
#define LCD_D4_GPIO_Port GPIOB
#define LCD_D5_Pin GPIO_PIN_5
#define LCD_D5_GPIO_Port GPIOB
#define LCD_D6_Pin GPIO_PIN_6
#define LCD_D6_GPIO_Port GPIOB
#define LCD_D7_Pin GPIO_PIN_7
#define LCD_D7_GPIO_Port GPIOB
#define BTN_1_Pin GPIO_PIN_8
#define BTN_1_GPIO_Port GPIOB
#define BTN_1_EXTI_IRQn EXTI9_5_IRQn
#define BTN_2_Pin GPIO_PIN_9
#define BTN_2_GPIO_Port GPIOB
#define BTN_2_EXTI_IRQn EXTI9_5_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
