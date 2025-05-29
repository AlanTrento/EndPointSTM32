/*
 * global.h
 *
 *  Created on: May 25, 2025
 *      Author: Alan
 */
#ifndef GLOBAL_H
#define GLOBAL_H

#include "stm32g0xx_hal.h"
#include "print_filtered_message.h"

// Declaração externa das UARTs
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern struct LoRa_Handler LoraTX;

// Outras variáveis globais, se necessário
extern osMutexId_t print_mutex;

extern osMessageQueueId_t message_buffer_queue;
#endif /* GLOBAL_H */
