/*
 * task_filter_messages.c
 *
 *  Created on: Mar 24, 2025
 *      Author: Alan
 */
#include "filter_graph_messages.h"
#include "print_filtered_message.h" // Inclui a função de impressão
#include "cmsis_os.h"              // FreeRTOS
#include <stdio.h>                 // Para printf
#include <string.h>                // Para memcpy
#include "cmsis_os.h" // Inclui as funções do FreeRTOS
#include "FreeRTOS.h"
#include "queue.h"
#include "mutex_manager.h"
// Declaração da segunda fila
extern osMessageQueueId_t message_queueHandle2;
extern osMessageQueueId_t message_queueHandle2;

// Função para filtrar mensagens relevantes para gráficos
void filter_graph_messages(uint32_t id, uint8_t data[], int dlc) {


    // IDs das mensagens relevantes para gráficos
    uint32_t graph_message_ids[] = {0x18FEF700, 0x18FEF600, 0x18FEF500, 0x18FEF400};
    int num_graph_messages = sizeof(graph_message_ids) / sizeof(graph_message_ids[0]);

    // Verifica se o ID da mensagem está na lista de IDs relevantes
    for (int i = 0; i < num_graph_messages; i++) {
        if (id == graph_message_ids[i]) {
            // Cria uma estrutura de mensagem para enviar à segunda fila
            J1939_Message filtered_msg;
            filtered_msg.id = id;
            filtered_msg.dlc = dlc;
            memcpy(filtered_msg.data, data, dlc);


            // Envia a mensagem filtrada para a segunda fila
            osMutexAcquire(queue_mutex, osWaitForever);
            if (xQueueSend(message_queueHandle2, &filtered_msg, portMAX_DELAY) == pdPASS) {
                // Imprime a mensagem filtrada para debug
                print_filtered_message(filtered_msg);
            } else {
                // Caso ocorra falha no envio para a fila, imprime um erro
                printf("Erro ao enviar mensagem para message_queueHandle2.\n");
            }
            osMutexRelease(queue_mutex);
            break; // Sai do loop após encontrar o ID correspondente
        }
    }
}
