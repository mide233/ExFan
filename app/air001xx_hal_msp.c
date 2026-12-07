/**
  ******************************************************************************
  * @file    air001xx_hal_msp_template.c
  * @author  MCD Application Team
  * @brief   HAL MSP module.
  *          This file template is located in the HAL folder and should be copied
  *          to the user folder.
  *
  @verbatim
 ===============================================================================
                     ##### How to use this driver #####
 ===============================================================================
    [..]

  @endverbatim
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "air001xx_hal.h"

/** @addtogroup AIR001xx_HAL_Driver
 * @{
 */

/** @defgroup HAL_MSP HAL MSP module driver
 * @brief HAL MSP module.
 * @{
 */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
#define DEF_IOMUX2

/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/** @defgroup HAL_MSP_Private_Functions HAL MSP Private Functions
 * @{
 */

/**
 * @brief  Initializes the Global MSP.
 * @retval None
 */
void HAL_MspInit(void)
{
  __HAL_RCC_SYSCFG_CLK_ENABLE();
  __HAL_RCC_PWR_CLK_ENABLE();
}

/**
 * @brief 初始化I2C的MSP
 */
void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  UNUSED(hi2c);

  __HAL_RCC_SYSCFG_CLK_ENABLE(); /* SYSCFG时钟使能 */
  __HAL_RCC_I2C_CLK_ENABLE();    /* I2C时钟使能 */
  __HAL_RCC_GPIOF_CLK_ENABLE();  /* GPIOF时钟使能 */

  /**I2C引脚配置
  PF0     ------> I2C1_SDA
  PF1     ------> I2C1_SCL
  */
  GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_OD; /* 开漏 */
  GPIO_InitStruct.Pull = GPIO_PULLUP;     /* 上拉 */
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF12_I2C; /* 复用为I2C */
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);    /* GPIO初始化 */

  /* 复位I2C */
  __HAL_RCC_I2C_FORCE_RESET();
  __HAL_RCC_I2C_RELEASE_RESET();
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef *hi2c)
{
  UNUSED(hi2c);
  __HAL_RCC_I2C_FORCE_RESET();
  __HAL_RCC_I2C_RELEASE_RESET();
  __HAL_RCC_I2C_CLK_DISABLE();
}

/**
 * @brief  DeInitializes the Global MSP.
 * @retval None
 */
void HAL_MspDeInit(void)
{
}

/**
 * @brief  Initializes the PPP MSP.
 * @retval None
 */
void HAL_PPP_MspInit(void)
{
}

/**
 * @brief  DeInitializes the PPP MSP.
 * @retval None
 */
void HAL_PPP_MspDeInit(void)
{
}

/**
 * @}
 */

/**
 * @}
 */

/**
 * @}
 */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
