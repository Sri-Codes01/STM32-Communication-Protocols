
/*
 * PROJECT: SMART PLANT SPI DATA LOGGER
 *
 * SPI1:
 * PA5 = SCK
 * PA6 = MISO
 * PA7 = MOSI
 * PA4 = CS (active LOW)
 *
 * USART2:
 * PA2 = TX
 * PA3 = RX
 *
 * STM32F401RE -> 25LC256 EEPROM (Proteus)
 * STM32F446xx -> W25Q32 NOR Flash (Physical)
 */

#include "main.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>

/* =========================================================
   AUTOMATIC MEMORY SELECTION
   ========================================================= */

#if defined(STM32F401xE)
    #define MEMORY_25LC256

#elif defined(STM32F446xx)
    #define MEMORY_W25Q32

#else
    #error "Unsupported STM32 target"
#endif

/* =========================================================
   CONFIGURATION
   ========================================================= */

#define SPI_LOG_ADDRESS       0x000000UL
#define LOG_RECORD_COUNT      5U
#define LOG_RECORD_SIZE       16U

#define SPI_TIMEOUT_MS        1000U
#define EEPROM_TIMEOUT_MS     1000U
#define FLASH_TIMEOUT_MS      10000U

#define FLASH_SECTOR_SIZE     4096U
#define FLASH_PAGE_SIZE       256U
#define EEPROM_PAGE_SIZE      64U

/* =========================================================
   HAL HANDLES
   ========================================================= */

SPI_HandleTypeDef hspi1;
UART_HandleTypeDef huart2;

/* =========================================================
   MACHINE DATA
   ========================================================= */

static uint32_t machineRPM = 1450;
static int16_t temperature_x10 = 428;
static uint32_t eventCount = 256;

static char uartBuffer[180];

/* =========================================================
   CHIP SELECT
   ========================================================= */

static void SPI_Select(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
}

static void SPI_Deselect(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}

/* =========================================================
   UART OUTPUT
   ========================================================= */

static void UART_Send(const char *text)
{
    HAL_UART_Transmit(
        &huart2,
        (uint8_t *)text,
        (uint16_t)strlen(text),
        SPI_TIMEOUT_MS
    );
}

static void UART_Printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);

    int length = vsnprintf(
        uartBuffer,
        sizeof(uartBuffer),
        format,
        args
    );

    va_end(args);

    if (length > 0)
    {
        if (length >= sizeof(uartBuffer))
            length = sizeof(uartBuffer) - 1;

        HAL_UART_Transmit(
            &huart2,
            (uint8_t *)uartBuffer,
            (uint16_t)length,
            SPI_TIMEOUT_MS
        );
    }
}

/* =========================================================
   SPI TRANSFER HELPERS
   ========================================================= */

static HAL_StatusTypeDef SPI_Send(const uint8_t *data,
                                  uint16_t length)
{
    return HAL_SPI_Transmit(
        &hspi1,
        (uint8_t *)data,
        length,
        SPI_TIMEOUT_MS
    );
}

static HAL_StatusTypeDef SPI_ReadBytes(uint8_t *data,
                                       uint16_t length)
{
    uint8_t dummy[32];

    memset(dummy, 0xFF, sizeof(dummy));

    while (length > 0)
    {
        uint16_t chunk = length;

        if (chunk > sizeof(dummy))
            chunk = sizeof(dummy);

        if (HAL_SPI_TransmitReceive(
                &hspi1,
                dummy,
                data,
                chunk,
                SPI_TIMEOUT_MS) != HAL_OK)
        {
            return HAL_ERROR;
        }

        data += chunk;
        length -= chunk;
    }

    return HAL_OK;
}

/* =========================================================
   25LC256 EEPROM DRIVER
   ========================================================= */

#ifdef MEMORY_25LC256

#define EEPROM_WREN       0x06
#define EEPROM_READ       0x03
#define EEPROM_WRITE      0x02
#define EEPROM_RDSR       0x05

static HAL_StatusTypeDef EEPROM_WriteEnable(void)
{
    uint8_t command = EEPROM_WREN;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Send(&command, 1);

    SPI_Deselect();

    return result;
}

static HAL_StatusTypeDef EEPROM_ReadStatus(uint8_t *status)
{
    uint8_t command = EEPROM_RDSR;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Send(&command, 1);

    if (result == HAL_OK)
        result = SPI_ReadBytes(status, 1);

    SPI_Deselect();

    return result;
}

static HAL_StatusTypeDef EEPROM_WaitReady(uint32_t timeout)
{
    uint32_t start = HAL_GetTick();
    uint8_t status = 0xFF;

    while ((HAL_GetTick() - start) < timeout)
    {
        if (EEPROM_ReadStatus(&status) != HAL_OK)
            return HAL_ERROR;

        if ((status & 0x01U) == 0U)
            return HAL_OK;

        HAL_Delay(1);
    }

    return HAL_TIMEOUT;
}

static HAL_StatusTypeDef EEPROM_Write(uint32_t address,
                                      const uint8_t *data,
                                      uint16_t length)
{
    while (length > 0)
    {
        uint16_t pageRemaining =
            EEPROM_PAGE_SIZE - (address % EEPROM_PAGE_SIZE);

        uint16_t chunk = length;

        if (chunk > pageRemaining)
            chunk = pageRemaining;

        if (address + chunk > 32768UL)
            return HAL_ERROR;

        if (EEPROM_WriteEnable() != HAL_OK)
            return HAL_ERROR;

        uint8_t header[3];

        header[0] = EEPROM_WRITE;
        header[1] = (uint8_t)(address >> 8);
        header[2] = (uint8_t)address;

        SPI_Select();

        HAL_StatusTypeDef result = SPI_Send(header, 3);

        if (result == HAL_OK)
            result = SPI_Send(data, chunk);

        SPI_Deselect();

        if (result != HAL_OK)
            return result;

        if (EEPROM_WaitReady(EEPROM_TIMEOUT_MS) != HAL_OK)
            return HAL_TIMEOUT;

        address += chunk;
        data += chunk;
        length -= chunk;
    }

    return HAL_OK;
}

static HAL_StatusTypeDef EEPROM_Read(uint32_t address,
                                     uint8_t *data,
                                     uint16_t length)
{
    if (address + length > 32768UL)
        return HAL_ERROR;

    uint8_t header[3];

    header[0] = EEPROM_READ;
    header[1] = (uint8_t)(address >> 8);
    header[2] = (uint8_t)address;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Send(header, 3);

    if (result == HAL_OK)
        result = SPI_ReadBytes(data, length);

    SPI_Deselect();

    return result;
}

#endif

/* =========================================================
   W25Q32 NOR FLASH DRIVER
   ========================================================= */

#ifdef MEMORY_W25Q32

#define FLASH_WREN          0x06
#define FLASH_READ          0x03
#define FLASH_PAGE_PROGRAM  0x02
#define FLASH_SECTOR_ERASE  0x20
#define FLASH_RDSR1         0x05
#define FLASH_JEDEC_ID      0x9F

static HAL_StatusTypeDef FLASH_WriteEnable(void)
{
    uint8_t command = FLASH_WREN;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Send(&command, 1);

    SPI_Deselect();

    return result;
}

static HAL_StatusTypeDef FLASH_ReadStatus(uint8_t *status)
{
    uint8_t command = FLASH_RDSR1;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Send(&command, 1);

    if (result == HAL_OK)
        result = SPI_ReadBytes(status, 1);

    SPI_Deselect();

    return result;
}

static HAL_StatusTypeDef FLASH_WaitReady(uint32_t timeout)
{
    uint32_t start = HAL_GetTick();
    uint8_t status = 0xFF;

    while ((HAL_GetTick() - start) < timeout)
    {
        if (FLASH_ReadStatus(&status) != HAL_OK)
            return HAL_ERROR;

        if ((status & 0x01U) == 0U)
            return HAL_OK;

        HAL_Delay(1);
    }

    return HAL_TIMEOUT;
}

static HAL_StatusTypeDef FLASH_ReadID(uint8_t *id)
{
    uint8_t command = FLASH_JEDEC_ID;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Send(&command, 1);

    if (result == HAL_OK)
        result = SPI_ReadBytes(id, 3);

    SPI_Deselect();

    return result;
}

static HAL_StatusTypeDef FLASH_EraseSector(uint32_t address)
{
    if (FLASH_WriteEnable() != HAL_OK)
        return HAL_ERROR;

    uint8_t command[4];

    command[0] = FLASH_SECTOR_ERASE;
    command[1] = (uint8_t)(address >> 16);
    command[2] = (uint8_t)(address >> 8);
    command[3] = (uint8_t)address;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Send(command, 4);

    SPI_Deselect();

    if (result != HAL_OK)
        return result;

    return FLASH_WaitReady(FLASH_TIMEOUT_MS);
}

static HAL_StatusTypeDef FLASH_Write(uint32_t address,
                                     const uint8_t *data,
                                     uint16_t length)
{
    while (length > 0)
    {
        uint16_t pageRemaining =
            FLASH_PAGE_SIZE - (address % FLASH_PAGE_SIZE);

        uint16_t chunk = length;

        if (chunk > pageRemaining)
            chunk = pageRemaining;

        if (FLASH_WriteEnable() != HAL_OK)
            return HAL_ERROR;

        uint8_t header[4];

        header[0] = FLASH_PAGE_PROGRAM;
        header[1] = (uint8_t)(address >> 16);
        header[2] = (uint8_t)(address >> 8);
        header[3] = (uint8_t)address;

        SPI_Select();

        HAL_StatusTypeDef result = SPI_Send(header, 4);

        if (result == HAL_OK)
            result = SPI_Send(data, chunk);

        SPI_Deselect();

        if (result != HAL_OK)
            return result;

        if (FLASH_WaitReady(FLASH_TIMEOUT_MS) != HAL_OK)
            return HAL_TIMEOUT;

        address += chunk;
        data += chunk;
        length -= chunk;
    }

    return HAL_OK;
}

static HAL_StatusTypeDef FLASH_Read(uint32_t address,
                                    uint8_t *data,
                                    uint16_t length)
{
    uint8_t header[4];

    header[0] = FLASH_READ;
    header[1] = (uint8_t)(address >> 16);
    header[2] = (uint8_t)(address >> 8);
    header[3] = (uint8_t)address;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Send(header, 4);

    if (result == HAL_OK)
        result = SPI_ReadBytes(data, length);

    SPI_Deselect();

    return result;
}

#endif

/* =========================================================
   GENERIC MEMORY INTERFACE
   ========================================================= */

static HAL_StatusTypeDef Memory_Init(void)
{
#ifdef MEMORY_25LC256

    uint8_t status;

    if (EEPROM_ReadStatus(&status) != HAL_OK)
        return HAL_ERROR;

    UART_Send("Memory: 25LC256 EEPROM\r\n");

    return HAL_OK;

#elif defined(MEMORY_W25Q32)

    uint8_t id[3];

    if (FLASH_ReadID(id) != HAL_OK)
        return HAL_ERROR;

    UART_Printf(
        "JEDEC ID: %02X %02X %02X\r\n",
        id[0], id[1], id[2]
    );

    if (id[0] != 0xEF || id[1] != 0x40 || id[2] != 0x16)
        return HAL_ERROR;

    UART_Send("Memory: W25Q32 NOR Flash\r\n");

    UART_Send("Erasing sector... ");

    if (FLASH_EraseSector(SPI_LOG_ADDRESS) != HAL_OK)
        return HAL_ERROR;

    UART_Send("OK\r\n");

    return HAL_OK;

#endif
}

static HAL_StatusTypeDef Memory_Write(uint32_t address,
                                      const uint8_t *data,
                                      uint16_t length)
{
#ifdef MEMORY_25LC256
    return EEPROM_Write(address, data, length);
#else
    return FLASH_Write(address, data, length);
#endif
}

static HAL_StatusTypeDef Memory_Read(uint32_t address,
                                     uint8_t *data,
                                     uint16_t length)
{
#ifdef MEMORY_25LC256
    return EEPROM_Read(address, data, length);
#else
    return FLASH_Read(address, data, length);
#endif
}

/* =========================================================
   PROCESS RECORD SERIALIZATION
   10 DATA BYTES PER RECORD
   ========================================================= */

static void PackRecord(uint8_t *data,
                       uint32_t rpm,
                       int16_t temperature,
                       uint32_t count)
{
    uint16_t temp = (uint16_t)temperature;

    data[0] = (uint8_t)(rpm >> 24);
    data[1] = (uint8_t)(rpm >> 16);
    data[2] = (uint8_t)(rpm >> 8);
    data[3] = (uint8_t)rpm;

    data[4] = (uint8_t)(temp >> 8);
    data[5] = (uint8_t)temp;

    data[6] = (uint8_t)(count >> 24);
    data[7] = (uint8_t)(count >> 16);
    data[8] = (uint8_t)(count >> 8);
    data[9] = (uint8_t)count;
}

static uint32_t UnpackU32(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24) |
           ((uint32_t)data[1] << 16) |
           ((uint32_t)data[2] << 8) |
           ((uint32_t)data[3]);
}

/* =========================================================
   LOGGER TEST
   ========================================================= */

static HAL_StatusTypeDef RunLogger(void)
{
    uint8_t record[10];
    uint8_t readback[10];

    UART_Send("\r\n=== SPI DATA LOGGER ===\r\n");

    if (Memory_Init() != HAL_OK)
    {
        UART_Send("ERROR: MEMORY INITIALIZATION FAILED\r\n");
        return HAL_ERROR;
    }

    UART_Send("\r\n");

    for (uint32_t i = 0; i < LOG_RECORD_COUNT; i++)
    {
        uint32_t address =
            SPI_LOG_ADDRESS + (i * LOG_RECORD_SIZE);

        PackRecord(
            record,
            machineRPM,
            temperature_x10,
            eventCount + i
        );

        UART_Printf(
            "Writing record %lu ... ",
            (unsigned long)(i + 1)
        );

        if (Memory_Write(address, record, sizeof(record)) != HAL_OK)
        {
            UART_Send("FAILED\r\n");
            return HAL_ERROR;
        }

        UART_Send("OK\r\n");

        UART_Printf(
            "Reading record %lu ... ",
            (unsigned long)(i + 1)
        );

        memset(readback, 0, sizeof(readback));

        if (Memory_Read(address, readback, sizeof(readback)) != HAL_OK)
        {
            UART_Send("FAILED\r\n");
            return HAL_ERROR;
        }

        if (memcmp(record, readback, sizeof(record)) != 0)
        {
            UART_Send("VERIFY FAILED\r\n");
            return HAL_ERROR;
        }

        UART_Send("OK\r\n");

        HAL_Delay(1000);
    }

    UART_Send("\r\n=== READ-BACK RESULT ===\r\n");

    uint32_t lastAddress =
        SPI_LOG_ADDRESS +
        ((LOG_RECORD_COUNT - 1U) * LOG_RECORD_SIZE);

    if (Memory_Read(lastAddress, readback, sizeof(readback)) != HAL_OK)
        return HAL_ERROR;

    uint32_t rpm = UnpackU32(&readback[0]);

    int16_t temp = (int16_t)(
        ((uint16_t)readback[4] << 8) |
        readback[5]
    );

    uint32_t count = UnpackU32(&readback[6]);

    UART_Printf("RPM: %lu\r\n", (unsigned long)rpm);

    UART_Printf(
        "Temp: %d.%d C\r\n",
        temp / 10,
        (temp < 0 ? -temp : temp) % 10
    );

    UART_Printf(
        "Count: %05lu\r\n",
        (unsigned long)count
    );

    UART_Send("\r\nSPI WRITE/READ VERIFICATION PASSED\r\n");

    return HAL_OK;
}

/* =========================================================
   GPIO INITIALIZATION
   ========================================================= */

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* Flash Chip Select: inactive HIGH */
    HAL_GPIO_WritePin(
        GPIOA,
        GPIO_PIN_4,
        GPIO_PIN_SET
    );

    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* SPI1: PA5, PA6, PA7 - AF5 */
    GPIO_InitStruct.Pin =
        GPIO_PIN_5 |
        GPIO_PIN_6 |
        GPIO_PIN_7;

    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USART2: PA2 TX, PA3 RX - AF7 */
    GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* =========================================================
   SPI1 INITIALIZATION
   MODE 0, 4 MHz
   ========================================================= */

static void MX_SPI1_Init(void)
{
    __HAL_RCC_SPI1_CLK_ENABLE();

    hspi1.Instance = SPI1;

    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;

    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;

    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;

    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;

    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.CRCPolynomial = 10;

    if (HAL_SPI_Init(&hspi1) != HAL_OK)
    {
        Error_Handler();
    }
}

/* =========================================================
   USART2 INITIALIZATION
   115200, 8-N-1
   ========================================================= */

static void MX_USART2_UART_Init(void)
{
    __HAL_RCC_USART2_CLK_ENABLE();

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
}

/* =========================================================
   SYSTEM CLOCK: HSI 16 MHz
   ========================================================= */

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
    RCC_OscInitStruct.HSICalibrationValue =
        RCC_HSICALIBRATION_DEFAULT;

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

/* =========================================================
   MAIN
   ========================================================= */

int main(void)
{
    HAL_Init();

    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART2_UART_Init();
    MX_SPI1_Init();

    HAL_Delay(100);

    UART_Send("\r\nSTM32 SPI LOGGER READY\r\n");

    RunLogger();

    /* Keep the result visible; do not erase memory again. */
    while (1)
    {
        HAL_Delay(1000);
    }
}

/* =========================================================
   ERROR HANDLER
   ========================================================= */

void Error_Handler(void)
{
    __disable_irq();

    while (1)
    {
    }
}
