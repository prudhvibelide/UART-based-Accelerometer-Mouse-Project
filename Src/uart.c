/*
 * Copyright (C) 2025 by Prudhvi Raj Belide
 *
 * Redistribution, modification or use of this software in source or binary
 * forms is permitted as long as the files maintain this copyright.
 *
 */
/**
 * @file uart.c
 * @brief UART communication functions for mouse control
 *
 * @author Prudhvi Raj Belide
 * @date April 13, 2025
 */

#include "uart.h"
#include "main.h"

/* UART protocol constants */
#define UART_START_BYTE            0xAA    // Start byte for mouse packet
#define UART_END_BYTE              0xFF    // End byte for mouse packet
#define UART_CMD_MOVE              0x01    // Command for cursor movement
#define UART_CMD_LEFT_CLICK        0x02    // Command for left click
#define UART_CMD_RIGHT_CLICK       0x03    // Command for right click

/**
 * @brief UART configuration macros
 */
#define BAUDRATE    9600  /**< Baud rate in bits per second */
#define DATA        1     /**< Data bits (8 or 9) */
#define STOP_BITS   1     /**< Number of stop bits */

#define SYSTEM_CLK_FREQ 24000000

/**
 * @brief Initializes the USART2 peripheral
 *
 * Configures USART2 for communication with the specified parameters:
 * - 9600 baud
 * - No parity
 * - 8 data bits
 * - 1 stop bit
 * Also initializes the LED pin.
 */
void UART_Init(void)
{
    /* Enable peripheral clocks */
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN;         /* Enable GPIOA clock */
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;      /* Enable USART2 clock */

    /* Configure PA2 and PA3 as USART pins */
    GPIOA->MODER |= (1 << 5) | (1 << 7);       /* Set PA2, PA3 to AF mode */
    GPIOA->AFR[0] |= (1 << 8) | (1 << 12);     /* Set AF7 for USART2 */

    /* Set the baud rate */
    USART2->BRR = (SYSTEM_CLK_FREQ / BAUDRATE);

    /* Enable TX, RX, and RX interrupt */
    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;

    /* Configure data bits */
    if (DATA)
    {
        USART2->CR1 |= USART_CR1_M0;           /* 9 data bits */
    } else
    {
        USART2->CR1 &= ~USART_CR1_M0;          /* 8 data bits */
    }
    USART2->CR1 &= ~USART_CR1_M1;

    /* No parity */
    USART2->CR1 &= ~USART_CR1_PCE;             /* Disable parity checking completely */

    /* Configure stop bits */
    if (STOP_BITS == 2)
    {
        USART2->CR2 |= USART_CR2_STOP_1;       /* Set 2 stop bits */
    } else
    {
        USART2->CR2 &= ~USART_CR2_STOP;        /* Set 1 stop bit */
    }

    /* Enable UART in NVIC and enable USART2 */
    NVIC_EnableIRQ(USART2_IRQn);
    USART2->CR1 |= USART_CR1_UE;
}


/**
 * @brief Sends a single byte via UART
 *
 * @param data The byte to send
 */
void uart_send_data(char data) {
    while (!(USART2->ISR & USART_ISR_TXE));  /* Wait until transmit register is empty */
    USART2->TDR = data;                      /* Send data */
}

/**
 * @brief Receives a single byte via UART (blocking)
 *
 * @return The received byte
 */
char uart_receive_data(void) {
    while (!(USART2->ISR & USART_ISR_RXNE));  /* Wait until data is available */
    return (char)USART2->RDR;                 /* Read and return received data */
}

/**
 * @brief Send a single character via UART
 * @param c: Character to send
 * @return 1 if successful, 0 if there was an error
 */
uint8_t UART_SendChar(uint8_t c) {
    /* Wait until transmit data register is empty */
    uint32_t timeout = 0x10000;
    while (!(USART2->ISR & USART_ISR_TXE)) {
        if (--timeout == 0) {
            return 0; // Timeout, error
        }
    }

    /* Write the character to the data register */
    USART2->TDR = c;

    /* Reset timeout for TC wait */
    timeout = 0x10000;

    /* Wait until transmission is complete */
    while (!(USART2->ISR & USART_ISR_TC)) {
        if (--timeout == 0) {
            return 0; // Timeout, error
        }
    }

    return 1; // Success
}

/**
 * @brief Send a string via UART
 * @param str: Null-terminated string to send
 * @return Number of characters successfully sent
 */
uint8_t UART_SendString(const char *str) {
    uint8_t count = 0;

    if (!str) return 0; // Safety check

    while (*str) {
        if (UART_SendChar(*str++)) {
            count++;
        } else {
            break;  // Exit loop on failure
        }
    }

    return count;
}

/**
 * @brief Send a numeric value as a string
 * @param num: Number to send
 */
void UART_SendNum(int16_t num) {
    char buffer[8];
    int i = 0;
    int neg = 0;

    /* Handle negative numbers */
    if (num < 0) {
        neg = 1;
        num = -num;
    }

    /* Handle zero case */
    if (num == 0) {
        buffer[i++] = '0';
    }

    /* Convert to string (backwards) */
    while (num > 0) {
        buffer[i++] = '0' + (num % 10);
        num /= 10;
    }

    /* Add negative sign if needed */
    if (neg) {
        buffer[i++] = '-';
    }

    /* Send characters in reverse order */
    while (i > 0) {
        UART_SendChar(buffer[--i]);
    }
}

/**
 * @brief Send a numeric value as a hexadecimal string
 * @param num: Number to send in hex format
 */
void UART_SendHex(uint8_t num) {
    const char hexChars[] = "0123456789ABCDEF";

    /* Send high nibble */
    UART_SendChar(hexChars[(num >> 4) & 0x0F]);

    /* Send low nibble */
    UART_SendChar(hexChars[num & 0x0F]);
}

/**
 * @brief Send mouse movement command over UART
 * @param x: X-axis movement (-128 to 127)
 * @param y: Y-axis movement (-128 to 127)
 */
void Send_MouseMove(int8_t x, int8_t y) {
    Send_UART_Packet(UART_CMD_MOVE, (uint8_t)x, (uint8_t)y);
}

/**
 * @brief Send mouse click command over UART
 * @param isLeft: 1 for left click, 0 for right click
 */
void Send_MouseClick(uint8_t isLeft) {
    uint8_t cmd = isLeft ? UART_CMD_LEFT_CLICK : UART_CMD_RIGHT_CLICK;
    Send_UART_Packet(cmd, 0, 0);
}


/**
 * @brief Send a packet over UART using the defined protocol
 * @param cmd: Command byte
 * @param data1: First data byte
 * @param data2: Second data byte
 */
void Send_UART_Packet(uint8_t cmd, uint8_t data1, uint8_t data2) {
    uint8_t checksum = cmd ^ data1 ^ data2;  /* Simple XOR checksum */

    /* Send the packet */
    UART_SendChar(UART_START_BYTE);
    UART_SendChar(cmd);
    UART_SendChar(data1);
    UART_SendChar(data2);
    UART_SendChar(checksum);
    UART_SendChar(UART_END_BYTE);
}
