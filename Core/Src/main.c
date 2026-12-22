/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
uint8_t msg_good[] = "good\r\n";
uint8_t msg_bad0[] = "bad0\r\n";
uint8_t msg_bad1[] = "bad1\r\n";
uint8_t msg_bad2[] = "bad2\r\n";
uint8_t mem_sensor;
char texto[32];
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
	uint8_t pWR_MGMT_1;
	char text_pwr[16];
	char text_error[16];
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  HAL_Delay(100);
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  HAL_StatusTypeDef error_read = HAL_I2C_Mem_Read(&hi2c1, 0x68 << 1, 0x6B, I2C_MEMADD_SIZE_8BIT, &pWR_MGMT_1, sizeof(pWR_MGMT_1), 1000);
  if (error_read != HAL_OK) {
 		 		 HAL_UART_Transmit(&huart2, msg_bad0, strlen((char *)msg_bad0), 1000);
 		 		 int length_error = snprintf(text_error, sizeof(text_error), "%d\r\n", error_read);
 		 		 HAL_UART_Transmit(&huart2, (uint8_t *)text_error, length_error, 1000);
 		 		 HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
 		 		 int pinwhat8 = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_8);
 		 		 int pinwhat9 = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_9);
 		 		 length_error = snprintf(text_error, sizeof(text_error), "%d\r\n", pinwhat8);
 		 		 HAL_UART_Transmit(&huart2, (uint8_t *)text_error, length_error, 1000);
 		 		 length_error = snprintf(text_error, sizeof(text_error), "%d\r\n", pinwhat9);
 		 		 HAL_UART_Transmit(&huart2, (uint8_t *)text_error, length_error, 1000);
 		 	  } else {
 		 		  int length_pwr = snprintf(text_pwr, sizeof(text_pwr), "0x%02X\r\n", pWR_MGMT_1);
	 			  HAL_UART_Transmit(&huart2, (uint8_t *)text_pwr, length_pwr, 100);
 		 		  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
 		 		  uint8_t no_sleep = pWR_MGMT_1 & 0xBF;
 		 		  if (HAL_I2C_Mem_Write(&hi2c1, 0x68 << 1, 0x6B, I2C_MEMADD_SIZE_8BIT, &no_sleep, sizeof(no_sleep), 100) != HAL_OK) {
 		 		 		 		 HAL_UART_Transmit(&huart2, msg_bad1, strlen((char *)msg_bad1), 1000);
 		 		 		 		 HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
 		 		 		 	  } else {

 		 		 		 		  HAL_I2C_Mem_Read(&hi2c1, 0x68 << 1, 0x6B, I2C_MEMADD_SIZE_8BIT, &pWR_MGMT_1, sizeof(pWR_MGMT_1), 100);
 		 		 		 		  int length_pwr = snprintf(text_pwr, sizeof(text_pwr), "0x%02X\r\n", pWR_MGMT_1);
 		 			 			  HAL_UART_Transmit(&huart2, (uint8_t *)text_pwr, length_pwr, 100);
 		 		 		 		  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
 		 		 		 	  }
 		 	  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */

}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
