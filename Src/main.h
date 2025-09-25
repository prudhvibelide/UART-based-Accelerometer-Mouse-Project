/*****************************************************************************
* Copyright (C) 2025 by Prudhvi Raj Belide
*
* Redistribution, modification or use of this software in source or binary
* forms is permitted as long as the files maintain this copyright.
*
*****************************************************************************/
/**
* @file main.h
* @brief Main header file for UART based Mouse program
*
* @author Prudhvi Raj Belide
* @date April 13, 2025
*
*****************************************************************************/

#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>  /* For NULL */
#include "stm32f0xx.h"

/* State machine states */
typedef enum {
    STATE_INIT,
    STATE_CALIBRATING,
    STATE_IDLE,
    STATE_MOVING,
    STATE_ERROR
} SystemState;

/* Function declarations */
void SystemClock_Config(void);
void Delay_ms(uint32_t ms);

/* Global variables - extern declaration */
extern SystemState currentState;
extern uint32_t systemTime;

#endif /* MAIN_H */
