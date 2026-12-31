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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define IMU_ADDRESS (0x68 << 1)
#define READING_SIZE 14
#define AXIS_NUMBER 3
#define RAD_TO_DEG (180.0f / 3.14159f)
#define SAMPLE_TIME 10
#define ALPHA 0.98f
#define BASELINE 0.60f
#define K 0.063f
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
void uart_send_message_uint8(uint8_t value);
void uart_send_message_int16(int16_t value);
void uart_send_message_hex(uint8_t value);
void uart_send_message_float(float value);
void uart_send_message_2float(float value1, float value2);
void uart_send_return_space(void);
HAL_StatusTypeDef IMU_init(void);
HAL_StatusTypeDef get_data(uint8_t *data);
HAL_StatusTypeDef calibrate_imu_gyro(int16_t *cal_gyro_avg);
void set_servo_angle(TIM_HandleTypeDef *htim, uint32_t channel, float angle_deg);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  uint8_t data[READING_SIZE];
  int16_t joined_data[READING_SIZE / 2];
  int16_t cal_gyro_avg[3];
  int16_t bias[READING_SIZE / 2] = {0};
  float accel_data_g[3] = {0};
  float gyro_data_dps[3] = {0};


  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  HAL_StatusTypeDef imu_status = IMU_init();
  uart_send_message_uint8(imu_status);

  if (imu_status == HAL_OK) {
	  imu_status = calibrate_imu_gyro(cal_gyro_avg);
  }

  if (imu_status != HAL_OK) {
	  uart_send_message_uint8(imu_status);
	  while(1) {
		  HAL_Delay(250);
		  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
	  }
  }

  for (int i = 0; i < 3; i++) {
	  uart_send_message_int16(cal_gyro_avg[i]);
	  bias[4 + i] = cal_gyro_avg[i];
  }

  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t t_b = HAL_GetTick();
  int counter = 0;
  float angle_acc = 0.0f;
  float pred_angle = 0.0f;
  float final_angle = 0.0f;
  float error = 0.0f;
  float servo_deg = 90.0f;
  set_servo_angle(&htim3, TIM_CHANNEL_1, servo_deg);
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  if(HAL_GetTick() - t_b >= 10) {
		  t_b = t_b + 10;
		  if (get_data(data) == HAL_OK) {
			  for (int i = 0; i < READING_SIZE / 2; i++) {
				  joined_data[i] = ((data[i * 2] << 8) | data[(i * 2) + 1])  - bias[i];
	//			  uart_send_message_int16(joined_data[i]);
			  }
			  for (int i = 0; i < AXIS_NUMBER; i++) {
				  accel_data_g[i] = joined_data[i] / 16384.0f;
				  gyro_data_dps[i] = joined_data[4 + i] / 131.0f;
			  }
			  angle_acc = atan2f(accel_data_g[0], accel_data_g[2]) * RAD_TO_DEG;
			  pred_angle = final_angle - gyro_data_dps[1] * SAMPLE_TIME / 1000.0f;
			  final_angle = (1 - ALPHA) * angle_acc + ALPHA * pred_angle;

			  error = final_angle - BASELINE;
			  if (fabsf(error) > 1.0f) {
				  servo_deg = servo_deg + K * error;
				  if (servo_deg > 180.0f) {
					  servo_deg = 180.0f;
				  } else if (servo_deg < 0.0f) {
					  servo_deg = 0.0f;
				  }
				  set_servo_angle(&htim3, TIM_CHANNEL_1, servo_deg);
			  }

			  counter++;
			  if (counter >= 10) {
				  uart_send_message_2float(final_angle, servo_deg);
				  counter = 0;
			  }
		  }

//		  uart_send_message_float(accel_data_g[1]);
//		  uart_send_message_float(accel_data_g[2]);
//		  uart_send_message_float(gyro_data_dps[0]);
//		  uart_send_message_float(gyro_data_dps[1]);
//		  uart_send_message_float(gyro_data_dps[2]);

//		  set_servo_angle(&htim3, TIM_CHANNEL_1, 90);
	  }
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
void uart_send_message_uint8(uint8_t value) {
	char text[32];
	int length_message = snprintf(text, sizeof(text), "%d\r\n", value);
	HAL_UART_Transmit(&huart2, (uint8_t *)text, length_message, 1000);
}

void uart_send_message_int16(int16_t value) {
	char text[32];
	int length_message = snprintf(text, sizeof(text), "%d\r\n", value);
	HAL_UART_Transmit(&huart2, (uint8_t *)text, length_message, 1000);
}

void uart_send_message_hex(uint8_t value) {
	char text[32];
	int length_message = snprintf(text, sizeof(text), "0x%02X\r\n", value);
	HAL_UART_Transmit(&huart2, (uint8_t *)text, length_message, 1000);
}

void uart_send_message_float(float value) {
	char text[32];
	int length_message = snprintf(text, sizeof(text), "%.2f\r\n", value);
	HAL_UART_Transmit(&huart2, (uint8_t *)text, length_message, 1000);
}
void uart_send_message_2float(float value1, float value2) {
	char text[32];
	int length_message = snprintf(text, sizeof(text), "%.2f %.2f\r\n", value1, value2);
	HAL_UART_Transmit(&huart2, (uint8_t *)text, length_message, 1000);
}

void uart_send_return_space(void) {
	HAL_UART_Transmit(&huart2, (uint8_t *)"\r\n", 2, 1000);
}

HAL_StatusTypeDef IMU_init(void) {
	HAL_StatusTypeDef state;

	uint8_t Whoami;
	uint8_t pWR_MGMT_1;

	HAL_Delay(200);

	state = HAL_I2C_Mem_Read(&hi2c1, IMU_ADDRESS, 0x75, I2C_MEMADD_SIZE_8BIT, &Whoami, sizeof(Whoami), 1000);
	if (state != HAL_OK) {
		return state;
	}
	if (Whoami != 0x70) {
		return HAL_ERROR;
	}

	uart_send_message_hex(Whoami);

	state = HAL_I2C_Mem_Read(&hi2c1, IMU_ADDRESS, 0x6B, I2C_MEMADD_SIZE_8BIT, &pWR_MGMT_1, sizeof(pWR_MGMT_1), 1000);
	if (state != HAL_OK) {
		return state;
	}
	uart_send_message_hex(pWR_MGMT_1);

	uint8_t no_sleep = pWR_MGMT_1 & 0xBF;
	state = HAL_I2C_Mem_Write(&hi2c1, IMU_ADDRESS, 0x6B, I2C_MEMADD_SIZE_8BIT, &no_sleep, sizeof(no_sleep), 100);
	if (state != HAL_OK) {
		return state;
	}

	state = HAL_I2C_Mem_Read(&hi2c1, IMU_ADDRESS, 0x6B, I2C_MEMADD_SIZE_8BIT, &pWR_MGMT_1, sizeof(pWR_MGMT_1), 1000);
	if (state != HAL_OK) {
		return state;
	}
	if ((pWR_MGMT_1 & 0x40) != 0x00) {
		return HAL_ERROR;
	}

	uart_send_message_hex(pWR_MGMT_1);

	return HAL_OK;
}

HAL_StatusTypeDef get_data(uint8_t *data) {
	return HAL_I2C_Mem_Read(&hi2c1, IMU_ADDRESS, 0x3B, I2C_MEMADD_SIZE_8BIT, data, READING_SIZE, 1000);
}

HAL_StatusTypeDef calibrate_imu_gyro(int16_t *cal_gyro_avg) {
	  int32_t cal_gyro[3];
	  uint8_t data[READING_SIZE];
	  int16_t joined_data[7];
	  int samples = 0;

	  for (int i = 0; i < 3; i++) {
		  cal_gyro[i] = 0;
	  }

	  while (samples != 500) {
		  HAL_StatusTypeDef return_status = get_data(data);
		  if (return_status == HAL_OK) {
			  for (int i = 0; i < READING_SIZE / 2; i++) {
				  joined_data[i] = (data[i * 2] << 8) | data[(i * 2) + 1];
			  }
			  cal_gyro[0] += joined_data[4];
			  cal_gyro[1] += joined_data[5];
			  cal_gyro[2] += joined_data[6];
		  } else {return return_status;}
		  samples += 1;
		  HAL_Delay(10);
	  }

	  for (int i = 0; i < 3; i++) {
		  cal_gyro_avg[i] = cal_gyro[i] / 500;
	  }
	  return HAL_OK;
}

void set_servo_angle(TIM_HandleTypeDef *htim, uint32_t channel, float angle_deg) {
	/*500 and 1000
	 * try 250 and 1250*/
	int pulse_min = 500;
	int pulse_max = 1000;
	if (angle_deg > 180) {
		angle_deg = 180;
	} else if (angle_deg < 0) {
		angle_deg = 0;
	}
	uint32_t pulse_length = pulse_min + (angle_deg * (pulse_max - pulse_min) / 180);
	__HAL_TIM_SET_COMPARE(htim, channel, pulse_length);

	/*TEST
//	  for (int i = 0; i <= 360; i++) {
//		  int angle = (i > 180) ? 360 - i : i;
//		  set_servo_angle(&htim3, TIM_CHANNEL_1, angle);
//		  HAL_Delay(100);
//	  }
 */
}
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
