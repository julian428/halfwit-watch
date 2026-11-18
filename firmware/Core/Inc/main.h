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
#include "stm32u0xx_hal.h"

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

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define SCK_Pin GPIO_PIN_1
#define SCK_GPIO_Port GPIOA
#define BMA_INT2_Pin GPIO_PIN_2
#define BMA_INT2_GPIO_Port GPIOA
#define BMA_INT2_EXTI_IRQn EXTI2_3_IRQn
#define BMA_INT1_Pin GPIO_PIN_3
#define BMA_INT1_GPIO_Port GPIOA
#define BMA_INT1_EXTI_IRQn EXTI2_3_IRQn
#define BMA_CS_Pin GPIO_PIN_4
#define BMA_CS_GPIO_Port GPIOA
#define BME_CS_Pin GPIO_PIN_5
#define BME_CS_GPIO_Port GPIOA
#define MISO_Pin GPIO_PIN_6
#define MISO_GPIO_Port GPIOA
#define MOSI_Pin GPIO_PIN_7
#define MOSI_GPIO_Port GPIOA
#define SW2_INT_Pin GPIO_PIN_0
#define SW2_INT_GPIO_Port GPIOB
#define SW2_INT_EXTI_IRQn EXTI0_1_IRQn
#define SW1_INT_Pin GPIO_PIN_1
#define SW1_INT_GPIO_Port GPIOB
#define SW1_INT_EXTI_IRQn EXTI0_1_IRQn
#define LED_EN_Pin GPIO_PIN_8
#define LED_EN_GPIO_Port GPIOA
#define SCL_Pin GPIO_PIN_9
#define SCL_GPIO_Port GPIOA
#define SDA_Pin GPIO_PIN_10
#define SDA_GPIO_Port GPIOA
#define LTR_INT_Pin GPIO_PIN_11
#define LTR_INT_GPIO_Port GPIOA
#define LTR_INT_EXTI_IRQn EXTI4_15_IRQn
#define CLK_INT_Pin GPIO_PIN_12
#define CLK_INT_GPIO_Port GPIOA
#define CLK_INT_EXTI_IRQn EXTI4_15_IRQn
#define SWDIO_Pin GPIO_PIN_13
#define SWDIO_GPIO_Port GPIOA
#define SWCLK_Pin GPIO_PIN_14
#define SWCLK_GPIO_Port GPIOA
#define DRV_EN_Pin GPIO_PIN_3
#define DRV_EN_GPIO_Port GPIOB
#define DISP_EN_Pin GPIO_PIN_4
#define DISP_EN_GPIO_Port GPIOB
#define TX_Pin GPIO_PIN_6
#define TX_GPIO_Port GPIOB
#define LCD_CS_Pin GPIO_PIN_7
#define LCD_CS_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
