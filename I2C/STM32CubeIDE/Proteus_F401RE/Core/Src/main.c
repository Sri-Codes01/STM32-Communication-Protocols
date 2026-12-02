
#include "main.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

I2C_HandleTypeDef hi2c1;

#define PCF8574_BASE_ADDRESS  0x20U
#define I2C_TIMEOUT            100U

/* PCF8574 output mapping:
   P0 = RS
   P1 = RW
   P2 = E
   P3 = Backlight (unused, LCD backlight wired directly)
   P4 = D4
   P5 = D5
   P6 = D6
   P7 = D7
*/

#define LCD_RS  0x01U
#define LCD_EN  0x04U
#define LCD_BL  0x00U

static uint16_t lcdAddress = 0;

static uint32_t machineRPM = 1450;
static int16_t temperature_x10 = 428;
static const char *machineStatus = "RUNNING";

/* Prototypes */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);

static HAL_StatusTypeDef PCF_Write(uint8_t data);
static HAL_StatusTypeDef LCD_WriteNibble(uint8_t nibble, uint8_t rs);
static HAL_StatusTypeDef LCD_Send(uint8_t data, uint8_t rs);
static HAL_StatusTypeDef LCD_Command(uint8_t command);
static HAL_StatusTypeDef LCD_Data(uint8_t data);
static HAL_StatusTypeDef LCD_Init(void);
static HAL_StatusTypeDef LCD_Print(const char *text);
static HAL_StatusTypeDef LCD_Print16(const char *text);
static HAL_StatusTypeDef LCD_Display(void);

/* =========================================
   PCF8574
   ========================================= */

static HAL_StatusTypeDef PCF_Write(uint8_t data)
{
    return HAL_I2C_Master_Transmit(
        &hi2c1,
        lcdAddress,
        &data,
        1,
        I2C_TIMEOUT
    );
}

/* =========================================
   LCD LOW-LEVEL DRIVER
   ========================================= */

static HAL_StatusTypeDef LCD_WriteNibble(
    uint8_t nibble,
    uint8_t rs)
{
    uint8_t output =
        (nibble & 0xF0U) |
        (rs ? LCD_RS : 0U) |
        LCD_BL;

    if (PCF_Write(output) != HAL_OK)
        return HAL_ERROR;

    if (PCF_Write(output | LCD_EN) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(1);

    if (PCF_Write(output & (uint8_t)~LCD_EN) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(1);

    return HAL_OK;
}

static HAL_StatusTypeDef LCD_Send(
    uint8_t data,
    uint8_t rs)
{
    if (LCD_WriteNibble(data & 0xF0U, rs) != HAL_OK)
        return HAL_ERROR;

    if (LCD_WriteNibble((data << 4) & 0xF0U, rs) != HAL_OK)
        return HAL_ERROR;

    return HAL_OK;
}

static HAL_StatusTypeDef LCD_Command(uint8_t command)
{
    HAL_StatusTypeDef result = LCD_Send(command, 0);

    if (command == 0x01U || command == 0x02U)
        HAL_Delay(2);

    return result;
}

static HAL_StatusTypeDef LCD_Data(uint8_t data)
{
    return LCD_Send(data, 1);
}

/* =========================================
   LCD INITIALIZATION
   ========================================= */

static HAL_StatusTypeDef LCD_Init(void)
{
    HAL_Delay(50);

    if (LCD_WriteNibble(0x30, 0) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(5);

    if (LCD_WriteNibble(0x30, 0) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(5);

    if (LCD_WriteNibble(0x30, 0) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(1);

    if (LCD_WriteNibble(0x20, 0) != HAL_OK)
        return HAL_ERROR;

    if (LCD_Command(0x28) != HAL_OK)
        return HAL_ERROR; /* 4-bit, 2-line */

    if (LCD_Command(0x0C) != HAL_OK)
        return HAL_ERROR; /* Display ON */

    if (LCD_Command(0x06) != HAL_OK)
        return HAL_ERROR; /* Entry mode */

    if (LCD_Command(0x01) != HAL_OK)
        return HAL_ERROR; /* Clear display */

    return HAL_OK;
}

/* =========================================
   LCD TEXT FUNCTIONS
   ========================================= */

static HAL_StatusTypeDef LCD_Print(const char *text)
{
    while (*text)
    {
        if (LCD_Data((uint8_t)*text++) != HAL_OK)
            return HAL_ERROR;
    }

    return HAL_OK;
}

static HAL_StatusTypeDef LCD_Print16(const char *text)
{
    char line[16];

    memset(line, ' ', sizeof(line));

    size_t length = strlen(text);

    if (length > 16)
        length = 16;

    memcpy(line, text, length);

    for (uint8_t i = 0; i < 16; i++)
    {
        if (LCD_Data((uint8_t)line[i]) != HAL_OK)
            return HAL_ERROR;
    }

    return HAL_OK;
}

/* =========================================
   REAL-TIME DISPLAY UPDATE
   ========================================= */

static HAL_StatusTypeDef LCD_Display(void)
{
    char line1[17];
    char line2[17];

    snprintf(
        line1,
        sizeof(line1),
        "T:%2d.%1dC RPM:%4lu",
        temperature_x10 / 10,
        temperature_x10 % 10,
        (unsigned long)machineRPM
    );

    snprintf(
        line2,
        sizeof(line2),
        "STATUS: %-7s",
        machineStatus
    );

    if (LCD_Command(0x80) != HAL_OK)
        return HAL_ERROR;

    if (LCD_Print16(line1) != HAL_OK)
        return HAL_ERROR;

    if (LCD_Command(0xC0) != HAL_OK)
        return HAL_ERROR;

    if (LCD_Print16(line2) != HAL_OK)
        return HAL_ERROR;

    return HAL_OK;
}

/* =========================================
   I2C ADDRESS SCANNER
   ========================================= */


static HAL_StatusTypeDef Find_PCF8574(void)
{
    /* PCF8574A with A0, A1, A2 grounded:
       7-bit address = 0x38
       STM32 HAL address = 0x38 << 1 = 0x70
    */

    lcdAddress = (uint16_t)(0x38U << 1);

    if (HAL_I2C_IsDeviceReady(
            &hi2c1,
            lcdAddress,
            3,
            100) == HAL_OK)
    {
        return HAL_OK;
    }

    return HAL_ERROR;
}


/* =========================================
   GPIO CONFIGURATION
   ========================================= */

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* PB8 and PB9: I2C1 AF4 */
    GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;

    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* PA5: Error indicator */
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
}

/* =========================================
   I2C1 CONFIGURATION
   ========================================= */

static void MX_I2C1_Init(void)
{
    __HAL_RCC_I2C1_CLK_ENABLE();

    hi2c1.Instance = I2C1;

    hi2c1.Init.ClockSpeed = 100000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;

    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;

    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;

    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&hi2c1) != HAL_OK)
        Error_Handler();
}

/* =========================================
   SYSTEM CLOCK: HSI 16 MHz
   ========================================= */

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef oscillator = {0};
    RCC_ClkInitTypeDef clock = {0};

    __HAL_RCC_PWR_CLK_ENABLE();

    __HAL_PWR_VOLTAGESCALING_CONFIG(
        PWR_REGULATOR_VOLTAGE_SCALE2
    );

    oscillator.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    oscillator.HSIState = RCC_HSI_ON;
    oscillator.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    oscillator.PLL.PLLState = RCC_PLL_NONE;

    if (HAL_RCC_OscConfig(&oscillator) != HAL_OK)
        Error_Handler();

    clock.ClockType =
        RCC_CLOCKTYPE_SYSCLK |
        RCC_CLOCKTYPE_HCLK |
        RCC_CLOCKTYPE_PCLK1 |
        RCC_CLOCKTYPE_PCLK2;

    clock.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    clock.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clock.APB1CLKDivider = RCC_HCLK_DIV1;
    clock.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&clock, FLASH_LATENCY_0) != HAL_OK)
        Error_Handler();
}

/* =========================================
   MAIN
   ========================================= */

int main(void)
{
    HAL_Init();

    SystemClock_Config();

    MX_GPIO_Init();
    MX_I2C1_Init();

    HAL_Delay(100);

    /* Find PCF8574 address automatically */
    if (Find_PCF8574() != HAL_OK)
    {
        /* Fast LED blink means PCF8574 not detected */
        while (1)
        {
            HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
            HAL_Delay(200);
        }
    }

    if (LCD_Init() != HAL_OK)
        Error_Handler();

    HAL_Delay(100);

    /* Display startup */
    LCD_Command(0x80);
    LCD_Print16("SMART PLANT MON");
    LCD_Command(0xC0);
    LCD_Print16("I2C LCD READY");

    HAL_Delay(1500);

    LCD_Command(0x01);

    while (1)
    {
        if (LCD_Display() != HAL_OK)
        {
            Error_Handler();
        }

        HAL_Delay(1000);
    }
}

/* =========================================
   ERROR HANDLER
   ========================================= */

void Error_Handler(void)
{
    __disable_irq();

    while (1)
    {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
        HAL_Delay(200);
    }
}
