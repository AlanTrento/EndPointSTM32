#ifndef PRINT_FILTERED_MESSAGE_H
#define PRINT_FILTERED_MESSAGE_H

#include <stdint.h> // Para tipos como uint8_t
#include "FreeRTOS.h"
#include "queue.h"
#include "task_generate_messages.h"

// Estrutura para representar uma mensagem J1939
typedef struct {
    uint32_t id;       // ID da mensagem
    uint8_t dlc;       // Tamanho dos dados (Data Length Code)
    uint8_t data[8];   // Dados da mensagem (máximo de 8 bytes)//
} J1939_Message;

// Função para imprimir mensagens filtradas
void print_filtered_message(J1939_Message msg);
void print_nofiltered_message(J1939_Message msg);


#endif // PRINT_FILTERED_MESSAGE_H
