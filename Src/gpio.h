/*****************************************************************************
* Copyright (C) 2025 by Prudhvi Raj Belide
*
* Redistribution, modification or use of this software in source or binary
* forms is permitted as long as the files maintain this copyright.
*
*****************************************************************************/
/**
* @file gpio.h
* @brief GPIO functions for buttons and LEDs
*
* @author Prudhvi Raj Belide
* @date April 13, 2025
*
*****************************************************************************/

#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>
#include "stm32f0xx.h"
#include "main.h"

/* Button pin definitions */
#define LEFT_BTN_PIN               (1U << 13)  // Left button on PC13
#define BTN_GPIO_PORT              GPIOC      // Change port to GPIOC
#define BTN_GPIO_CLK_ENABLE()      (RCC->AHBENR |= RCC_AHBENR_GPIOCEN) // Enable GPIOC clock


#define RIGHT_BTN_PIN              (1U << 1)  // Right button on PA1

/* LED pin definitions */
#define STATUS_LED_PIN             (1U << 5)  // LED on PA5 (Nucleo's built-in LED)
#define LED_GPIO_PORT              GPIOA
#define LED_GPIO_CLK_ENABLE()      (RCC->AHBENR |= RCC_AHBENR_GPIOAEN)

/* Button state constants */
#define BTN_RELEASED               0
#define BTN_PRESSED                1

/* Button timing constants */
#define BTN_DEBOUNCE_TIME          20      // 20ms debounce time for buttons

/* Function declarations */
void GPIO_Init(void);
uint8_t Read_LeftButton(void);
uint8_t Read_RightButton(void);
void LED_On(void);
void LED_Off(void);
void LED_Toggle(void);
void Process_Buttons(uint8_t *leftBtnState, uint8_t *rightBtnState,
                     uint8_t *leftBtnPrev, uint8_t *rightBtnPrev,
                     uint32_t *leftBtnTime, uint32_t *rightBtnTime);
void Update_LED(SystemState state);

#endif /* GPIO_H */
