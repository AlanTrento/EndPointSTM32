/*
 * print_managers.h
 *
 *  Created on: May 20, 2025
 *      Author: Alan
 */

#ifndef INC_PRINT_MANAGERS_H_
#define INC_PRINT_MANAGERS_H_

#include "cmsis_os.h"
#include "stm32g0xx_hal.h"
#include "stm32g0xx_hal_uart.h"
#include "stm32g0xx_hal_def.h"
#include "print_filtered_message.h"

void safe_printf_uart(UART_HandleTypeDef *huart, const char *format, ...);
void format_message_as_json(J1939_Message *msg, char *buffer);
void log_payload_debug(uint8_t *buffer, size_t len);

#endif /* INC_PRINT_MANAGERS_H_ */
