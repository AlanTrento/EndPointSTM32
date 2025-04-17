/*
 * task_generate_messages.h
 *
 *  Created on: Mar 19, 2025
 *      Author: Alan
 */

#ifndef TASK_GENERATE_MESSAGES_H
#define TASK_GENERATE_MESSAGES_H

#include "cmsis_os.h" // FreeRTOS
#include <stdint.h>   // Para tipos como uint32_t e uint8_t

// Declaração da fila global
extern osMessageQueueId_t message_queueHandle;

// Função genérica para enviar mensagens temporizadas
void send_timed_message(uint32_t id, uint8_t *data, uint8_t dlc, uint32_t interval_ms, uint32_t *last_sent);

// Task principal para geração de mensagens
void StartTaskGenerateMessages(void *argument);

#endif // TASK_GENERATE_MESSAGES_H
