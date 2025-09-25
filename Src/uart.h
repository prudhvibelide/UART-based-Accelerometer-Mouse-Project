/*****************************************************************************
* Copyright (C) 2025 by Prudhvi Raj Belide
*
* Redistribution, modification or use of this software in source or binary
* forms is permitted as long as the files maintain this copyright.
*
*****************************************************************************/
/**
* @file uart.h
* @brief UART communication functions for mouse control
*
* @author Prudhvi Raj Belide
* @date April 13, 2025
*
*****************************************************************************/

#ifndef UART_H
#define UART_H

#include <stdint.h>
#include "stm32f0xx.h"

/* UART protocol constants */
#define UART_START_BYTE            0xAA    // Start byte for mouse packet
#define UART_END_BYTE              0xFF    // End byte for mouse packet
#define UART_CMD_MOVE              0x01    // Command for cursor movement
#define UART_CMD_LEFT_CLICK        0x02    // Command for left click
#define UART_CMD_RIGHT_CLICK       0x03    // Command for right click

/* Function declarations */
void UART_Init(void);
uint8_t UART_SendChar(uint8_t c);
uint8_t UART_SendString(const char *str);
uint8_t UART_CheckErrors(void);
void UART_SendNum(int16_t num);
void UART_SendHex(uint8_t num);
void Send_MouseMove(int8_t x, int8_t y);
void Send_MouseClick(uint8_t isLeft);
void Send_UART_Packet(uint8_t cmd, uint8_t data1, uint8_t data2);
void uart_send_data(char);
char uart_receive_data(void);

#endif /* UART_H */
