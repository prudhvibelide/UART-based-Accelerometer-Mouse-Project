/*****************************************************************************
* Copyright (C) 2025 by Prudhvi Raj Belide
*
* Redistribution, modification or use of this software in source or binary
* forms is permitted as long as the files maintain this copyright.
*
*****************************************************************************/
/**
* @file bma400_i2c.c
* @brief BMA400 accelerometer I2C driver implementation
*
* @author Prudhvi Raj Belide
* @date April 13, 2025
*
*****************************************************************************/

#include "bma400_i2c.h"
#include "uart.h"

/**
* @brief Initialize I2C peripheral for BMA400 with 8MHz system clock
*/
void I2C_Init(void) {
    /* Enable GPIO and I2C clocks */
    I2C_GPIO_CLK_ENABLE();
    I2C_CLK_ENABLE();

    /* Configure I2C pins as alternate function */
    /* SCL and SDA - Alternate Function */
    I2C_GPIO_PORT->MODER &= ~(GPIO_MODER_MODER8_Msk | GPIO_MODER_MODER9_Msk);
    I2C_GPIO_PORT->MODER |= (GPIO_MODER_MODER8_1 | GPIO_MODER_MODER9_1);

    /* Open-drain output for I2C pins */
    I2C_GPIO_PORT->OTYPER |= (I2C_SCL_PIN | I2C_SDA_PIN);

    /* High speed */
    I2C_GPIO_PORT->OSPEEDR |= ((3U << (8 * 2)) |
                              (3U << (9 * 2)));

    /* Pull-up for I2C pins - use stronger pull-ups */
    I2C_GPIO_PORT->PUPDR &= ~(GPIO_PUPDR_PUPDR8_Msk | GPIO_PUPDR_PUPDR9_Msk);
    I2C_GPIO_PORT->PUPDR |= (GPIO_PUPDR_PUPDR8_0 | GPIO_PUPDR_PUPDR9_0);  /* 01 = Pull-up */

    /* Set alternate function 1 (I2C1) */
    I2C_GPIO_PORT->AFR[1] &= ~(GPIO_AFRH_AFRH0_Msk | GPIO_AFRH_AFRH1_Msk);  /* GPIO_AFRH_AFRHx for pins 8-15 */
    I2C_GPIO_PORT->AFR[1] |= (1 << GPIO_AFRH_AFRH0_Pos) | (1 << GPIO_AFRH_AFRH1_Pos);  /* AF1 = I2C */

    /* Disable I2C before configuration */
    I2C1->CR1 &= ~I2C_CR1_PE;

    /* Configure I2C timing for 8MHz APB clock, standard mode (100kHz) */
    /* Value calculated from STM32CubeMX for 8MHz clock */
    I2C1->TIMINGR = 0x20404768;

    /* Enable I2C */
    I2C1->CR1 |= I2C_CR1_PE;

    /* Add extra delay after initialization */
    for(volatile int i = 0; i < 100000; i++);

    UART_SendString("\r\nI2C Initialized for BMA400\r\n");

    /* Critical delay after I2C initialization */
    Delay_ms(100);
}

/**
* @brief Write a register via I2C
* @param devAddr: Device I2C address
* @param reg: Register address
* @param data: Data to write
* @return 1 if successful, 0 if there was an error
*/
uint8_t I2C_WriteReg(uint8_t devAddr, uint8_t reg, uint8_t data) {
    uint32_t timeout = I2C_TIMEOUT;

    /* Wait for I2C to be ready */
    while (I2C1->ISR & I2C_ISR_BUSY) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C busy timeout!\r\n");
            return 0;
        }
    }

    /* Configure transfer: device address, 2 bytes to send, no auto-end */
    I2C1->CR2 = (devAddr << 1) | (2 << I2C_CR2_NBYTES_Pos);

    /* Generate START condition */
    I2C1->CR2 |= I2C_CR2_START;

    /* Wait for TXIS flag (transmit register empty) */
    timeout = I2C_TIMEOUT;
    while (!(I2C1->ISR & I2C_ISR_TXIS)) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C TXIS timeout!\r\n");
            return 0;
        }
    }

    /* Send register address */
    I2C1->TXDR = reg;

    /* Wait for TXIS flag again */
    timeout = I2C_TIMEOUT;
    while (!(I2C1->ISR & I2C_ISR_TXIS)) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C TXIS timeout for data!\r\n");
            return 0;
        }
    }

    /* Send data */
    I2C1->TXDR = data;

    /* Wait for TC (transfer complete) flag */
    timeout = I2C_TIMEOUT;
    while (!(I2C1->ISR & I2C_ISR_TC)) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C TC timeout!\r\n");
            return 0;
        }
    }

    /* Generate STOP condition */
    I2C1->CR2 |= I2C_CR2_STOP;

    UART_SendString("\r\nWrote Reg 0x");
    UART_SendHex(reg);
    UART_SendString(" = 0x");
    UART_SendHex(data);
    UART_SendString("\r\n");

    return 1;
}

/**
* @brief Read a register via I2C
* @param devAddr: Device I2C address
* @param reg: Register address
* @return Register value or 0 on error
*/
uint8_t I2C_ReadReg(uint8_t devAddr, uint8_t reg) {
    uint32_t timeout = I2C_TIMEOUT;
    uint8_t value;

    /* Wait for I2C to be ready */
    while (I2C1->ISR & I2C_ISR_BUSY) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C busy timeout!\r\n");
            return 0;
        }
    }

    /* Configure write transfer: device address, 1 byte to send, no auto-end */
    I2C1->CR2 = (devAddr << 1) | (1 << I2C_CR2_NBYTES_Pos);

    /* Generate START condition */
    I2C1->CR2 |= I2C_CR2_START;

    /* Wait for TXIS flag (transmit register empty) */
    timeout = I2C_TIMEOUT;
    while (!(I2C1->ISR & I2C_ISR_TXIS)) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C TXIS timeout!\r\n");
            return 0;
        }
    }

    /* Send register address */
    I2C1->TXDR = reg;

    /* Wait for TC (transfer complete) flag */
    timeout = I2C_TIMEOUT;
    while (!(I2C1->ISR & I2C_ISR_TC)) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C TC timeout!\r\n");
            return 0;
        }
    }

    /* Configure read transfer: device address, 1 byte to receive, auto-end */
    I2C1->CR2 = (devAddr << 1) | (1 << I2C_CR2_NBYTES_Pos) | I2C_CR2_RD_WRN | I2C_CR2_AUTOEND;

    /* Generate repeated START condition */
    I2C1->CR2 |= I2C_CR2_START;

    /* Wait for RXNE flag (receive buffer not empty) */
    timeout = I2C_TIMEOUT;
    while (!(I2C1->ISR & I2C_ISR_RXNE)) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C RXNE timeout!\r\n");
            return 0;
        }
    }

    /* Read data */
    value = I2C1->RXDR;

    /* STOP condition is automatically generated with AUTOEND */

    UART_SendString("\r\nRead Reg 0x");
    UART_SendHex(reg);
    UART_SendString(" = 0x");
    UART_SendHex(value);
    UART_SendString("\r\n");

    return value;
}

/**
* @brief Read multiple registers via I2C
* @param devAddr: Device I2C address
* @param reg: Starting register address
* @param buffer: Buffer to store read values
* @param length: Number of bytes to read
*/
void I2C_ReadMulti(uint8_t devAddr, uint8_t reg, uint8_t *buffer, uint8_t length) {
    uint32_t timeout = I2C_TIMEOUT;
    uint8_t i;

    if (length == 0 || buffer == NULL) {
        return;
    }

    /* Wait for I2C to be ready */
    while (I2C1->ISR & I2C_ISR_BUSY) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C busy timeout!\r\n");
            return;
        }
    }

    /* Configure write transfer: device address, 1 byte to send, no auto-end */
    I2C1->CR2 = (devAddr << 1) | (1 << I2C_CR2_NBYTES_Pos);

    /* Generate START condition */
    I2C1->CR2 |= I2C_CR2_START;

    /* Wait for TXIS flag (transmit register empty) */
    timeout = I2C_TIMEOUT;
    while (!(I2C1->ISR & I2C_ISR_TXIS)) {
        if (--timeout == 0) {
            return;
        }
    }

    /* Send register address */
    I2C1->TXDR = reg;

    /* Wait for TC (transfer complete) flag */
    timeout = I2C_TIMEOUT;
    while (!(I2C1->ISR & I2C_ISR_TC)) {
        if (--timeout == 0) {
            UART_SendString("\r\nI2C TC timeout!\r\n");
            return;
        }
    }

    /* Configure read transfer: device address, number of bytes to receive, auto-end */
    I2C1->CR2 = (devAddr << 1) | (length << I2C_CR2_NBYTES_Pos) | I2C_CR2_RD_WRN | I2C_CR2_AUTOEND;

    /* Generate repeated START condition */
    I2C1->CR2 |= I2C_CR2_START;

    /* Read data byte by byte */
    for (i = 0; i < length; i++) {
        /* Wait for RXNE flag (receive buffer not empty) */
        timeout = I2C_TIMEOUT;
        while (!(I2C1->ISR & I2C_ISR_RXNE)) {
            if (--timeout == 0) {
                UART_SendString("\r\nI2C RXNE timeout!\r\n");
                return;
            }
        }

        /* Read data */
        buffer[i] = I2C1->RXDR;
    }

    /* STOP condition is automatically generated with AUTOEND */
}

/**
* @brief Read a register from BMA400
* @param reg: Register address
* @return Register value
*/
uint8_t BMA400_ReadReg(uint8_t reg) {
    return I2C_ReadReg(BMA400_I2C_ADDR, reg);
}

/**
* @brief Write a register to BMA400
* @param reg: Register address
* @param data: Value to write
*/
void BMA400_WriteReg(uint8_t reg, uint8_t data) {
    I2C_WriteReg(BMA400_I2C_ADDR, reg, data);
}

/**
* @brief Minimalist BMA400 hardware diagnostic routine
* @return 1 if chip ID matched, 0 if failed
*/
uint8_t BMA400_SimpleDiagnostic(void) {
    uint8_t chip_id;

    UART_SendString("\r\n--- BMA400 I2C Hardware Diagnostic ---\r\n");

    /* Read the chip ID register */
    UART_SendString("\r\nReading chip ID register (0x00)...\r\n");
    chip_id = BMA400_ReadReg(BMA400_CHIP_ID);

    UART_SendString("\r\nChip ID: 0x");
    UART_SendHex(chip_id);
    UART_SendString("\r\n (Expected: 0x");
    UART_SendHex(BMA400_CHIP_ID_VAL);
    UART_SendString(")\r\n");

    /* Read error register */
    uint8_t err_reg = BMA400_ReadReg(BMA400_ERR_REG);
    UART_SendString("\r\nError register: 0x");
    UART_SendHex(err_reg);
    UART_SendString("\r\n");

    /* Try waking up the device */
    UART_SendString("\r\nAttempting to wake BMA400 from sleep mode...\r\n");
    BMA400_WriteReg(BMA400_POWER_CTRL, 0x04); // Enable accelerometer
    Delay_ms(20);

    /* Read chip ID again */
    chip_id = BMA400_ReadReg(BMA400_CHIP_ID);
    UART_SendString("\r\nChip ID after wakeup: 0x");
    UART_SendHex(chip_id);
    UART_SendString("\r\n");

    if (chip_id != BMA400_CHIP_ID_VAL) {
        UART_SendString("\r\n*** CHIP NOT DETECTED! Please connect BMA400 chip ***\r\n");
    }

    UART_SendString("\r\n--- End Diagnostic ---\r\n");

    return (chip_id == BMA400_CHIP_ID_VAL);
}

/**
* @brief Initialize BMA400 accelerometer
* @return 1 if successful, 0 if failed
*/
uint8_t BMA400_Init(void) {
    uint8_t chip_id;
    uint8_t retry_count = 0;
    const uint8_t max_retries = 5;

    /* Initialize I2C */
    I2C_Init();

    /* Run diagnostic routine first */
    if (BMA400_SimpleDiagnostic()) {
        UART_SendString("\r\nDiagnostic passed! Proceeding with normal initialization...\r\n");
    } else {
        UART_SendString("\r\n*** CHIP NOT DETECTED! Please connect BMA400 chip ***\r\n");
        UART_SendString("\r\nAttempting normal initialization anyway...\r\n");
    }

    /* Add a substantial delay before accessing the sensor */
    Delay_ms(200);

    UART_SendString("\r\nAttempting to read BMA400 chip ID...\r\n");

    /* Try reading chip ID with multiple retries */
    while (retry_count < max_retries) {
        /* Read chip ID to verify communication */
        chip_id = BMA400_ReadReg(BMA400_CHIP_ID);

        UART_SendString("\r\nRead attempt #");
        UART_SendNum(retry_count + 1);
        UART_SendString("\r\n: Chip ID = 0x");
        UART_SendHex(chip_id);
        UART_SendString("\r\n");

        if (chip_id == BMA400_CHIP_ID_VAL) {
            break;
        }

        /* Add a longer delay before retrying */
        Delay_ms(20);
        retry_count++;
    }

    if (chip_id != BMA400_CHIP_ID_VAL) {
        UART_SendString("\r\n*** CHIP NOT DETECTED! Please connect BMA400 chip ***\r\n");
        UART_SendString("\r\nWrong chip ID: 0x");
        UART_SendHex(chip_id);
        UART_SendString("\r\n (expected 0x");
        UART_SendHex(BMA400_CHIP_ID_VAL);
        UART_SendString(")\r\n");
        return 0;
    }

    /* Power control - enable accelerometer with softreset first */
    UART_SendString("\r\nPerforming soft reset...\r\n");
    BMA400_WriteReg(BMA400_CMD, 0xB6);  // Soft reset command
    Delay_ms(50);  /* Wait for reset to complete */

    /* Power control - enable accelerometer */
    UART_SendString("\r\nSetting BMA400 power control...\r\n");
    BMA400_WriteReg(BMA400_POWER_CTRL, 0x04);  // Enable accelerometer
    Delay_ms(20);  /* Wait for power setting to apply */

    /* Verify power settings were applied */
    uint8_t power_ctrl = BMA400_ReadReg(BMA400_POWER_CTRL);
    UART_SendString("\r\nPower control register = 0x");
    UART_SendHex(power_ctrl);
    UART_SendString("\r\n");

    /* Configure ACC_CONFIG0 - ODR: 100Hz (0x05) */
    UART_SendString("\r\nConfiguring BMA400 ODR...\r\n");
    BMA400_WriteReg(BMA400_ACC_CONFIG_0, 0x05);
    Delay_ms(10);

    /* Configure ACC_CONFIG1 - Range: ±2g (00), OSR: Normal mode (00) */
    UART_SendString("\r\nConfiguring BMA400 range...\r\n");
    BMA400_WriteReg(BMA400_ACC_CONFIG_1, 0x00);

    /* Give the sensor time to apply settings */
    Delay_ms(20);

    /* Verify settings were applied by reading back */
    uint8_t config0 = BMA400_ReadReg(BMA400_ACC_CONFIG_0);
    uint8_t config1 = BMA400_ReadReg(BMA400_ACC_CONFIG_1);

    UART_SendString("\r\nConfig registers: CONFIG0=0x");
    UART_SendHex(config0);
    UART_SendString("\r\n, CONFIG1=0x");
    UART_SendHex(config1);
    UART_SendString("\r\n");

    UART_SendString("\r\nBMA400 Initialized successfully\r\n");
    return 1;
}

/**
* @brief Read accelerometer data for all axes at once
* @param x: Pointer to store X-axis data
* @param y: Pointer to store Y-axis data
* @param z: Pointer to store Z-axis data
*/
void BMA400_ReadAccel(int16_t *x, int16_t *y, int16_t *z) {
    uint8_t data[6];

    /* Read all accelerometer data in one transaction */
    I2C_ReadMulti(BMA400_I2C_ADDR, BMA400_ACC_X_LSB, data, 6);

    /* Extract 12-bit signed values from 2 bytes each */
    /* Data format: 12-bit resolution stored in 2 bytes
       LSB[7:4] contain the lower 4 bits, MSB[7:0] contain the upper 8 bits */
    *x = (int16_t)(((data[1] << 4) | (data[0] >> 4)) & 0x0FFF);
    *y = (int16_t)(((data[3] << 4) | (data[2] >> 4)) & 0x0FFF);
    *z = (int16_t)(((data[5] << 4) | (data[4] >> 4)) & 0x0FFF);

    /* Convert to signed values (12-bit 2's complement) */
    if (*x > 2047) *x -= 4096;
    if (*y > 2047) *y -= 4096;
    if (*z > 2047) *z -= 4096;
}

/**
* @brief Read X-axis acceleration
* @return X-axis acceleration value
*/
int16_t BMA400_ReadXAxis(void) {
    uint8_t lsb, msb;
    int16_t x_acc;

    /* Read X-axis LSB and MSB */
    lsb = BMA400_ReadReg(BMA400_ACC_X_LSB);
    msb = BMA400_ReadReg(BMA400_ACC_X_MSB);

    /* Combine MSB and LSB (12-bit resolution) */
    x_acc = (msb << 4) | (lsb >> 4);

    /* Convert to signed value */
    if (x_acc > 2047) {
        x_acc -= 4096;
    }

    return x_acc;
}

/**
* @brief Read Y-axis acceleration
* @return Y-axis acceleration value
*/
int16_t BMA400_ReadYAxis(void) {
    uint8_t lsb, msb;
    int16_t y_acc;

    /* Read Y-axis LSB and MSB */
    lsb = BMA400_ReadReg(BMA400_ACC_Y_LSB);
    msb = BMA400_ReadReg(BMA400_ACC_Y_MSB);

    /* Combine MSB and LSB (12-bit resolution) */
    y_acc = (msb << 4) | (lsb >> 4);

    /* Convert to signed value */
    if (y_acc > 2047) {
        y_acc -= 4096;
    }

    return y_acc;
}

/**
* @brief Read Z-axis acceleration
* @return Z-axis acceleration value
*/
int16_t BMA400_ReadZAxis(void) {
    uint8_t lsb, msb;
    int16_t z_acc;

    /* Read Z-axis LSB and MSB */
    lsb = BMA400_ReadReg(BMA400_ACC_Z_LSB);
    msb = BMA400_ReadReg(BMA400_ACC_Z_MSB);

    /* Combine MSB and LSB (12-bit resolution) */
    z_acc = (msb << 4) | (lsb >> 4);

    /* Convert to signed value */
    if (z_acc > 2047) {
        z_acc -= 4096;
    }

    return z_acc;
}

/**
* @brief Calibrate the accelerometer (establishes zero position)
* @param offsetX: Pointer to store X-axis offset
* @param offsetY: Pointer to store Y-axis offset
* @param offsetZ: Pointer to store Z-axis offset
*/
void Calibrate_Accelerometer(int16_t *offsetX, int16_t *offsetY, int16_t *offsetZ) {
    int32_t sumX = 0, sumY = 0, sumZ = 0;
    int16_t x, y, z;
    const int samples = 50;

    UART_SendString("\r\nCalibrating accelerometer...\r\n");

    /* Take multiple samples and average them */
    for (int i = 0; i < samples; i++) {
        BMA400_ReadAccel(&x, &y, &z);
        sumX += x;
        sumY += y;
        sumZ += z;
        Delay_ms(10);  /* Short delay between samples */
    }

    /* Calculate average offsets */
    *offsetX = (int16_t)(sumX / samples);
    *offsetY = (int16_t)(sumY / samples);
    *offsetZ = (int16_t)(sumZ / samples);

    UART_SendString("\r\nCalibration values: X=");
    UART_SendNum(*offsetX);
    UART_SendString(", Y=");
    UART_SendNum(*offsetY);
    UART_SendString(", Z=");
    UART_SendNum(*offsetZ);
    UART_SendString("\r\n");
}
