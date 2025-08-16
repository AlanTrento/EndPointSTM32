/*
 * mutex_manager.c
 *
 *  Created on: Mar 31, 2025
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
#include "print_managers.h"
#include "global.h"
// Definição dos mutexes globais
extern osMutexId_t print_mutex;
extern osMutexId_t tx_mutex;
extern struct LoRa_Handler LoraTX;
extern osMessageQueueId_t message_buffer_queue;

void initialize_mutexes(void) {
    osMutexAttr_t mutex_attr = {
        .name = "PrintMutex",
        .attr_bits = osMutexPrioInherit,
        .cb_mem = NULL,
        .cb_size = 0
    };

    if (print_mutex == NULL) {
        print_mutex = osMutexNew(&mutex_attr);
        if (print_mutex == NULL) {
        	 safe_printf( "ERRO: Falha ao criar print_mutex.\r\n");
        }
    }
    // Atributos para tx_mutex
        osMutexAttr_t tx_mutex_attr = {
            .name = "TxMutex",
            .attr_bits = osMutexPrioInherit,
            .cb_mem = NULL,
            .cb_size = 0
        };

        if (tx_mutex == NULL) {
            tx_mutex = osMutexNew(&tx_mutex_attr);
            if (tx_mutex == NULL) {
                safe_printf("ERRO: Falha ao criar tx_mutex.\r\n");
            }
        }

}
void safe_printf(const char* format, ...) {
    if (print_mutex != NULL) {
        osMutexAcquire(print_mutex, pdMS_TO_TICKS(10));
    }

    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);

    if (print_mutex != NULL) {
        osMutexRelease(print_mutex);
    }
}
