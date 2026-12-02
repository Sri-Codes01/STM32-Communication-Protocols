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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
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
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
/* Machine parameters */
uint32_t machineCounter = 0;
uint32_t machineRPM = 0;

int16_t temperature_x10 = 428;

/* Machine state */
uint8_t machineRunning = 0;

/* UART variables */
uint8_t rxByte;
char commandBuffer[32];
uint8_t commandIndex = 0;

char uartBuffer[150];

/* Timing */
uint32_t lastTransmitTime = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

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
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  char startupMessage[] =
      "\r\n=== SMART PLANT MONITOR ===\r\n"
      "STM32F446RE UART READY\r\n"
      "Commands: START | STOP | RESET\r\n\r\n";

  HAL_UART_Transmit(&huart2,
                    (uint8_t *)startupMessage,
                    strlen(startupMessage),
                    HAL_MAX_DELAY);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

	  /* Receive command from PC */
	  if (HAL_UART_Receive(&huart2, &rxByte, 1, 10) == HAL_OK)
	  {
	      if (rxByte == '\r' || rxByte == '\n')
	      {
	          if (commandIndex > 0)
	          {
	              commandBuffer[commandIndex] = '\0';

	              if (strcmp(commandBuffer, "START") == 0)
	              {
	                  machineRunning = 1;
	                  machineRPM = 1450;

	                  char msg[] = "\r\nACK: MACHINE STARTED\r\n";
	                  HAL_UART_Transmit(&huart2,
	                      (uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
	              }
	              else if (strcmp(commandBuffer, "STOP") == 0)
	              {
	                  machineRunning = 0;
	                  machineRPM = 0;

	                  char msg[] = "\r\nACK: MACHINE STOPPED\r\n";
	                  HAL_UART_Transmit(&huart2,
	                      (uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
	              }
	              else if (strcmp(commandBuffer, "RESET") == 0)
	              {
	                  machineCounter = 0;
	                  machineRunning = 0;
	                  machineRPM = 0;

	                  char msg[] = "\r\nACK: COUNTER RESET\r\n";
	                  HAL_UART_Transmit(&huart2,
	                      (uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
	              }
	              else
	              {
	                  char msg[] = "\r\nERROR: UNKNOWN COMMAND\r\n";
	                  HAL_UART_Transmit(&huart2,
	                      (uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
	              }

	              commandIndex = 0;
	          }
	      }
	      else if (commandIndex < sizeof(commandBuffer) - 1)
	      {
	          commandBuffer[commandIndex++] = (char)rxByte;
	      }
	      else
	      {
	          commandIndex = 0;
	      }
	  }

	  /* Periodic machine monitoring */
	  if (HAL_GetTick() - lastTransmitTime >= 1000)
	  {
	      lastTransmitTime = HAL_GetTick();

	      if (machineRunning)
	      {
	          machineCounter++;
	      }

	      snprintf(uartBuffer, sizeof(uartBuffer),
	          "Counter: %lu | RPM: %lu | Temperature: %d.%d C | Status: %s\r\n",
	          (unsigned long)machineCounter,
	          (unsigned long)machineRPM,
	          temperature_x10 / 10,
	          temperature_x10 % 10,
	          machineRunning ? "RUNNING" : "STOPPED");

	      HAL_UART_Transmit(&huart2,
	          (uint8_t *)uartBuffer,
	          strlen(uartBuffer),
	          HAL_MAX_DELAY);
	  }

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

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
