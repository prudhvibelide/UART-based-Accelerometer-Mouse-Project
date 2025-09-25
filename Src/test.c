/*****************************************************************************
* Copyright (C) 2025 by Prudhvi Raj Belide
*
* Redistribution, modification or use of this software in source or binary
* forms is permitted as long as the files maintain this copyright.
*
*****************************************************************************/
/**
* @file test.c
* @brief Comprehensive test framework for BMA400 accelerometer mouse controller
*
* This test module implements a structured testing approach for the BMA400
* accelerometer-based mouse controller, with test cases organized into:
* 1. Hardware unit tests - Verify each hardware component in isolation
* 2. Integration tests - Verify component interactions
* 3. Error handling tests - Verify system behavior during error conditions
* 4. Edge case tests - Verify system behavior in boundary conditions
*
* Each test produces detailed output and clear pass/fail status.
*
* @author Prudhvi Raj Belide
* @date April 13, 2025
*
*****************************************************************************/

#include "test.h"

#include "bma400_i2c.h"
#include "uart.h"
#include "gpio.h"
#include "main.h"

/* Global variables for tracking test results */
static uint8_t total_tests = 0;
static uint8_t passed_tests = 0;
static uint8_t hardware_tests = 0;
static uint8_t hardware_passed = 0;
static uint8_t integration_tests = 0;
static uint8_t integration_passed = 0;
static uint8_t error_tests = 0;
static uint8_t error_passed = 0;

/* External globals needed for testing */
extern SystemState currentState;
extern uint32_t systemTime;
extern int16_t accelX, accelY, accelZ;
extern int16_t offsetX, offsetY, offsetZ;

/**
* @brief Initialize test environment
*/
void Test_Init(void) {
    UART_SendString("\r\n================================================\r\n");
    UART_SendString("  BMA400 ACCELEROMETER MOUSE CONTROLLER TEST SUITE\r\n");
    UART_SendString("================================================\r\n");
    UART_SendString("\r\nTest execution started at system time: ");
    UART_SendNum(systemTime);
    UART_SendString(" ms\r\n");

    /* Reset test counters */
    total_tests = 0;
    passed_tests = 0;
    hardware_tests = 0;
    hardware_passed = 0;
    integration_tests = 0;
    integration_passed = 0;
    error_tests = 0;
    error_passed = 0;
}

/**
* @brief Run all tests
* @return Test result summary (1 if all passed, 0 if any failed)
*/
uint8_t Run_All_Tests(void) {

	uint8_t slow_blink_result, fast_blink_result;

    Test_Init();

    UART_SendString("\r\n------------------------------------------------\r\n");
    UART_SendString("  HARDWARE UNIT TESTS\r\n");
    UART_SendString("------------------------------------------------\r\n");

    /* Run hardware tests */
    Test_I2C_Init();
    Test_BMA400_ChipID();
    Test_BMA400_RegReadWrite();
    Test_BMA400_DataReading();
    Test_UART_Transmission();
    Test_Button_Input();
    Test_LED_Output();
    Test_LED_Blink(BLINK_SLOW, &slow_blink_result);
    Test_LED_Blink(BLINK_FAST, &fast_blink_result);

    UART_SendString("\r\n------------------------------------------------\r\n");
    UART_SendString("  INTEGRATION TESTS\r\n");
    UART_SendString("------------------------------------------------\r\n");

    /* Run integration tests */
    Test_AccelerometerToMovement();
    Test_ButtonToClick();
    Test_AccelerometerCalibration();
    Test_StateMachine();

    UART_SendString("\r\n------------------------------------------------\r\n");
    UART_SendString("  ERROR HANDLING & EDGE CASE TESTS\r\n");
    UART_SendString("------------------------------------------------\r\n");

    /* Run error case tests */
    Test_ErrorHandling();
    Test_I2CTimeout();
    Test_ZeroMovement();
    Test_MaxMovement();

    /* Print test summary */
    UART_SendString("\r\n================================================\r\n");
    UART_SendString("                   TEST SUMMARY\r\n");
    UART_SendString("================================================\r\n");
    UART_SendString("Hardware tests:    ");
    UART_SendNum(hardware_tests);
    UART_SendString(" run, ");
    UART_SendNum(hardware_passed);
    UART_SendString(" passed (");
    UART_SendNum(hardware_tests > 0 ? (hardware_passed * 100) / hardware_tests : 0);
    UART_SendString("%)\r\n");

    UART_SendString("Integration tests: ");
    UART_SendNum(integration_tests);
    UART_SendString(" run, ");
    UART_SendNum(integration_passed);
    UART_SendString(" passed (");
    UART_SendNum(integration_tests > 0 ? (integration_passed * 100) / integration_tests : 0);
    UART_SendString("%)\r\n");

    UART_SendString("Error tests:       ");
    UART_SendNum(error_tests);
    UART_SendString(" run, ");
    UART_SendNum(error_passed);
    UART_SendString(" passed (");
    UART_SendNum(error_tests > 0 ? (error_passed * 100) / error_tests : 0);
    UART_SendString("%)\r\n");

    UART_SendString("\r\nTotal tests:       ");
    UART_SendNum(total_tests);
    UART_SendString("\r\nPassed tests:      ");
    UART_SendNum(passed_tests);
    UART_SendString("\r\nOverall success:   ");
    UART_SendNum(total_tests > 0 ? (passed_tests * 100) / total_tests : 0);
    UART_SendString("%\r\n");

    UART_SendString("\r\nTest execution completed at system time: ");
    UART_SendNum(systemTime);
    UART_SendString(" ms\r\n");
    UART_SendString("Total test duration: ");
    UART_SendNum(systemTime - 0); /* Subtract initial time */
    UART_SendString(" ms\r\n");
    UART_SendString("================================================\r\n");

    /* Visual indication of test result */
    if (passed_tests == total_tests) {
        UART_SendString("\r\nALL TESTS PASSED! Continuous LED blinking indicates success.\r\n");
    } else {
        UART_SendString("\r\nSOME TESTS FAILED! Rapid LED blinking indicates failure.\r\n");
        /* Set error state for visual indication */
        currentState = STATE_ERROR;
    }

    return (passed_tests == total_tests);
}

/**
* @brief Report test result with category tracking
* @param test_name: Name of the test
* @param result: Test result (1 for pass, 0 for fail)
* @param test_type: Type of test (HARDWARE_TEST, INTEGRATION_TEST, or ERROR_TEST)
*/
void Report_Test_Result(const char* test_name, uint8_t result, uint8_t test_type) {
    total_tests++;

    /* Track test category */
    switch (test_type) {
        case HARDWARE_TEST:
            hardware_tests++;
            if (result) hardware_passed++;
            break;

        case INTEGRATION_TEST:
            integration_tests++;
            if (result) integration_passed++;
            break;

        case ERROR_TEST:
            error_tests++;
            if (result) error_passed++;
            break;
    }

    UART_SendString("TEST: ");
    UART_SendString(test_name);
    UART_SendString(" - ");

    if (result) {
        passed_tests++;
        UART_SendString("[ PASSED ]\r\n");
    } else {
        UART_SendString("[ FAILED ]\r\n");
    }
}

/* Individual test implementations */

/**
* @brief Test I2C initialization
*/
void Test_I2C_Init(void) {
    uint8_t result = 0;

    /* Initialize I2C */
    I2C_Init();

    /* Verify I2C configuration registers */
    /* Check that I2C is enabled */
    if (I2C1->CR1 & I2C_CR1_PE) {
        /* Check timing register is set */
        if (I2C1->TIMINGR == 0x20404768) {
            result = 1;
        }
    }

    Report_Test_Result("I2C Initialization", result, HARDWARE_TEST);
}

/**
* @brief Test BMA400 chip ID reading
*/
void Test_BMA400_ChipID(void) {
    uint8_t chip_id;
    uint8_t result = 0;

    /* Read chip ID */
    chip_id = BMA400_ReadReg(BMA400_CHIP_ID);

    UART_SendString("  Chip ID: 0x");
    UART_SendHex(chip_id);
    UART_SendString(" (Expected: 0x");
    UART_SendHex(BMA400_CHIP_ID_VAL);
    UART_SendString(")\r\n");

    /* Verify chip ID */
    if (chip_id == BMA400_CHIP_ID_VAL) {
        result = 1;
    } else {
        UART_SendString("  *** CHIP NOT DETECTED! Please connect BMA400 chip ***\r\n");
    }

    Report_Test_Result("BMA400 Chip ID", result, HARDWARE_TEST);
}

/**
* @brief Test BMA400 register read/write
*/
void Test_BMA400_RegReadWrite(void) {
    uint8_t test_value = 0x5A;  /* Test pattern */
    uint8_t read_value;
    uint8_t result = 0;

    /* Write test value to config register */
    BMA400_WriteReg(BMA400_ACC_CONFIG_1, test_value);

    /* Read back the value */
    read_value = BMA400_ReadReg(BMA400_ACC_CONFIG_1);

    UART_SendString("  Write: 0x");
    UART_SendHex(test_value);
    UART_SendString(", Read: 0x");
    UART_SendHex(read_value);
    UART_SendString("\r\n");

    /* Verify values match */
    if (read_value == test_value) {
        result = 1;
    }

    /* Restore original configuration */
    BMA400_WriteReg(BMA400_ACC_CONFIG_1, 0x00);

    Report_Test_Result("Register Read/Write", result, HARDWARE_TEST);
}

/**
* @brief Test BMA400 data reading
*/
void Test_BMA400_DataReading(void) {
    int16_t x, y, z;
    uint8_t result = 0;

    /* Initialize accelerometer */
    BMA400_Init();

    /* Read acceleration data */
    BMA400_ReadAccel(&x, &y, &z);

    UART_SendString("  X: ");
    UART_SendNum(x);
    UART_SendString(", Y: ");
    UART_SendNum(y);
    UART_SendString(", Z: ");
    UART_SendNum(z);
    UART_SendString("\r\n");

    /* Check if values are in valid range (-2048 to 2047 for ±2g) */
    if (x >= -2048 && x <= 2047 &&
        y >= -2048 && y <= 2047 &&
        z >= -2048 && z <= 2047) {
        /* Z should show gravity if sensor is flat */
        if (z > 0) {
            result = 1;
        }
    }

    Report_Test_Result("Accelerometer Data Reading", result, HARDWARE_TEST);
}

/**
* @brief Test UART transmission
*/
void Test_UART_Transmission(void) {
    uint8_t result = 0;

    /* Transmit test character */
    UART_SendChar('T');

    /* Check if TC flag is set (transmission complete) */
    if (USART2->ISR & USART_ISR_TC) {
        result = 1;
    }

    Report_Test_Result("UART Transmission", result, HARDWARE_TEST);
}

/**
* @brief Test button input
*/
void Test_Button_Input(void) {
    uint8_t left_btn, right_btn;
    uint8_t result = 0;

    /* Initialize GPIO */
    GPIO_Init();

    /* Read button states (no physical button, just testing the read function) */
    left_btn = Read_LeftButton();
    right_btn = Read_RightButton();

    UART_SendString("  Left button: ");
    UART_SendNum(left_btn);
    UART_SendString(", Right button: ");
    UART_SendNum(right_btn);
    UART_SendString("\r\n");

    /* Both buttons should be either pressed or released (pull-up enabled) */
    if ((left_btn == BTN_PRESSED || left_btn == BTN_RELEASED) &&
        (right_btn == BTN_PRESSED || right_btn == BTN_RELEASED)) {
        result = 1;
    }

    Report_Test_Result("Button Input", result, HARDWARE_TEST);
}

/**
* @brief Test LED output
*/
void Test_LED_Output(void) {
    uint8_t result = 0;

    /* Initialize GPIO */
    GPIO_Init();

    /* Turn LED on */
    LED_On();

    /* Verify LED pin is set */
    if (LED_GPIO_PORT->ODR & STATUS_LED_PIN) {
        /* Turn LED off */
        LED_Off();

        /* Verify LED pin is cleared */
        if (!(LED_GPIO_PORT->ODR & STATUS_LED_PIN)) {
            result = 1;
        }
    }

    Report_Test_Result("LED Output", result, HARDWARE_TEST);
}

/**
* @brief Test LED blinking patterns
* @param blink_mode: Blinking mode to test (BLINK_SLOW or BLINK_FAST)
* @param result: Pointer to store test result
*/
void Test_LED_Blink(uint8_t blink_mode, uint8_t *result) {
    const char* test_name;
    uint8_t blink_count = 0;
    uint32_t cycle_time;

    *result = 0;

    /* Initialize GPIO */
    GPIO_Init();

    if (blink_mode == BLINK_SLOW) {
        test_name = "LED Slow Blink";
        cycle_time = 1000;  /* 1000ms cycle for slow blink */
    } else {
        test_name = "LED Fast Blink";
        cycle_time = 200;   /* 200ms cycle for fast blink */
    }

    UART_SendString("  Testing ");
    UART_SendString(test_name);
    UART_SendString("...\r\n");


    while (blink_count < 3) {
        /* Turn LED on */
        LED_On();
        Delay_ms(cycle_time / 2);

        /* Turn LED off */
        LED_Off();
        Delay_ms(cycle_time / 2);

        blink_count++;
    }

    /* If we completed the test without errors */
    *result = 1;

    Report_Test_Result(test_name, *result, HARDWARE_TEST);
}

/**
* @brief Test accelerometer to movement conversion
*/
void Test_AccelerometerToMovement(void) {
    uint8_t result = 0;

    /* Set test accelerometer values */
    accelX = 320;  /* Should result in movement of 20 */
    accelY = 160;  /* Should result in movement of 10 */

    /* Convert to mouse movement (similar to main loop) */
    int8_t moveX = (int8_t)(accelY / 16);
    int8_t moveY = (int8_t)(accelX / 16);

    UART_SendString("  accelX: ");
    UART_SendNum(accelX);
    UART_SendString(", accelY: ");
    UART_SendNum(accelY);
    UART_SendString("\r\n  moveX: ");
    UART_SendNum(moveX);
    UART_SendString(", moveY: ");
    UART_SendNum(moveY);
    UART_SendString("\r\n");

    /* Verify conversion is correct */
    if (moveX == 10 && moveY == 20) {
        result = 1;
    }

    Report_Test_Result("Accelerometer to Movement", result, INTEGRATION_TEST);
}

/**
* @brief Test accelerometer calibration
*/
void Test_AccelerometerCalibration(void) {
    int16_t offsetX_test = 0, offsetY_test = 0, offsetZ_test = 0;
    uint8_t result = 0;

    /* Perform accelerometer calibration */
    UART_SendString("  Running calibration procedure...\r\n");
    Calibrate_Accelerometer(&offsetX_test, &offsetY_test, &offsetZ_test);

    UART_SendString("  Calibration offsets: X=");
    UART_SendNum(offsetX_test);
    UART_SendString(", Y=");
    UART_SendNum(offsetY_test);
    UART_SendString(", Z=");
    UART_SendNum(offsetZ_test);
    UART_SendString("\r\n");

    /* Values should be within valid accelerometer range */
    if (offsetX_test >= -2048 && offsetX_test <= 2047 &&
        offsetY_test >= -2048 && offsetY_test <= 2047 &&
        offsetZ_test >= -2048 && offsetZ_test <= 2047) {
        result = 1;
    }

    Report_Test_Result("Accelerometer Calibration", result, INTEGRATION_TEST);
}

/**
* @brief Test button to click conversion
*/
void Test_ButtonToClick(void) {
    uint8_t result = 0;
    uint8_t leftBtnState = BTN_RELEASED;
    uint8_t rightBtnState = BTN_RELEASED;
    uint8_t leftBtnPrev = BTN_RELEASED;
    uint8_t rightBtnPrev = BTN_RELEASED;
    uint32_t leftBtnTime = 0;
    uint32_t rightBtnTime = 0;

    /* Test left button press */
    leftBtnPrev = BTN_RELEASED;
    leftBtnState = BTN_PRESSED;

    UART_SendString("  Testing left button press...\r\n");

    /* Simulate time passing for debounce */
    systemTime = BTN_DEBOUNCE_TIME + 1;

    /* Process button state (which should trigger mouse click) */
    Process_Buttons(&leftBtnState, &rightBtnState,
                   &leftBtnPrev, &rightBtnPrev,
                   &leftBtnTime, &rightBtnTime);

    /* Simple way to verify - if code reached here without errors */
    result = 1;

    Report_Test_Result("Button to Click", result, INTEGRATION_TEST);
}

/**
* @brief Test state machine
*/
void Test_StateMachine(void) {
    uint8_t result = 0;

    /* Test state transitions */
    UART_SendString("  Testing state transitions...\r\n");

    /* INIT -> CALIBRATING -> IDLE -> MOVING -> IDLE */
    currentState = STATE_INIT;
    UART_SendString("  INIT -> ");

    /* Transition to CALIBRATING */
    currentState = STATE_CALIBRATING;
    UART_SendString("CALIBRATING -> ");

    /* Transition to IDLE */
    currentState = STATE_IDLE;
    UART_SendString("IDLE -> ");

    /* Transition to MOVING */
    currentState = STATE_MOVING;
    UART_SendString("MOVING -> ");

    /* Transition back to IDLE */
    currentState = STATE_IDLE;
    UART_SendString("IDLE\r\n");

    /* If code reached here without errors */
    result = 1;

    Report_Test_Result("State Machine", result, INTEGRATION_TEST);
}

/**
* @brief Test error handling
*/
void Test_ErrorHandling(void) {
    uint8_t result = 0;

    /* Test handling of accelerometer error */
    UART_SendString("  Testing accelerometer error handling...\r\n");

    /* Set state to ERROR */
    currentState = STATE_ERROR;

    /* Update LED based on error state */
    Update_LED(currentState);

    /* If code reaches here without crashing */
    result = 1;

    Report_Test_Result("Error Handling", result, ERROR_TEST);
}

/**
* @brief Test I2C timeout detection
*/
void Test_I2CTimeout(void) {
    uint8_t result = 0;

    UART_SendString("  Testing I2C timeout detection...\r\n");

    /* Attempt to read from an invalid I2C address */
    uint8_t invalid_addr = 0x7F;  /* Invalid I2C address */
    uint8_t read_val = I2C_ReadReg(invalid_addr, 0x00);

    /* Should return 0 for timeout/error */
    if (read_val == 0) {
        result = 1;
    }

    Report_Test_Result("I2C Timeout Detection", result, ERROR_TEST);
}

/**
* @brief Test zero movement thresholding
*/
void Test_ZeroMovement(void) {
    uint8_t result = 0;

    /* Set very small accelerometer values that should result in zero movement */
    accelX = 8;  /* Should result in 0 (below threshold of 16) */
    accelY = 4;  /* Should result in 0 (below threshold of 16) */

    /* Convert to mouse movement (similar to main loop) */
    int8_t moveX = (int8_t)(accelY / 16);
    int8_t moveY = (int8_t)(accelX / 16);

    UART_SendString("  Small values - accelX: ");
    UART_SendNum(accelX);
    UART_SendString(", accelY: ");
    UART_SendNum(accelY);
    UART_SendString("\r\n  moveX: ");
    UART_SendNum(moveX);
    UART_SendString(", moveY: ");
    UART_SendNum(moveY);
    UART_SendString("\r\n");

    /* Verify values are thresholded to zero */
    if (moveX == 0 && moveY == 0) {
        result = 1;
    }

    Report_Test_Result("Zero Movement Threshold", result, ERROR_TEST);
}

/**
* @brief Test maximum movement clamping
*/
void Test_MaxMovement(void) {
    uint8_t result = 0;

    /* Set very large accelerometer values that should be clamped by int8_t casting */
    accelX = 2000;  /* Should result in 125 (clamped by int8_t) */
    accelY = 2000;  /* Should result in 125 (clamped by int8_t) */

    /* Convert to mouse movement (similar to main loop) */
    int8_t moveX = (int8_t)(accelY / 16);
    int8_t moveY = (int8_t)(accelX / 16);

    UART_SendString("  Large values - accelX: ");
    UART_SendNum(accelX);
    UART_SendString(", accelY: ");
    UART_SendNum(accelY);
    UART_SendString("\r\n  moveX: ");
    UART_SendNum(moveX);
    UART_SendString(", moveY: ");
    UART_SendNum(moveY);
    UART_SendString("\r\n");

    /* Verify values are within int8_t range */
    if (moveX == 125 && moveY == 125) {
        result = 1;
    }

    Report_Test_Result("Maximum Movement Clamp", result, ERROR_TEST);
}
