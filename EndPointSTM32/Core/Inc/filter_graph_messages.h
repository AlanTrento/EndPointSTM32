/*
 * filter_graph_messages.h
 *
 *  Created on: Mar 24, 2025
 *      Author: Alan
 */

#ifndef FILTER_GRAPH_MESSAGES_H
#define FILTER_GRAPH_MESSAGES_H

#include <stdint.h> // Para tipos como uint32_t e uint8_t
#include <stdio.h>  // Para printf
#include "cmsis_os.h" // FreeRTOS
#include <stdio.h>    // Para printf
#include <string.h>   // Para memcpy
#include "FreeRTOS.h"
#include "queue.h"
#include "task_generate_messages.h"

// Declaração da segunda fila
extern osMessageQueueId_t message_queueHandle2;

// Função para filtrar mensagens relevantes para gráficos
void filter_graph_messages(uint32_t id, uint8_t data[], int dlc);


#endif // FILTER_GRAPH_MESSAGES_H
