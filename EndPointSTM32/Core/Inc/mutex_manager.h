/*
 * mutex_manager.h
 *
 *  Created on: Mar 31, 2025
 *      Author: Alan
 */
#ifndef MUTEX_MANAGER_H
#define MUTEX_MANAGER_H

#include "cmsis_os.h"

// Declaração dos mutexes globais
extern osMutexId_t queue_mutex;
extern osMutexId_t queue_mutex1;
extern osMutexId_t queue_mutex2;
extern osMutexId_t print_mutex; // Mutex para impressão

// Função para inicializar os mutexes
void initialize_mutexes(void);

// Função thread-safe para impressão
void safe_printf(const char* format, ...);

#endif // MUTEX_MANAGER_H
