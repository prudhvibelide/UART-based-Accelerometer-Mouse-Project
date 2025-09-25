/*****************************************************************************
* Copyright (C) 2025 by Prudhvi Raj Belide
*
* Redistribution, modification or use of this software in source or binary
* forms is permitted as long as the files maintain this copyright.
*
*****************************************************************************/
/**
* @file bma400_i2c.h
* @brief BMA400 accelerometer I2C driver
*
* @author Prudhvi Raj Belide
* @date April 13, 2025
*
*****************************************************************************/

#ifndef BMA400_I2C_H
#define BMA400_I2C_H

#include <stdint.h>
#include <stddef.h>  /* For NULL */
#include "stm32f0xx.h"
#include "main.h"

/* I2C pin definitions for Nucleo-F091RC */
/* SCL=PB8(D15), SDA=PB9(D14) */
#define I2C_SCL_PIN                 (1U << 8)  // PB8 - D15
#define I2C_SDA_PIN                 (1U << 9)  // PB9 - D14
#define I2C_GPIO_PORT               GPIOB
#define I2C_GPIO_CLK_ENABLE()       (RCC->AHBENR |= RCC_AHBENR_GPIOBEN)
#define I2C_CLK_ENABLE()            (RCC->APB1ENR |= RCC_APB1ENR_I2C1EN)

/* BMA400 I2C addresses (depends on SDO pin connection) */
#define BMA400_I2C_ADDR_SDO_LOW     0x14  // SDO connected to GND (7-bit address)
#define BMA400_I2C_ADDR_SDO_HIGH    0x15  // SDO connected to VCC (7-bit address)
#define BMA400_I2C_ADDR             BMA400_I2C_ADDR_SDO_LOW  // Choose based on your connection

/* BMA400 Register Map */
#define BMA400_CHIP_ID              0x00   // Should return 0x90
#define BMA400_ERR_REG              0x02
#define BMA400_STATUS               0x03
#define BMA400_ACC_X_LSB            0x04
#define BMA400_ACC_X_MSB            0x05
#define BMA400_ACC_Y_LSB            0x06
#define BMA400_ACC_Y_MSB            0x07
#define BMA400_ACC_Z_LSB            0x08
#define BMA400_ACC_Z_MSB            0x09
#define BMA400_TEMP_DATA            0x11
#define BMA400_ACC_CONFIG_0         0x19
#define BMA400_ACC_CONFIG_1         0x1A
#define BMA400_ACC_CONFIG_2         0x1B
#define BMA400_POWER_CONF           0x1C
#define BMA400_POWER_CTRL           0x1D
#define BMA400_CMD                  0x7E

/* BMA400 configuration values */
#define BMA400_CHIP_ID_VAL         0x90    // Expected chip ID value

/* I2C timeout value */
#define I2C_TIMEOUT                 100000  // Timeout counter

/* Function declarations */
void I2C_Init(void);
uint8_t I2C_WriteReg(uint8_t devAddr, uint8_t reg, uint8_t data);
uint8_t I2C_ReadReg(uint8_t devAddr, uint8_t reg);
void I2C_ReadMulti(uint8_t devAddr, uint8_t reg, uint8_t *buffer, uint8_t length);
uint8_t BMA400_Init(void);
uint8_t BMA400_ReadReg(uint8_t reg);
void BMA400_WriteReg(uint8_t reg, uint8_t data);
void BMA400_ReadAccel(int16_t *x, int16_t *y, int16_t *z);
int16_t BMA400_ReadXAxis(void);
int16_t BMA400_ReadYAxis(void);
int16_t BMA400_ReadZAxis(void);
void Calibrate_Accelerometer(int16_t *offsetX, int16_t *offsetY, int16_t *offsetZ);
uint8_t BMA400_SimpleDiagnostic(void);

#endif /* BMA400_I2C_H */
