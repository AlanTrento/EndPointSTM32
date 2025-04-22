/*
 * task_generate_messages.c
 *
 *  Created on: Mar 19, 2025
 *      Author: Alan
 */
#include "task_generate_messages.h"
#include "cmsis_os.h" // FreeRTOS
#include <stdio.h>    // Para printf
#include <string.h>   // Para memcpy
#include "FreeRTOS.h"
#include "queue.h"
#include "mutex_manager.h"
// Declaração da fila global
extern osMessageQueueId_t message_queueHandle;

// Estrutura para representar uma mensagem J1939
typedef struct {
    uint32_t id;       // ID da mensagem
    uint8_t dlc;       // Tamanho dos dados (Data Length Code)//
    uint8_t data[8];   // Dados da mensagem (máximo de 8 bytes)
} J1939_Message;



void send_timed_message(uint32_t id, uint8_t *data, uint8_t dlc, uint32_t interval_ms, uint32_t *last_sent) {
    uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;

    // Verifica se é hora de enviar a mensagem
    if ((current_time - *last_sent) >= interval_ms) {
        // Verifica o espaço disponível na fila antes de criar a mensagem
        UBaseType_t queue_space = uxQueueSpacesAvailable(message_queueHandle);
        if (queue_space == 0) {
            // A fila está cheia, imprime um aviso e ignora a mensagem
            safe_printf("AVISO: Fila cheia! Mensagem ignorada - ID: 0x%lX\n", id);
            return; // Sai da função sem enviar a mensagem
        }

        // Cria a mensagem
        J1939_Message msg;
        msg.id = id;
        msg.dlc = dlc;
        memcpy(msg.data, data, dlc);

        // Envia a mensagem para a fila
        if (xQueueSend(message_queueHandle, &msg, pdMS_TO_TICKS(100)) != pdPASS) {
            safe_printf("Erro ao enviar mensagem para fila - ID: 0x%lX (timeout)\n", msg.id);
        } else {
            // Atualiza o timestamp do último envio
            *last_sent = current_time;
        }
    }
}


/*// Função genérica para enviar mensagens temporizadas
void send_timed_message(uint32_t id, uint8_t *data, uint8_t dlc, uint32_t interval_ms, uint32_t *last_sent) {
    uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;

    // Verifica se é hora de enviar a mensagem
    if ((current_time - *last_sent) >= interval_ms) {
        // Cria a mensagem
        J1939_Message msg;
        msg.id = id;
        msg.dlc = dlc;
        memcpy(msg.data, data, dlc);

        // Envia a mensagem para a fila
        if (xQueueSend(message_queueHandle, &msg, pdMS_TO_TICKS(100)) != pdPASS) {
            printf("Erro ao enviar mensagem para fila - ID: 0x%lX (Fila cheia ou timeout)\n", msg.id);
        } else {
            // Atualiza o timestamp do último envio
            *last_sent = current_time;
        }

        // Verifica se a fila está cheia
        UBaseType_t queue_space = uxQueueSpacesAvailable(message_queueHandle);
        if (queue_space == 0) {
            printf("AVISO: A fila está cheia! Não é possível enviar mais mensagens.\n");
        }
    }
}*/

// Task para geração de mensagens
void StartTaskGenerateMessages(void *argument) {
    // Parâmetros iniciais
    int engine_speed = 127;           // RPM inicial
    int coolant_temp = 0;             // Temperatura inicial
    int oil_pressure = 0;             // Pressão inicial
    int fuel_level = 0;               // Nível de combustível inicial
    int battery_voltage = 0;          // Tensão inicial
    int turbo_pressure = 0;           // Pressão do turbo inicial
    int intake_air_temp = 0;          // Temperatura do ar de admissão inicial
    int vehicle_speed = 0;            // Velocidade do veículo inicial
    int brake_status = 0;             // Estado do freio (0 = desativado, 1 = ativado)
    int aux_fuel_level = 0;           // Nível de combustível no tanque auxiliar inicial
    int seed_count = 0;               // Contagem inicial de sementes
    int liters_sprayed = 0;           // Litros pulverizados inicial
    int ambient_temp = 20;            // Temperatura ambiente inicial (°C)
    int fuel_level_main = 100;        // Nível de combustível no tanque principal inicial (%)

    // Timestamps para controle de intervalo
    uint32_t last_sent_engine = 0;
    uint32_t last_sent_coolant = 0;
    uint32_t last_sent_oil = 0;
    uint32_t last_sent_fuel = 0;
    uint32_t last_sent_battery = 0;
    uint32_t last_sent_turbo = 0;
    uint32_t last_sent_intake = 0;
    uint32_t last_sent_speed = 0;
    uint32_t last_sent_brake = 0;
    uint32_t last_sent_aux_fuel = 0;
    uint32_t last_sent_seed = 0;
    uint32_t last_sent_spray = 0;
    uint32_t last_sent_temp = 0;
    uint32_t last_sent_fuel_main = 0;

    // Loop de simulação
    while (1) {
        // Atualiza valores das mensagens anteriores
        engine_speed += 10;           // Aumenta RPM
        coolant_temp += 5;            // Aumenta temperatura
        oil_pressure += 10;           // Aumenta pressão
        fuel_level += 5;              // Aumenta nível de combustível
        battery_voltage += 1;         // Aumenta tensão
        turbo_pressure += 2;          // Aumenta pressão do turbo
        intake_air_temp += 3;         // Aumenta temperatura do ar de admissão
        vehicle_speed += 1;           // Aumenta velocidade do veículo
        brake_status = (vehicle_speed > 50) ? 1 : 0; // Freio ativado se velocidade > 50
        aux_fuel_level += 2;          // Aumenta nível de combustível no tanque auxiliar

        // Atualiza valores das novas mensagens para gráficos
        seed_count += 50;            // Incrementa contagem de sementes
        liters_sprayed += 10;        // Incrementa litros pulverizados
        ambient_temp += 1;           // Incrementa temperatura ambiente
        fuel_level_main -= 1;        // Decrementa nível de combustível no tanque principal

        // Limites realistas para as mensagens
        if (engine_speed > 6000) engine_speed = 6000;
        if (coolant_temp > 120) coolant_temp = 120;
        if (oil_pressure > 500) oil_pressure = 500;
        if (fuel_level > 100) fuel_level = 100;
        if (battery_voltage > 15) battery_voltage = 15;
        if (turbo_pressure > 250) turbo_pressure = 250;
        if (intake_air_temp > 100) intake_air_temp = 100;
        if (vehicle_speed > 120) vehicle_speed = 120;
        if (aux_fuel_level > 100) aux_fuel_level = 100;
        if (seed_count > 10000) seed_count = 10000;          // Máximo de 10.000 sementes
        if (liters_sprayed > 500) liters_sprayed = 500;      // Máximo de 500 litros
        if (ambient_temp > 40) ambient_temp = 40;           // Máximo de 40°C
        if (fuel_level_main < 0) fuel_level_main = 0;       // Mínimo de 0%

        // Montagem dos dados das mensagens
        unsigned char engine_data[8] = {0x01, 0xFF, 0x00, (unsigned char)(engine_speed & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char coolant_data[8] = {0x02, 0x00, 0x00, (unsigned char)(coolant_temp & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char oil_data[8] = {0x03, 0x00, 0x00, (unsigned char)(oil_pressure & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char fuel_data[8] = {0x04, 0x00, 0x00, (unsigned char)(fuel_level & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char battery_data[8] = {0x05, 0x00, 0x00, (unsigned char)(battery_voltage & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char turbo_data[8] = {0x06, 0x00, 0x00, (unsigned char)(turbo_pressure & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char intake_data[8] = {0x07, 0x00, 0x00, (unsigned char)(intake_air_temp & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char speed_data[8] = {0x08, 0x00, 0x00, (unsigned char)(vehicle_speed & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char brake_data[8] = {0x09, 0x00, 0x00, (unsigned char)(brake_status & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char aux_fuel_data[8] = {0x0A, 0x00, 0x00, (unsigned char)(aux_fuel_level & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char seed_data[8] = {0x0B, 0x00, 0x00, (unsigned char)((seed_count >> 8) & 0xFF), (unsigned char)(seed_count & 0xFF), 0x00, 0x00, 0x00};
        unsigned char spray_data[8] = {0x0C, 0x00, 0x00, (unsigned char)((liters_sprayed >> 8) & 0xFF), (unsigned char)(liters_sprayed & 0xFF), 0x00, 0x00, 0x00};
        unsigned char temp_data[8] = {0x0D, 0x00, 0x00, (unsigned char)(ambient_temp & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char fuel_main_data[8] = {0x0E, 0x00, 0x00, (unsigned char)(fuel_level_main & 0xFF), 0x00, 0x00, 0x00, 0x00};

        // Envio das mensagens com temporização
        send_timed_message(0x18FEE500, engine_data, 8, 200, &last_sent_engine);   // RPM
        send_timed_message(0x18FEF100, coolant_data, 8, 200, &last_sent_coolant); // Temperatura
        send_timed_message(0x18FEDA00, oil_data, 8, 200, &last_sent_oil);         // Pressão
        send_timed_message(0x18FEBF00, fuel_data, 8, 200, &last_sent_fuel);       // Combustível
        send_timed_message(0x18FECA00, battery_data, 8, 200, &last_sent_battery); // Tensão
        send_timed_message(0x18FEF200, turbo_data, 8, 500, &last_sent_turbo);     // Pressão do turbo
        send_timed_message(0x18FEF300, intake_data, 8, 500, &last_sent_intake);   // Temperatura do ar
        send_timed_message(0x18F00400, speed_data, 8, 500, &last_sent_speed);     // Velocidade
        send_timed_message(0x18F00500, brake_data, 8, 500, &last_sent_brake);     // Estado do freio
        send_timed_message(0x18F00600, aux_fuel_data, 8, 500, &last_sent_aux_fuel); // Combustível auxiliar
        send_timed_message(0x18FEF400, fuel_main_data, 8, 1000, &last_sent_fuel_main); // Nível de combustível principal
        send_timed_message(0x18FEF500, temp_data, 8, 1000, &last_sent_temp);      // Temperatura ambiente
        send_timed_message(0x18FEF600, spray_data, 8, 1000, &last_sent_spray);    // Litros pulverizados
        send_timed_message(0x18FEF700, seed_data, 8, 1000, &last_sent_seed);      // Contagem de sementes

        // Aguarda um curto intervalo antes de verificar novamente
        osDelay(pdMS_TO_TICKS(10));
    }
}

/*
#include "task_generate_messages.h"
#include "cmsis_os.h" // FreeRTOS
#include <stdio.h>    // Para printf
#include <string.h>   // Para memcpy
#include "FreeRTOS.h"
#include "queue.h"

// Declaração da fila global
extern osMessageQueueId_t message_queueHandle;

// Estrutura para representar uma mensagem J1939
typedef struct {
    uint32_t id;       // ID da mensagem
    uint8_t dlc;       // Tamanho dos dados (Data Length Code)
    uint8_t data[8];   // Dados da mensagem (máximo de 8 bytes)
} J1939_Message;

// Task para geração de mensagens
void StartTaskGenerateMessages(void *argument) {
    // Parâmetros iniciais
    int engine_speed = 127;           // RPM inicial
    int coolant_temp = 0;             // Temperatura inicial
    int oil_pressure = 0;             // Pressão inicial
    int fuel_level = 0;               // Nível de combustível inicial
    int battery_voltage = 0;          // Tensão inicial
    int turbo_pressure = 0;           // Pressão do turbo inicial
    int intake_air_temp = 0;          // Temperatura do ar de admissão inicial
    int vehicle_speed = 0;            // Velocidade do veículo inicial
    int brake_status = 0;             // Estado do freio (0 = desativado, 1 = ativado)
    int aux_fuel_level = 0;           // Nível de combustível no tanque auxiliar inicial

    // Novos parâmetros para gráficos
    int seed_count = 0;              // Contagem inicial de sementes
    int liters_sprayed = 0;          // Litros pulverizados inicial
    int ambient_temp = 20;           // Temperatura ambiente inicial (°C)
    int fuel_level_main = 100;       // Nível de combustível no tanque principal inicial (%)

    // Loop de simulação
    while (1) {
        // Atualiza valores das mensagens anteriores
        engine_speed += 10;           // Aumenta RPM
        coolant_temp += 5;            // Aumenta temperatura
        oil_pressure += 10;           // Aumenta pressão
        fuel_level += 5;              // Aumenta nível de combustível
        battery_voltage += 1;         // Aumenta tensão
        turbo_pressure += 2;          // Aumenta pressão do turbo
        intake_air_temp += 3;         // Aumenta temperatura do ar de admissão
        vehicle_speed += 1;           // Aumenta velocidade do veículo
        brake_status = (vehicle_speed > 50) ? 1 : 0; // Freio ativado se velocidade > 50
        aux_fuel_level += 2;          // Aumenta nível de combustível no tanque auxiliar

        // Atualiza valores das novas mensagens para gráficos
        seed_count += 50;            // Incrementa contagem de sementes
        liters_sprayed += 10;        // Incrementa litros pulverizados
        ambient_temp += 1;           // Incrementa temperatura ambiente
        fuel_level_main -= 1;        // Decrementa nível de combustível no tanque principal

        // Limites realistas para as mensagens anteriores
        if (engine_speed > 6000) engine_speed = 6000;
        if (coolant_temp > 120) coolant_temp = 120;
        if (oil_pressure > 500) oil_pressure = 500;
        if (fuel_level > 100) fuel_level = 100;
        if (battery_voltage > 15) battery_voltage = 15;
        if (turbo_pressure > 250) turbo_pressure = 250;
        if (intake_air_temp > 100) intake_air_temp = 100;
        if (vehicle_speed > 120) vehicle_speed = 120;
        if (aux_fuel_level > 100) aux_fuel_level = 100;

        // Limites realistas para as novas mensagens
        if (seed_count > 10000) seed_count = 10000;          // Máximo de 10.000 sementes
        if (liters_sprayed > 500) liters_sprayed = 500;      // Máximo de 500 litros
        if (ambient_temp > 40) ambient_temp = 40;           // Máximo de 40°C
        if (fuel_level_main < 0) fuel_level_main = 0;       // Mínimo de 0%

        // Montagem dos dados das mensagens antigas
        unsigned char engine_data[8] = {0x01, 0xFF, 0x00, (unsigned char)(engine_speed & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char coolant_data[8] = {0x02, 0x00, 0x00, (unsigned char)(coolant_temp & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char oil_data[8] = {0x03, 0x00, 0x00, (unsigned char)(oil_pressure & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char fuel_data[8] = {0x04, 0x00, 0x00, (unsigned char)(fuel_level & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char battery_data[8] = {0x05, 0x00, 0x00, (unsigned char)(battery_voltage & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char turbo_data[8] = {0x06, 0x00, 0x00, (unsigned char)(turbo_pressure & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char intake_data[8] = {0x07, 0x00, 0x00, (unsigned char)(intake_air_temp & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char speed_data[8] = {0x08, 0x00, 0x00, (unsigned char)(vehicle_speed & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char brake_data[8] = {0x09, 0x00, 0x00, (unsigned char)(brake_status & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char aux_fuel_data[8] = {0x0A, 0x00, 0x00, (unsigned char)(aux_fuel_level & 0xFF), 0x00, 0x00, 0x00, 0x00};

        // Montagem dos dados das novas mensagens para gráficos
        unsigned char seed_data[8] = {0x0B, 0x00, 0x00, (unsigned char)((seed_count >> 8) & 0xFF), (unsigned char)(seed_count & 0xFF), 0x00, 0x00, 0x00};
        unsigned char spray_data[8] = {0x0C, 0x00, 0x00, (unsigned char)((liters_sprayed >> 8) & 0xFF), (unsigned char)(liters_sprayed & 0xFF), 0x00, 0x00, 0x00};
        unsigned char temp_data[8] = {0x0D, 0x00, 0x00, (unsigned char)(ambient_temp & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char fuel_main_data[8] = {0x0E, 0x00, 0x00, (unsigned char)(fuel_level_main & 0xFF), 0x00, 0x00, 0x00, 0x00};

        // Envio das mensagens simuladas para a fila
        J1939_Message msg;

        // Mensagem de RPM
        msg.id = 0x18FEE500;
        msg.dlc = 8;
        memcpy(msg.data, engine_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de temperatura
        msg.id = 0x18FEF100;
        msg.dlc = 8;
        memcpy(msg.data, coolant_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de pressão
        msg.id = 0x18FEDA00;
        msg.dlc = 8;
        memcpy(msg.data, oil_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de combustível
        msg.id = 0x18FEBF00;
        msg.dlc = 8;
        memcpy(msg.data, fuel_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de tensão
        msg.id = 0x18FECA00;
        msg.dlc = 8;
        memcpy(msg.data, battery_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        osDelay(pdMS_TO_TICKS(500));

        // Mensagem de pressão do turbo
        msg.id = 0x18FEF200;
        msg.dlc = 8;
        memcpy(msg.data, turbo_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de temperatura do ar
        msg.id = 0x18FEF300;
        msg.dlc = 8;
        memcpy(msg.data, intake_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de velocidade
        msg.id = 0x18F00400;
        msg.dlc = 8;
        memcpy(msg.data, speed_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de estado do freio
        msg.id = 0x18F00500;
        msg.dlc = 8;
        memcpy(msg.data, brake_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de combustível auxiliar
        msg.id = 0x18F00600;
        msg.dlc = 8;
        memcpy(msg.data, aux_fuel_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        osDelay(pdMS_TO_TICKS(500));

        // Mensagem de nível de combustível principal
        msg.id = 0x18FEF400; // ID da mensagem para nível de combustível principal
        msg.dlc = 8;
        memcpy(msg.data, fuel_main_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de temperatura ambiente
        msg.id = 0x18FEF500; // ID da mensagem para temperatura ambiente
        msg.dlc = 8;
        memcpy(msg.data, temp_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de litros pulverizados
        msg.id = 0x18FEF600; // ID da mensagem para litros pulverizados
        msg.dlc = 8;
        memcpy(msg.data, spray_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Mensagem de contagem de sementes
        msg.id = 0x18FEF700; // ID da mensagem para contagem de sementes
        msg.dlc = 8;
        memcpy(msg.data, seed_data, 8);
        xQueueSend(message_queueHandle, &msg, portMAX_DELAY);

        // Aguarda 1 segundo antes de enviar a próxima mensagem
        osDelay(pdMS_TO_TICKS(1000));
    }
}
*/
