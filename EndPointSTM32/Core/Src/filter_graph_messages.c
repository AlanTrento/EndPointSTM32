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
#include "FreeRTOS.h"
#include "queue.h"
#include "mutex_manager.h"

// Declaração da segunda fila
extern osMessageQueueId_t message_queueHandle2;

// Função para filtrar mensagens relevantes para gráficos
void filter_graph_messages(uint32_t id, uint8_t data[], int dlc) {
    // IDs das mensagens relevantes para gráficos
    uint32_t graph_message_ids[] = {0x18FEF700, 0x18FEF600, 0x18FEF500, 0x18FEF400};
    int num_graph_messages = sizeof(graph_message_ids) / sizeof(graph_message_ids[0]);

    // Verifica se o ID da mensagem está na lista de IDs relevantes
    for (int i = 0; i < num_graph_messages; i++) {
        if (id == graph_message_ids[i]) {
            // Log de debug: Nova mensagem recebida
            safe_printf("Nova mensagem recebida - ID: 0x%X | DLC: %d\n", id, dlc);

            // Cria uma estrutura de mensagem para enviar à segunda fila
            J1939_Message filtered_msg;
            filtered_msg.id = id;
            filtered_msg.dlc = dlc;
            memcpy(filtered_msg.data, data, dlc);

            // Log de debug: Tentando adquirir o mutex
            safe_printf("Tentando adquirir o mutex queue_mutex...\n");

            // Adquire o mutex para proteger o acesso à fila
            osMutexAcquire(queue_mutex, osWaitForever);

            // Log de debug: Mutex adquirido, verificando o estado da fila
            UBaseType_t spaces_available = uxQueueSpacesAvailable(message_queueHandle2);
            safe_printf("Espaço disponível na fila message_queueHandle2: %lu\n", spaces_available);

            // Envia a mensagem filtrada para a segunda fila
            if (xQueueSend(message_queueHandle2, &filtered_msg, portMAX_DELAY) == pdPASS) {
                // Log de debug: Mensagem enviada com sucesso
                safe_printf("Mensagem enviada com sucesso para message_queueHandle2 - ID: 0x%X\n", id);

                // Imprime a mensagem filtrada para debug
                print_filtered_message(filtered_msg);
            } else {
                // Log de debug: Falha ao enviar mensagem para a fila
                safe_printf("Erro: Falha ao enviar mensagem para message_queueHandle2 - ID: 0x%X\n", id);
            }

            // Libera o mutex
            osMutexRelease(queue_mutex);

            // Log de debug: Mutex liberado
            safe_printf("Mutex queue_mutex liberado.\n");

            break; // Sai do loop após encontrar o ID correspondente
        }
    }
}
