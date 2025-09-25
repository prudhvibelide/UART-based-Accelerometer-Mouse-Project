/*****************************************************************************
* Copyright (C) 2025 by Prudhvi Raj Belide
*
* Redistribution, modification or use of this software in source or binary
* forms is permitted as long as the files maintain this copyright.
*
*****************************************************************************/
/**
* @file gpio.c
* @brief GPIO functions implementation for buttons and LEDs
*
* @author Prudhvi Raj Belide
* @date April 13, 2025
*
*****************************************************************************/

#include "gpio.h"
#include "uart.h"

/**
* @brief Initialize GPIO pins for buttons and LEDs
*/
void GPIO_Init(void) {
    /* Enable GPIO clocks */
    BTN_GPIO_CLK_ENABLE();
    LED_GPIO_CLK_ENABLE();

    /* Configure button pins as input with pull-up */
    /* Reset mode bits */
    BTN_GPIO_PORT->MODER &= ~(GPIO_MODER_MODER0_Msk | GPIO_MODER_MODER1_Msk);
    /* Set to input mode (00) - already 0 after reset */

    /* Enable pull-up resistors */
    BTN_GPIO_PORT->PUPDR &= ~(GPIO_PUPDR_PUPDR0_Msk | GPIO_PUPDR_PUPDR1_Msk);
    BTN_GPIO_PORT->PUPDR |= (GPIO_PUPDR_PUPDR0_0 | GPIO_PUPDR_PUPDR1_0); /* 01 = Pull-up */

    /* Configure LED pin as output */
    /* Reset mode bits */
    LED_GPIO_PORT->MODER &= ~GPIO_MODER_MODER5_Msk;
    /* Set to output mode (01) */
    LED_GPIO_PORT->MODER |= GPIO_MODER_MODER5_0;

    /* Set to push-pull mode (reset state) */
    LED_GPIO_PORT->OTYPER &= ~GPIO_OTYPER_OT_5;

    /* Configure medium speed */
    LED_GPIO_PORT->OSPEEDR &= ~GPIO_OSPEEDR_OSPEEDR5_Msk;
    LED_GPIO_PORT->OSPEEDR |= GPIO_OSPEEDR_OSPEEDR5_0;

    /* No pull-up, pull-down */
    LED_GPIO_PORT->PUPDR &= ~GPIO_PUPDR_PUPDR5_Msk;

    UART_SendString("\r\nGPIO Initialized\r\n");
}

/**
* @brief Read left button state
* @return 1 if pressed, 0 if released
*/
uint8_t Read_LeftButton(void) {
    /* Button is connected to pull-up, so it's active low */
    if(BTN_GPIO_PORT->IDR & LEFT_BTN_PIN) {
        return BTN_RELEASED;
    } else {
        return BTN_PRESSED;
    }
}

/**
* @brief Read right button state
* @return 1 if pressed, 0 if released
*/
uint8_t Read_RightButton(void) {
    /* Button is connected to pull-up, so it's active low */
    if(BTN_GPIO_PORT->IDR & RIGHT_BTN_PIN) {
        return BTN_RELEASED;
    } else {
        return BTN_PRESSED;
    }
}

/**
* @brief Turn on the status LED
*/
void LED_On(void) {
    LED_GPIO_PORT->BSRR = STATUS_LED_PIN;
}

/**
* @brief Turn off the status LED
*/
void LED_Off(void) {
    LED_GPIO_PORT->BRR = STATUS_LED_PIN;
}

/**
* @brief Toggle the status LED
*/
void LED_Toggle(void) {
    LED_GPIO_PORT->ODR ^= STATUS_LED_PIN;
}


/**
* @brief Process button inputs with debouncing and visual feedback
* @param leftBtnState: Pointer to current left button state
* @param rightBtnState: Pointer to current right button state
* @param leftBtnPrev: Pointer to previous left button state
* @param rightBtnPrev: Pointer to previous right button state
* @param leftBtnTime: Pointer to left button timestamp
* @param rightBtnTime: Pointer to right button timestamp
*/
void Process_Buttons(uint8_t *leftBtnState, uint8_t *rightBtnState,
                     uint8_t *leftBtnPrev, uint8_t *rightBtnPrev,
                     uint32_t *leftBtnTime, uint32_t *rightBtnTime) {
    /* Read current button states */
    uint8_t leftCurrent = Read_LeftButton();
    uint8_t rightCurrent = Read_RightButton();

    /* Debug output every second */
    static uint32_t lastDebugTime = 0;
    if (systemTime - lastDebugTime >= 1000) {
        lastDebugTime = systemTime;
        UART_SendString("\r\nDEBUG: Button states - Left: ");
        UART_SendNum(leftCurrent);
        UART_SendString(", Right: ");
        UART_SendNum(rightCurrent);
        UART_SendString("\r\n");
    }

    /* Left button debouncing */
    if (leftCurrent != *leftBtnPrev) {
        /* Button state changed, start debounce timer */
        *leftBtnTime = systemTime;
        UART_SendString("\r\nDEBUG: Left button state changed\r\n");
    }

    /* Check if debounce time has passed */
    if (systemTime - *leftBtnTime > BTN_DEBOUNCE_TIME) {
        /* If current state is different from stored state */
        if (leftCurrent != *leftBtnState) {
            *leftBtnState = leftCurrent;

            if (*leftBtnState == BTN_PRESSED) {
                /* Button press detected */
                UART_SendString("\r\n=== LEFT BUTTON CLICK ===\r\n");

                /* Visual feedback */
                LED_On();
                Delay_ms(50);
                LED_Off();

                /* Send click command */
                Send_MouseClick(1);  /* Left click */
            }
        }
    }

    /* Right button debouncing */
    if (rightCurrent != *rightBtnPrev) {
        /* Button state changed, start debounce timer */
        *rightBtnTime = systemTime;
        UART_SendString("\r\nDEBUG: Right button state changed\r\n");
    }

    /* Check if debounce time has passed */
    if (systemTime - *rightBtnTime > BTN_DEBOUNCE_TIME) {
        /* If current state is different from stored state */
        if (rightCurrent != *rightBtnState) {
            *rightBtnState = rightCurrent;

            if (*rightBtnState == BTN_PRESSED) {
                /* Button press detected */
                UART_SendString("\r\n=== RIGHT BUTTON CLICK ===\r\n");

                /* Visual feedback */
                LED_On();
                Delay_ms(50);
                LED_Off();

                /* Send click command */
                Send_MouseClick(0);  /* Right click */
            }
        }
    }

    /* Update previous states */
    *leftBtnPrev = leftCurrent;
    *rightBtnPrev = rightCurrent;
}

/**
* @brief Update LED based on current system state
* @param state: Current system state
*/
void Update_LED(SystemState state) {
    switch (state) {
        case STATE_IDLE:
            /* Slow blink in idle state (100ms on every 1s) */
            if ((systemTime % 1000) < 100) {
                LED_On();
            } else {
                LED_Off();
            }
            break;

        case STATE_MOVING:
            /* Solid on when moving */
            LED_On();
            break;

        case STATE_CALIBRATING:
            /* Fast blink during calibration (100ms on/off) */
            if ((systemTime % 200) < 100) {
                LED_On();
            } else {
                LED_Off();
            }
            break;

        case STATE_ERROR:
            /* Rapid blink to indicate error (50ms on/off) */
            if ((systemTime % 100) < 50) {
                LED_On();
            } else {
                LED_Off();
            }
            break;

        default:
            LED_Off();
            break;
    }
}
