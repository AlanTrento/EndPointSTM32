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
osMutexId_t print_mutex = NULL; // Mutex para impressão

// Função para inicializar os mutexes
void initialize_mutexes() {
    if (queue_mutex == NULL) {
        queue_mutex = osMutexNew(NULL);
        if (queue_mutex == NULL) {
            printf("Erro crítico: falha ao criar queue_mutex.\n");
        }
    }

    if (queue_mutex1 == NULL) {
        queue_mutex1 = osMutexNew(NULL);
        if (queue_mutex1 == NULL) {
            printf("Erro crítico: falha ao criar queue_mutex1.\n");
        }
    }

    if (print_mutex == NULL) {
        print_mutex = osMutexNew(NULL);
        if (print_mutex == NULL) {
            printf("Erro crítico: falha ao criar print_mutex.\n");
        }
    }
}

// Função thread-safe para impressão
void safe_printf(const char* format, ...) {
    // Adquire o mutex de impressão
    osMutexAcquire(print_mutex, osWaitForever);

    // Imprime a mensagem usando vprintf
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);

    // Libera o mutex de impressão
    osMutexRelease(print_mutex);
}
