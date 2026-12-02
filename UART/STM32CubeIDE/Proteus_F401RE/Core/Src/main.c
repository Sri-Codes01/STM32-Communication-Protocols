
/* USER CODE BEGIN Header */
/*
 * Project: Smart Plant Monitor
 * MCU: STM32F401RE
 * Communication: USART1 (PA9 TX, PA10 RX)
 * LED Activity Indicator: PA5
 */
/* USER CODE END Header */

#include "main.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* Private variables */
UART_HandleTypeDef huart1;

/* Application variables */
static uint32_t machineCounter = 0;
static uint32_t machineRPM = 0;
static uint32_t temperature_x10 = 428;

static uint8_t machineRunning = 0;

static uint8_t rxByte;
static char commandBuffer[32];
static uint8_t commandIndex = 0;
static uint8_t commandOverflow = 0;

static char uartBuffer[150];

static uint32_t lastTelemetryTime = 0;

/* LED timing variables */
static uint32_t ledOffTime = 0;
static uint8_t ledPulseActive = 0;

/* Function prototypes */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);

static void LED_Pulse(void);
static void LED_Service(void);
static void UART_SendText(const char *message);
static void ProcessCommand(void);
static void SendTelemetry(void);

/* ------------------------------------------------ */
/* LED ACTIVITY FUNCTIONS                           */
/* ------------------------------------------------ */

static void LED_Pulse(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);

    ledPulseActive = 1;
    ledOffTime = HAL_GetTick() + 80;
}

static void LED_Service(void)
{
    if (ledPulseActive &&
        (int32_t)(HAL_GetTick() - ledOffTime) >= 0)
    {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
        ledPulseActive = 0;
    }
}

/* ------------------------------------------------ */
/* UART TRANSMISSION                                */
/* ------------------------------------------------ */

static void UART_SendText(const char *message)
{
    uint16_t length = (uint16_t)strlen(message);

    if (HAL_UART_Transmit(&huart1,
                          (uint8_t *)message,
                          length,
                          1000) == HAL_OK)
    {
        LED_Pulse();
    }
}

/* ------------------------------------------------ */
/* COMMAND PROCESSING                               */
/* ------------------------------------------------ */

static void ProcessCommand(void)
{
    if (strcmp(commandBuffer, "START") == 0)
    {
        machineRunning = 1;
        machineRPM = 1450;

        UART_SendText("ACK: MACHINE STARTED\r\n");
    }
    else if (strcmp(commandBuffer, "STOP") == 0)
    {
        machineRunning = 0;
        machineRPM = 0;

        UART_SendText("ACK: MACHINE STOPPED\r\n");
    }
    else if (strcmp(commandBuffer, "RESET") == 0)
    {
        machineCounter = 0;
        machineRunning = 0;
        machineRPM = 0;

        UART_SendText("ACK: MACHINE RESET\r\n");
    }
    else
    {
        UART_SendText("ERROR: UNKNOWN COMMAND\r\n");
    }
}

/* ------------------------------------------------ */
/* TELEMETRY TRANSMISSION                           */
/* ------------------------------------------------ */

static void SendTelemetry(void)
{
    int length;

    length = snprintf(
        uartBuffer,
        sizeof(uartBuffer),
        "Counter: %lu | RPM: %lu | Temperature: %lu.%lu C | Status: %s\r\n",
        (unsigned long)machineCounter,
        (unsigned long)machineRPM,
        (unsigned long)(temperature_x10 / 10U),
        (unsigned long)(temperature_x10 % 10U),
        machineRunning ? "RUNNING" : "STOPPED"
    );

    if (length > 0 && length < sizeof(uartBuffer))
    {
        HAL_UART_Transmit(
            &huart1,
            (uint8_t *)uartBuffer,
            (uint16_t)length,
            1000
        );

        LED_Pulse();
    }
}

/* ------------------------------------------------ */
/* MAIN FUNCTION                                    */
/* ------------------------------------------------ */

int main(void)
{
    HAL_Init();

    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART1_UART_Init();

    /* Startup message */
    UART_SendText(
        "\r\n=== SMART PLANT MONITOR ===\r\n"
        "STM32F401RE UART READY\r\n"
        "Commands: START | STOP | RESET\r\n\r\n"
    );

    lastTelemetryTime = HAL_GetTick();

    while (1)
    {
        /* Receive UART data */
        if (HAL_UART_Receive(&huart1, &rxByte, 1, 5) == HAL_OK)
        {
            /* End of command */
            if (rxByte == '\r' || rxByte == '\n')
            {
                if (commandOverflow)
                {
                    UART_SendText("ERROR: COMMAND TOO LONG\r\n");
                }
                else if (commandIndex > 0)
                {
                    commandBuffer[commandIndex] = '\0';
                    ProcessCommand();
                }

                commandIndex = 0;
                commandOverflow = 0;
            }

            /* Backspace handling */
            else if (rxByte == '\b' || rxByte == 127)
            {
                if (commandIndex > 0)
                {
                    commandIndex--;
                }
            }

            /* Accept printable characters */
            else if (rxByte >= 32 && rxByte <= 126)
            {
                if (commandIndex < sizeof(commandBuffer) - 1)
                {
                    /* Convert lowercase to uppercase */
                    if (rxByte >= 'a' && rxByte <= 'z')
                    {
                        rxByte -= 32;
                    }

                    commandBuffer[commandIndex++] = (char)rxByte;
                }
                else
                {
                    commandOverflow = 1;
                }
            }
        }

        /* Update machine counter every second */
        if ((uint32_t)(HAL_GetTick() - lastTelemetryTime) >= 1000)
        {
            lastTelemetryTime = HAL_GetTick();

            if (machineRunning)
            {
                machineCounter++;
            }

            SendTelemetry();
        }

        /* Turn off activity LED after its pulse */
        LED_Service();
    }
}

/* ------------------------------------------------ */
/* SYSTEM CLOCK CONFIGURATION                      */
/* ------------------------------------------------ */

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();

    __HAL_PWR_VOLTAGESCALING_CONFIG(
        PWR_REGULATOR_VOLTAGE_SCALE2
    );

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType =
        RCC_CLOCKTYPE_HCLK |
        RCC_CLOCKTYPE_SYSCLK |
        RCC_CLOCKTYPE_PCLK1 |
        RCC_CLOCKTYPE_PCLK2;

    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(
            &RCC_ClkInitStruct,
            FLASH_LATENCY_0) != HAL_OK)
    {
        Error_Handler();
    }
}

/* ------------------------------------------------ */
/* USART1 CONFIGURATION                             */
/* ------------------------------------------------ */

static void MX_USART1_UART_Init(void)
{
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }
}

/* ------------------------------------------------ */
/* GPIO CONFIGURATION                               */
/* ------------------------------------------------ */

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    HAL_GPIO_WritePin(
        GPIOA,
        GPIO_PIN_5,
        GPIO_PIN_RESET
    );

    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* ------------------------------------------------ */
/* ERROR HANDLER                                    */
/* ------------------------------------------------ */

void Error_Handler(void)
{
    __disable_irq();

    while (1)
    {
    }
}

#ifdef USE_FULL_ASSERT

void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}

#endif
