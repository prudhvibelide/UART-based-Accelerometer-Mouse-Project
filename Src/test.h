/*****************************************************************************
* Copyright (C) 2025 by Prudhvi Raj Belide
*
* Redistribution, modification or use of this software in source or binary
* forms is permitted as long as the files maintain this copyright.
*
*****************************************************************************/
/**
* @file test.h
* @brief Comprehensive test framework for BMA400 accelerometer mouse controller
*
* This file contains declarations for a structured testing approach:
* 1. Hardware unit tests - Verify each hardware component in isolation
* 2. Integration tests - Verify component interactions
* 3. Error handling tests - Verify system behavior during error conditions
* 4. Edge case tests - Verify system behavior in boundary conditions
*
* @author Prudhvi Raj Belide
* @date April 13, 2025
*
*****************************************************************************/

#ifndef TEST_H
#define TEST_H

#include <stdint.h>
#include "stm32f0xx.h"

/* Test type definitions */
#define HARDWARE_TEST      0
#define INTEGRATION_TEST   1
#define ERROR_TEST         2

/* LED blink test modes */
#define BLINK_SLOW         0
#define BLINK_FAST         1

/* Function declarations */
void Test_Init(void);
uint8_t Run_All_Tests(void);
void Report_Test_Result(const char* test_name, uint8_t result, uint8_t test_type);

/* Hardware unit tests */
void Test_I2C_Init(void);
void Test_BMA400_ChipID(void);
void Test_BMA400_RegReadWrite(void);
void Test_BMA400_DataReading(void);
void Test_UART_Transmission(void);
void Test_Button_Input(void);
void Test_LED_Output(void);
void Test_LED_Blink(uint8_t blink_mode, uint8_t *result);

/* Integration tests */
void Test_AccelerometerToMovement(void);
void Test_ButtonToClick(void);
void Test_AccelerometerCalibration(void);
void Test_StateMachine(void);

/* Error and edge case tests */
void Test_ErrorHandling(void);
void Test_I2CTimeout(void);
void Test_ZeroMovement(void);
void Test_MaxMovement(void);

#endif /* TEST_H */
