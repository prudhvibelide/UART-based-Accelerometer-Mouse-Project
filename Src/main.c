/*****************************************************************************
* Copyright (C) 2025 by Prudhvi Raj Belide
*
* Redistribution, modification or use of this software in source or binary
* forms is permitted as long as the files maintain this copyright.
*
*****************************************************************************/
/**
* @file main.c
* @brief UART based Mouse program with test mode for STM32F0 Nucleo-64 board
*
* @author Prudhvi Raj Belide
* @date April 13, 2025
*
*****************************************************************************/

#include <stddef.h>  /* For NULL */
#include "stm32f0xx.h"
#include "main.h"

#include "bma400_i2c.h"
#include "uart.h"
#include "gpio.h"
#include "test.h"  /* Added test header */

/* Global variables */
SystemState currentState = STATE_INIT;
uint32_t systemTime = 0;
uint32_t lastSensorReadTime = 0;
uint32_t lastTransmitTime = 0;
int16_t accelX, accelY, accelZ;
int16_t offsetX, offsetY, offsetZ;
uint8_t leftBtnState = BTN_RELEASED;
uint8_t rightBtnState = BTN_RELEASED;
uint8_t leftBtnPrev = BTN_RELEASED;
uint8_t rightBtnPrev = BTN_RELEASED;
uint32_t leftBtnTime = 0;
uint32_t rightBtnTime = 0;

/* Flag for test mode */
uint8_t testMode = 0;  /* Set to 1 to run tests instead of normal operation */

/* Timing related constants */
#define SENSOR_SAMPLE_PERIOD       10      // Sample accelerometer every 10ms
#define UART_TRANSMIT_PERIOD       50      // Send mouse updates every 50ms


/**
* @brief Configure the system clock
*/
void SystemClock_Config(void) {
    /* Reset clock configuration to defaults */
    RCC->CR &= ~(RCC_CR_PLLON | RCC_CR_CSSON | RCC_CR_HSEBYP);

    /* Enable HSI */
    RCC->CR |= RCC_CR_HSION;
    while(!(RCC->CR & RCC_CR_HSIRDY));

    /* Select HSI as SYSCLK source */
    RCC->CFGR &= ~RCC_CFGR_SW;
    while((RCC->CFGR & RCC_CFGR_SWS) != 0);

    /* Disable PLL */
    RCC->CR &= ~RCC_CR_PLLON;
    while((RCC->CR & RCC_CR_PLLRDY) != 0);

    /* Configure flash latency for 8MHz */
    FLASH->ACR &= ~FLASH_ACR_LATENCY;

    /* Set SystemCoreClock to 8MHz */
    SystemCoreClock = 8000000;  /* 8MHz HSI */
}



/**
* @brief Main program entry point
*
* @return int (not used)
*/
int main(void) {

    //SystemClock_Config();

    /* Initialize system */
    SysTick_Config(SystemCoreClock / 1000);  /* Configure SysTick for 1ms interrupts */

    /* Initialize UART first for debug output */
    UART_Init();

    /* Send startup messages */
    UART_SendString("\r\n==================================\r\n");
    UART_SendString("UART-based Mouse Controller Starting\r\n");
    UART_SendString("==================================\r\n");

    UART_SendString("System Clock: ");
    UART_SendNum(SystemCoreClock);
    UART_SendString(" Hz\r\n");

    /* Check if we should enter test mode */
    #ifdef TEST_MODE
    testMode = 1;
    #endif

    if (testMode) {
        UART_SendString("\r\nEntering TEST MODE\r\n");
        Run_All_Tests();

        /* After tests complete, flash LED continuously to indicate done */
        GPIO_Init();
        while (1) {
            LED_Toggle();
            Delay_ms(200);
        }
    }

    /* Normal operation mode */
    UART_SendString("\r\nSystem initialized\r\n");

    /* Initialize other peripherals */
    GPIO_Init();
    UART_SendString("\r\nGPIO initialized\r\n");

    UART_SendString("\r\nInitializing BMA400 accelerometer...\r\n");

    /* Initialize BMA400 accelerometer */
    if (BMA400_Init()) {
        currentState = STATE_CALIBRATING;
        UART_SendString("\r\nBMA400 initialized successfully, calibrating...\r\n");

        Calibrate_Accelerometer(&offsetX, &offsetY, &offsetZ);
        currentState = STATE_IDLE;

        UART_SendString("\r\nBMA400 calibrated: X=");
        UART_SendNum(offsetX);
        UART_SendString(", Y=");
        UART_SendNum(offsetY);
        UART_SendString(", Z=");
        UART_SendNum(offsetZ);
        UART_SendString("\r\n");
    } else {
        currentState = STATE_ERROR;
        UART_SendString("\r\n*** CHIP NOT DETECTED! Please connect BMA400 chip ***\r\n");
    }

    UART_SendString("\r\nEntering main loop...\r\n");

    /* Main loop */
    while (1) {
        /* State machine */
        switch (currentState) {
            case STATE_INIT:
                /* Should not reach here, already initialized */
                break;

            case STATE_IDLE:
            case STATE_MOVING:
                /* Read accelerometer if it's time */
                if (systemTime - lastSensorReadTime >= SENSOR_SAMPLE_PERIOD) {
                    lastSensorReadTime = systemTime;
                    BMA400_ReadAccel(&accelX, &accelY, &accelZ);

                    /* Compensate with calibration offsets */
                    accelX -= offsetX;
                    accelY -= offsetY;

                    /* Check if we should transmit data */
                    if (systemTime - lastTransmitTime >= UART_TRANSMIT_PERIOD) {
                        lastTransmitTime = systemTime;

                        /* Convert accelerometer data to mouse movement */
                        /* Simple conversion: divide by 16 to scale down movement */
                        int8_t moveX = (int8_t)(accelY / 16);  /* X movement (use Y-axis tilt) */
                        int8_t moveY = (int8_t)(accelX / 16);  /* Y movement (use X-axis tilt) */

                        /* Periodically log accelerometer values */
                        if (systemTime % 1000 < 20) {  /* Print every ~1 second */
                            UART_SendString("\r\nAccel: X=");
                            UART_SendNum(accelX);
                            UART_SendString(", Y=");
                            UART_SendNum(accelY);
                            UART_SendString(", Z=");
                            UART_SendNum(accelZ);
                            UART_SendString(" | Move: X=");
                            UART_SendNum(moveX);
                            UART_SendString(", Y=");
                            UART_SendNum(moveY);
                            UART_SendString("\r\n");
                        }

                        /* Only send if there's significant movement */
                        if (moveX != 0 || moveY != 0) {
                            Send_MouseMove(moveX, moveY);
                            if (currentState != STATE_MOVING) {
                                currentState = STATE_MOVING;
                                UART_SendString("State: MOVING\r\n");
                            }
                        } else if (currentState == STATE_MOVING) {
                            currentState = STATE_IDLE;
                            UART_SendString("State: IDLE\r\n");
                        }
                    }
                }

                /* Process button inputs */
                Process_Buttons(&leftBtnState, &rightBtnState,
                               &leftBtnPrev, &rightBtnPrev,
                               &leftBtnTime, &rightBtnTime);
                break;

            case STATE_CALIBRATING:
                /* Handled elsewhere */
                break;

            case STATE_ERROR:
                /* Error state - just update LED */
                /* Periodically print error message */
                if (systemTime % 2000 < 20) {  /* Print every ~2 seconds */
                    UART_SendString("\r\n*** CHIP NOT DETECTED! Please connect BMA400 chip ***\r\n");
                }
                break;
        }

        /* Update LED based on current state */
        Update_LED(currentState);
    }

    return 0;  /* Never reached */
}


/**
* @brief SysTick interrupt handler
*/
void SysTick_Handler(void) {
    systemTime++;
}

/**
* @brief Delay function using SysTick
* @param ms: Delay in milliseconds
*/
void Delay_ms(uint32_t ms) {
    uint32_t start = systemTime;
    while ((systemTime - start) < ms);
}
