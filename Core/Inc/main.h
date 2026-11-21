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

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* Call after MX_TIM2_Init(), from the main thread. Speeds: -100..100. */
void Car_SetSpeed(int left, int right);
void Car_Stop(void);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define TB6612_PWMA_Pin GPIO_PIN_2
#define TB6612_PWMA_GPIO_Port GPIOA
#define TB6612_PWMB_Pin GPIO_PIN_3
#define TB6612_PWMB_GPIO_Port GPIOA
#define TB6612_AIN1_Pin GPIO_PIN_4
#define TB6612_AIN1_GPIO_Port GPIOA
#define TB6612_AIN2_Pin GPIO_PIN_5
#define TB6612_AIN2_GPIO_Port GPIOA
#define TB6612_BIN1_Pin GPIO_PIN_6
#define TB6612_BIN1_GPIO_Port GPIOA
#define TB6612_BIN2_Pin GPIO_PIN_7
#define TB6612_BIN2_GPIO_Port GPIOA
#define IR_RIGHT_OUTER_Pin GPIO_PIN_15
#define IR_RIGHT_OUTER_GPIO_Port GPIOB
#define IR_LEFT_INNER_Pin GPIO_PIN_6
#define IR_LEFT_INNER_GPIO_Port GPIOB
#define IR_RIGHT_INNER_Pin GPIO_PIN_7
#define IR_RIGHT_INNER_GPIO_Port GPIOB
#define IR_LEFT_OUTER_Pin GPIO_PIN_8
#define IR_LEFT_OUTER_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
