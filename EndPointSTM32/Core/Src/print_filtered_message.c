/*
 * print_filtered_message.c
 *
 *  Created on: Mar 21, 2025
 *      Author: Alan
 */



/*
// Função para imprimir mensagens filtradas para debug
void print_filtered_message(J1939_Message msg) {
	safe_printf("Mensagem Filtrada - ID: 0x%08lX | DLC: %d | Dados: [", msg.id, msg.dlc);
    for (int i = 0; i < msg.dlc; i++) {
        safe_printf("0x%02X", msg.data[i]);
        if (i < msg.dlc - 1) safe_printf(", ");
    }
    safe_printf("]\n");
}

// Função para imprimir mensagens filtradas para debug
void print_nofiltered_message(J1939_Message msg) {
	safe_printf("Mensagem - ID: 0x%08lX | DLC: %d | Dados: [", msg.id, msg.dlc);
    for (int i = 0; i < msg.dlc; i++) {
        safe_printf("0x%02X", msg.data[i]);
        if (i < msg.dlc - 1) safe_printf(", ");
    }
    safe_printf("]\n");
}
*/

#include "print_filtered_message.h"
#include <stdio.h> // Para safe_printf
#include "cmsis_os.h" // Inclui as funções do FreeRTOS
#include "FreeRTOS.h"
#include "queue.h"
#include "mutex_manager.h"


void print_nofiltered_message(J1939_Message msg) {
	//osMutexAcquire(queue_mutex1, osWaitForever);
	safe_printf("Mensagem - ID: 0x%08lX | DLC: %d | Dados: [", (unsigned long)msg.id, msg.dlc);
    for (int i = 0; i < msg.dlc; i++) {
        safe_printf("0x%02X", msg.data[i]);
        if (i < msg.dlc - 1) {
            safe_printf(", ");
        }
    }
    safe_printf("]\n");
   // osMutexRelease(queue_mutex1);
    osDelay(pdMS_TO_TICKS(100));
}

void print_filtered_message(J1939_Message msg) {
	//osMutexAcquire(queue_mutex2, osWaitForever);
	safe_printf("Mensagem Filtrada - ID: 0x%08lX | DLC: %d | Dados: [", (unsigned long)msg.id, msg.dlc);
    for (int i = 0; i < msg.dlc; i++) {
        safe_printf("0x%02X", msg.data[i]);
        if (i < msg.dlc - 1) {
            safe_printf(", ");
        }
    }
    safe_printf("]\n");
   // osMutexRelease(queue_mutex2);
    osDelay(pdMS_TO_TICKS(100));
}
