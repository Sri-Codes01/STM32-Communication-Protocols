
#include "main.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>

/* =====================================================
   TARGET SELECTION
   F401RE = 25LC256 EEPROM (Proteus)
   F446RE = W25Q32 NOR Flash (Physical)
   ===================================================== */

#if defined(STM32F401xE)
#define MEMORY_EEPROM

#elif defined(STM32F446xx)
#define MEMORY_FLASH

#else
#error "Unsupported STM32 MCU"
#endif

/* SPI1: PA5 SCK, PA6 MISO, PA7 MOSI
   PA4: Manual active-low CS
   USART2: PA2 TX, PA3 RX */

#define CS_PORT GPIOA
#define CS_PIN  GPIO_PIN_4

#define EEPROM_SIZE       32768UL
#define EEPROM_PAGE_SIZE  64U

#define FLASH_PAGE_SIZE   256U
#define FLASH_SECTOR_SIZE 4096UL

#define MEMORY_ADDRESS    0x000000UL
#define SPI_TIMEOUT       1000U

SPI_HandleTypeDef hspi1;
UART_HandleTypeDef huart2;

static char uartBuffer[180];

static uint32_t machineRPM = 1450;
static int16_t temperature_x10 = 428;
static uint32_t eventCount = 256;

/* =====================================================
   CHIP SELECT
   ===================================================== */

static void SPI_Select(void)
{
    HAL_GPIO_WritePin(CS_PORT, CS_PIN, GPIO_PIN_RESET);
}

static void SPI_Deselect(void)
{
    HAL_GPIO_WritePin(CS_PORT, CS_PIN, GPIO_PIN_SET);
}

/* =====================================================
   UART OUTPUT
   ===================================================== */

static void UART_Send(const char *message)
{
    HAL_UART_Transmit(
        &huart2,
        (uint8_t *)message,
        strlen(message),
        SPI_TIMEOUT
    );
}

static void UART_Printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);

    int n = vsnprintf(
        uartBuffer,
        sizeof(uartBuffer),
        format,
        args
    );

    va_end(args);

    if (n > 0)
    {
        if (n >= (int)sizeof(uartBuffer))
            n = sizeof(uartBuffer) - 1;

        HAL_UART_Transmit(
            &huart2,
            (uint8_t *)uartBuffer,
            (uint16_t)n,
            SPI_TIMEOUT
        );
    }
}

/* =====================================================
   SPI HELPERS
   ===================================================== */

static HAL_StatusTypeDef SPI_Tx(
    const uint8_t *data,
    uint16_t length)
{
    return HAL_SPI_Transmit(
        &hspi1,
        (uint8_t *)data,
        length,
        SPI_TIMEOUT
    );
}

static HAL_StatusTypeDef SPI_Rx(
    uint8_t *data,
    uint16_t length)
{
    uint8_t dummy[64];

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
                SPI_TIMEOUT) != HAL_OK)
        {
            return HAL_ERROR;
        }

        data += chunk;
        length -= chunk;
    }

    return HAL_OK;
}
/* =====================================================
   25LC256 EEPROM DRIVER
   ===================================================== */

#ifdef MEMORY_EEPROM

#define EE_WREN  0x06
#define EE_READ  0x03
#define EE_WRITE 0x02
#define EE_RDSR  0x05
#define EE_WRSR  0x01

static HAL_StatusTypeDef EE_ReadStatus(uint8_t *status)
{
    uint8_t command = EE_RDSR;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Tx(&command, 1);

    if (result == HAL_OK)
        result = SPI_Rx(status, 1);

    SPI_Deselect();

    return result;
}

static HAL_StatusTypeDef EE_WaitReady(void)
{
    uint32_t start = HAL_GetTick();
    uint8_t status;

    while ((HAL_GetTick() - start) < 100U)
    {
        if (EE_ReadStatus(&status) != HAL_OK)
            return HAL_ERROR;

        if ((status & 0x01U) == 0)
            return HAL_OK;

        HAL_Delay(1);
    }

    return HAL_TIMEOUT;
}

static HAL_StatusTypeDef EE_WriteEnable(void)
{
    uint8_t command = EE_WREN;
    uint8_t status = 0;

    SPI_Select();
    HAL_StatusTypeDef result = SPI_Tx(&command, 1);
    SPI_Deselect();

    if (result != HAL_OK)
        return result;

    if (EE_ReadStatus(&status) != HAL_OK)
        return HAL_ERROR;

    UART_Printf("EEPROM STATUS: 0x%02X\r\n", status);

    if ((status & 0x02U) == 0)
    {
        UART_Send("ERROR: WEL NOT SET\r\n");
        return HAL_ERROR;
    }

    return HAL_OK;
}

/* Clear block protection and status-register protection. */

static HAL_StatusTypeDef EE_Unlock(void)
{
    uint8_t status;

    if (EE_ReadStatus(&status) != HAL_OK)
        return HAL_ERROR;

    UART_Printf("Initial status: 0x%02X\r\n", status);

    if ((status & 0x8CU) != 0)
    {
        if (EE_WriteEnable() != HAL_OK)
            return HAL_ERROR;

        uint8_t command[2] = {EE_WRSR, 0x00};

        SPI_Select();

        HAL_StatusTypeDef result = SPI_Tx(command, 2);

        SPI_Deselect();

        if (result != HAL_OK)
            return result;

        if (EE_WaitReady() != HAL_OK)
            return HAL_TIMEOUT;
    }

    if (EE_ReadStatus(&status) != HAL_OK)
        return HAL_ERROR;

    UART_Printf("Final status: 0x%02X\r\n", status);

    if ((status & 0x8CU) != 0)
        return HAL_ERROR;

    return HAL_OK;
}


static HAL_StatusTypeDef EE_Write(
    uint32_t address,
    const uint8_t *data,
    uint16_t length)
{
    uint8_t tx[3 + EEPROM_PAGE_SIZE];

    if (address + length > EEPROM_SIZE)
        return HAL_ERROR;

    while (length > 0)
    {
        uint16_t remaining =
            EEPROM_PAGE_SIZE - (address % EEPROM_PAGE_SIZE);

        uint16_t chunk = length;

        if (chunk > remaining)
            chunk = remaining;

        if (EE_WriteEnable() != HAL_OK)
            return HAL_ERROR;

        /* Build ONE continuous WRITE transaction */
        tx[0] = EE_WRITE;
        tx[1] = (uint8_t)(address >> 8);
        tx[2] = (uint8_t)address;

        memcpy(&tx[3], data, chunk);

        SPI_Select();

        HAL_StatusTypeDef result =
            HAL_SPI_Transmit(
                &hspi1,
                tx,
                3 + chunk,
                SPI_TIMEOUT
            );

        SPI_Deselect();

        if (result != HAL_OK)
            return result;

        if (EE_WaitReady() != HAL_OK)
            return HAL_TIMEOUT;

        address += chunk;
        data += chunk;
        length -= chunk;
    }

    return HAL_OK;
}


static HAL_StatusTypeDef EE_Read(
    uint32_t address,
    uint8_t *data,
    uint16_t length)
{
    uint8_t tx[3 + EEPROM_PAGE_SIZE];
    uint8_t rx[3 + EEPROM_PAGE_SIZE];

    if (address + length > EEPROM_SIZE ||
        length > EEPROM_PAGE_SIZE)
        return HAL_ERROR;

    /* Build the complete READ transaction */
    memset(tx, 0xFF, 3 + length);
    memset(rx, 0x00, 3 + length);

    tx[0] = EE_READ;
    tx[1] = (uint8_t)(address >> 8);
    tx[2] = (uint8_t)address;

    SPI_Select();

    HAL_StatusTypeDef result =
        HAL_SPI_TransmitReceive(
            &hspi1,
            tx,
            rx,
            3 + length,
            SPI_TIMEOUT
        );

    SPI_Deselect();

    if (result != HAL_OK)
        return result;

    /* Ignore command/address response bytes */
    memcpy(data, &rx[3], length);

    return HAL_OK;
}


static HAL_StatusTypeDef Memory_Init(void)
{
    UART_Send("Memory: 25LC256 EEPROM\r\n");

    return EE_Unlock();
}

#define MEMORY_WRITE EE_Write
#define MEMORY_READ  EE_Read

#endif

/* =====================================================
   W25Q32 NOR FLASH DRIVER
   ===================================================== */

#ifdef MEMORY_FLASH

#define FL_WREN  0x06
#define FL_READ  0x03
#define FL_PP    0x02
#define FL_ERASE 0x20
#define FL_RDSR  0x05
#define FL_JEDEC 0x9F

static HAL_StatusTypeDef FL_ReadStatus(uint8_t *status)
{
    uint8_t command = FL_RDSR;

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Tx(&command, 1);

    if (result == HAL_OK)
        result = SPI_Rx(status, 1);

    SPI_Deselect();

    return result;
}

static HAL_StatusTypeDef FL_WaitReady(void)
{
    uint32_t start = HAL_GetTick();
    uint8_t status;

    while ((HAL_GetTick() - start) < 10000U)
    {
        if (FL_ReadStatus(&status) != HAL_OK)
            return HAL_ERROR;

        if ((status & 0x01U) == 0)
            return HAL_OK;

        HAL_Delay(1);
    }

    return HAL_TIMEOUT;
}

static HAL_StatusTypeDef FL_WriteEnable(void)
{
    uint8_t command = FL_WREN;
    uint8_t status;

    SPI_Select();
    HAL_StatusTypeDef result = SPI_Tx(&command, 1);
    SPI_Deselect();

    if (result != HAL_OK)
        return result;

    if (FL_ReadStatus(&status) != HAL_OK)
        return HAL_ERROR;

    if ((status & 0x02U) == 0)
        return HAL_ERROR;

    return HAL_OK;
}

static HAL_StatusTypeDef FL_ReadID(void)
{
    uint8_t command = FL_JEDEC;
    uint8_t id[3];

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Tx(&command, 1);

    if (result == HAL_OK)
        result = SPI_Rx(id, 3);

    SPI_Deselect();

    if (result != HAL_OK)
        return result;

    UART_Printf(
        "JEDEC ID: %02X %02X %02X\r\n",
        id[0], id[1], id[2]
    );

    if (id[0] != 0xEF ||
        id[1] != 0x40 ||
        id[2] != 0x16)
    {
        UART_Send("ERROR: W25Q32 ID MISMATCH\r\n");
        return HAL_ERROR;
    }

    return HAL_OK;
}

static HAL_StatusTypeDef FL_Erase(uint32_t address)
{
    if (FL_WriteEnable() != HAL_OK)
        return HAL_ERROR;

    uint8_t command[4] = {
        FL_ERASE,
        (uint8_t)(address >> 16),
        (uint8_t)(address >> 8),
        (uint8_t)address
    };

    SPI_Select();
    HAL_StatusTypeDef result = SPI_Tx(command, 4);
    SPI_Deselect();

    if (result != HAL_OK)
        return result;

    return FL_WaitReady();
}

static HAL_StatusTypeDef FL_Write(
    uint32_t address,
    const uint8_t *data,
    uint16_t length)
{
    while (length > 0)
    {
        uint16_t remaining =
            FLASH_PAGE_SIZE -
            (uint16_t)(address % FLASH_PAGE_SIZE);

        uint16_t chunk = length;

        if (chunk > remaining)
            chunk = remaining;

        if (FL_WriteEnable() != HAL_OK)
            return HAL_ERROR;

        uint8_t header[4] = {
            FL_PP,
            (uint8_t)(address >> 16),
            (uint8_t)(address >> 8),
            (uint8_t)address
        };

        SPI_Select();

        HAL_StatusTypeDef result = SPI_Tx(header, 4);

        if (result == HAL_OK)
            result = SPI_Tx(data, chunk);

        SPI_Deselect();

        if (result != HAL_OK)
            return result;

        if (FL_WaitReady() != HAL_OK)
            return HAL_TIMEOUT;

        address += chunk;
        data += chunk;
        length -= chunk;
    }

    return HAL_OK;
}

static HAL_StatusTypeDef FL_Read(
    uint32_t address,
    uint8_t *data,
    uint16_t length)
{
    uint8_t header[4] = {
        FL_READ,
        (uint8_t)(address >> 16),
        (uint8_t)(address >> 8),
        (uint8_t)address
    };

    SPI_Select();

    HAL_StatusTypeDef result = SPI_Tx(header, 4);

    if (result == HAL_OK)
        result = SPI_Rx(data, length);

    SPI_Deselect();

    return result;
}

static HAL_StatusTypeDef Memory_Init(void)
{
    UART_Send("Memory: W25Q32 NOR Flash\r\n");

    if (FL_ReadID() != HAL_OK)
        return HAL_ERROR;

    UART_Send("Erasing sector... ");

    if (FL_Erase(MEMORY_ADDRESS) != HAL_OK)
        return HAL_ERROR;

    UART_Send("OK\r\n");

    return HAL_OK;
}

#define MEMORY_WRITE FL_Write
#define MEMORY_READ  FL_Read

#endif

/* =====================================================
   RECORD SERIALIZATION
   10 BYTES PER RECORD
   ===================================================== */

static void PackRecord(uint8_t *data)
{
    data[0] = (uint8_t)(machineRPM >> 24);
    data[1] = (uint8_t)(machineRPM >> 16);
    data[2] = (uint8_t)(machineRPM >> 8);
    data[3] = (uint8_t)machineRPM;

    uint16_t temp = (uint16_t)temperature_x10;

    data[4] = (uint8_t)(temp >> 8);
    data[5] = (uint8_t)temp;

    data[6] = (uint8_t)(eventCount >> 24);
    data[7] = (uint8_t)(eventCount >> 16);
    data[8] = (uint8_t)(eventCount >> 8);
    data[9] = (uint8_t)eventCount;
}

static uint32_t GetU32(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24) |
           ((uint32_t)data[1] << 16) |
           ((uint32_t)data[2] << 8) |
           (uint32_t)data[3];
}

/* =====================================================
   WRITE / READ / VERIFY TEST
   ===================================================== */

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

    PackRecord(record);

    UART_Send("Writing data... ");

    if (MEMORY_WRITE(
            MEMORY_ADDRESS,
            record,
            sizeof(record)) != HAL_OK)
    {
        UART_Send("FAILED\r\n");
        return HAL_ERROR;
    }

    UART_Send("OK\r\n");

    UART_Send("Reading data... ");

    memset(readback, 0, sizeof(readback));

    if (MEMORY_READ(
            MEMORY_ADDRESS,
            readback,
            sizeof(readback)) != HAL_OK)
    {
        UART_Send("FAILED\r\n");
        return HAL_ERROR;
    }

    UART_Send("DONE\r\n");

    if (memcmp(record, readback, sizeof(record)) != 0)
    {
        UART_Send("VERIFY FAILED\r\n");

        for (uint8_t i = 0; i < sizeof(record); i++)
        {
            UART_Printf(
                "Byte %02u: W=%02X R=%02X\r\n",
                i,
                record[i],
                readback[i]
            );
        }

        return HAL_ERROR;
    }

    uint32_t rpm = GetU32(&readback[0]);

    int16_t temp = (int16_t)(
        ((uint16_t)readback[4] << 8) |
        readback[5]
    );

    uint32_t count = GetU32(&readback[6]);

    UART_Send("\r\n=== VERIFIED DATA ===\r\n");

    UART_Printf("RPM: %lu\r\n", (unsigned long)rpm);

    UART_Printf(
        "Temp: %d.%d C\r\n",
        temp / 10,
        (temp < 0 ? -temp : temp) % 10
    );

    UART_Printf("Count: %05lu\r\n", (unsigned long)count);

    UART_Send("\r\nSPI WRITE/READ VERIFICATION PASSED\r\n");

    return HAL_OK;
}

/* =====================================================
   GPIO INITIALIZATION
   ===================================================== */

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* CS inactive HIGH before SPI starts */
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

    /* SPI1 pins: PA5, PA6, PA7 */
    GPIO_InitStruct.Pin =
        GPIO_PIN_5 |
        GPIO_PIN_6 |
        GPIO_PIN_7;

    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USART2 pins: PA2, PA3 */
    GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* =====================================================
   SPI1 CONFIGURATION
   ===================================================== */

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
        Error_Handler();
}

/* =====================================================
   USART2 CONFIGURATION
   ===================================================== */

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
        Error_Handler();
}

/* =====================================================
   SYSTEM CLOCK: HSI 16 MHz
   ===================================================== */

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
        Error_Handler();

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

/* =====================================================
   MAIN
   ===================================================== */

int main(void)
{
    HAL_Init();

    SystemClock_Config();

    MX_GPIO_Init();
    MX_USART2_UART_Init();
    MX_SPI1_Init();

    HAL_Delay(100);

    UART_Send("\r\nSTM32 SPI LOGGER READY\r\n");

    if (RunLogger() != HAL_OK)
    {
        UART_Send("\r\nSPI LOGGER ERROR - CHECK CONNECTIONS\r\n");
    }

    while (1)
    {
        HAL_Delay(1000);
    }
}

/* =====================================================
   ERROR HANDLER
   ===================================================== */

void Error_Handler(void)
{
    __disable_irq();

    while (1)
    {
    }
}
