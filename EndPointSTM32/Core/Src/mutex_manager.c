/*
 * mutex_manager.c
 *
 *  Created on: Mar 31, 2025
 *      Author: Alan
 */
#include "mutex_manager.h"
#include <stdio.h>
#include <stdarg.h>

// Definição dos mutexes globais
osMutexId_t queue_mutex = NULL;
osMutexId_t queue_mutex1 = NULL;
osMutexId_t queue_mutex2 = NULL; // Novo mutex
osMutexId_t print_mutex = NULL;

// Função para inicializar os mutexes
void initialize_mutexes() {
    // Configuração dos atributos para herança de prioridade
    osMutexAttr_t mutex_attr = {
        .name = "Mutex",          // Nome do mutex (opcional)
        .attr_bits = osMutexPrioInherit, // Habilita herança de prioridade
        .cb_mem = NULL,           // Gerenciamento automático de memória
        .cb_size = 0              // Tamanho padrão//
    };

    // Inicializa queue_mutex com herança de prioridade
    if (queue_mutex == NULL) {
        queue_mutex = osMutexNew(&mutex_attr);
        if (queue_mutex == NULL) {
            printf("Erro crítico: queue_mutex falha ao criar queue_mutex.\n");
        }
    }

    // Inicializa queue_mutex1 com herança de prioridade
    if (queue_mutex1 == NULL) {
        queue_mutex1 = osMutexNew(&mutex_attr);
        if (queue_mutex1 == NULL) {
            printf("Erro crítico: queue_mutex1 falha ao criar queue_mutex1.\n");
        }
    }

    // Inicializa queue_mutex2 com herança de prioridade
    if (queue_mutex2 == NULL) {
        queue_mutex2 = osMutexNew(&mutex_attr);
        if (queue_mutex2 == NULL) {
            printf("Erro crítico: queue_mutex2 falha ao criar queue_mutex2.\n");
        }
    }

    // Inicializa print_mutex com herança de prioridade
    if (print_mutex == NULL) {
        print_mutex = osMutexNew(&mutex_attr);
        if (print_mutex == NULL) {
            printf("Erro crítico: print_mutex falha ao criar print_mutex.\n");
        }
    }
}

// Função thread-safe para impressão
void safe_printf(const char* format, ...) {
    // Adquire o mutex de impressão
    osMutexAcquire(print_mutex, pdMS_TO_TICKS(10));

    // Imprime a mensagem usando vprintf
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);

    // Libera o mutex de impressão
    osMutexRelease(print_mutex);
}
