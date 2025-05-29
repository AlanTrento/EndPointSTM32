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
#include "global.h"
// Declaração das filas globais

extern osMessageQueueId_t message_buffer_queue;
extern osMessageQueueId_t message_print_queue;
//
/**
 * @brief Envia uma mensagem filtrada para a fila de buffer.
 *
 * @param msg A mensagem J1939 a ser enviada.
 */
void print_filtered_message(J1939_Message msg) {
    // Verifica o espaço disponível na fila antes de enviar
    UBaseType_t queue_space = uxQueueSpacesAvailable(message_buffer_queue);
    if (queue_space > 0) {
        // Envia a mensagem filtrada para a fila de buffer
        if (xQueueSend(message_buffer_queue, &msg, portMAX_DELAY) != pdPASS) {
            safe_printf("Erro: Falha ao enviar mensagem filtrada para message_buffer_queue - ID: 0x%08lX\n", msg.id);
        }
    } else {
        safe_printf("04 AVISO: Fila de buffer cheia! Mensagem filtrada ignorada - ID: 0x%08lX\n", msg.id);
        return;
    }
}

void print_nofiltered_message(J1939_Message msg) {
    // Verifica o espaço disponível na fila antes de enviar
    UBaseType_t queue_space = uxQueueSpacesAvailable(message_buffer_queue);
    if (queue_space > 0) {
        // Envia a mensagem não filtrada para a fila de buffer
        if (xQueueSend(message_buffer_queue, &msg, portMAX_DELAY) != pdPASS) {
            safe_printf("Erro: Falha ao enviar mensagem não filtrada para message_buffer_queue - ID: 0x%08lX\n", msg.id);
        }
    } else {
        safe_printf("03 AVISO: Fila de buffer cheia! Mensagem não filtrada ignorada - ID: 0x%08lX\n", msg.id);
        return ;
    }
}
