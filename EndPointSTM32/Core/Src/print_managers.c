/*
 * print_managers.c
 *
 *  Created on: May 20, 2025
 *      Author: Alan
 */
#include "mutex_manager.h"
#include <stdio.h>
#include <stdarg.h>
#include "stm32g0xx_hal.h"
#include "stm32g0xx_hal_uart.h"
#include "stm32g0xx_hal_def.h"
#include <string.h>
#include "print_filtered_message.h"
#include "global.h"
#include "e220.h"

// Declarados como externos
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern struct LoRa_Handler LoraTX;
extern osMessageQueueId_t message_buffer_queue;

void safe_printf_uart(UART_HandleTypeDef *huart, const char *format, ...) {
    // Validação completa da UART
    if (!huart || !huart->Instance || huart->gState != HAL_UART_STATE_READY) {
        extern UART_HandleTypeDef huart2;

        // Fallback para huart2
        if (huart2.Instance && huart2.gState == HAL_UART_STATE_READY) {
            static char fallback_buffer[128];
            va_list args;
            va_start(args, format);
            vsnprintf(fallback_buffer, sizeof(fallback_buffer), format, args);
            va_end(args);

            HAL_UART_Transmit(&huart2, (uint8_t*)fallback_buffer, strlen(fallback_buffer), HAL_MAX_DELAY);
        }

        return;
    }

    // Validação do mutex
    if (print_mutex == NULL || osMutexAcquire(print_mutex, pdMS_TO_TICKS(10)) != osOK) {
        // Sem mutex, imprime sem proteção
        char buffer[128];
        va_list args;
        va_start(args, format);
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);

        buffer[sizeof(buffer) - 1] = '\0';
        HAL_UART_Transmit(huart, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
        return;
    }

    // Com mutex adquirido, formate e envie
    static char buffer[256]; // Usa memória estática para evitar stack overflow
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    buffer[sizeof(buffer) - 1] = '\0'; // Garante finalização
    size_t len = strlen(buffer);

    if (len > 0) {
        HAL_UART_Transmit(huart, (uint8_t*)buffer, len, HAL_MAX_DELAY);
    }

    osMutexRelease(print_mutex);
}

void format_message_as_json(J1939_Message *msg, char *buffer) {
    int len = snprintf(buffer, 128, "{\"id\": \"0x%08lX\", \"dlc\": %d, \"data\": [",
                       msg->id, msg->dlc);

    for (int i = 0; i < msg->dlc; i++) {
        len += snprintf(buffer + len, 128 - len, "0x%02X%s",
                        msg->data[i], (i < msg->dlc - 1) ? ", " : "");
    }

    snprintf(buffer + len, 128 - len, "]}");
}
//mensagem  novo teste

/*void format_message_as_json(J1939_Message *msg, char *buffer) {
    snprintf(buffer, 256,
             "{\"id\": \"0x%08lX\", \"dlc\": %d, \"data\": [",
             msg->id, msg->dlc);

    for (int i = 0; i < msg->dlc; i++) {
        snprintf(buffer + strlen(buffer), 256 - strlen(buffer),
                 "0x%02X%s", msg->data[i], (i < msg->dlc - 1) ? ", " : "");
    }

    strcat(buffer, "]}");
}
*/


void log_payload_debug(uint8_t *buffer, size_t len) {
    char debug_buf[64];
    snprintf(debug_buf, sizeof(debug_buf), "[DEBUG] TX len: %u | Head: \"%.40s\"\r\n", (unsigned)len, buffer);
    safe_printf_uart(&huart2, debug_buf);
}
