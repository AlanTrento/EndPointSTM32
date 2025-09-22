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
#include "print_filtered_message.h"
#include <stdlib.h>  // <<< adicione esta linha perto dos outros includes
// Declaração da fila global
extern osMessageQueueId_t message_queueHandle;
extern volatile uint32_t msgs_geradas;
extern volatile uint32_t msgs_descartadas;

void send_timed_message(uint32_t id, uint8_t *data, uint8_t dlc, uint32_t interval_ms, uint32_t *last_sent) {
    uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;

    if ((current_time - *last_sent) >= interval_ms) {
        UBaseType_t queue_space = uxQueueSpacesAvailable(message_queueHandle);

        // Verifica se há espaço
        if (queue_space > 0) {
            J1939_Message msg;
            msg.id = id;
            msg.dlc = dlc;
            memcpy(msg.data, data, dlc);

            if (xQueueSend(message_queueHandle, &msg, pdMS_TO_TICKS(100)) == pdPASS) {
                msgs_geradas++; // ✅ Contador incrementa quando envia
                *last_sent = current_time;
            } else {
                msgs_descartadas++; // ❌ Falha no envio
                safe_printf("Erro ao enviar mensagem para fila - ID: 0x%lX (timeout)\n", msg.id);
            }
        } else {
            msgs_descartadas++; // ❌ Sem espaço
            safe_printf("[WARN] Fila cheia, descartando ID: 0x%lX\n", id);
        }
    }
}



void StartTaskGenerateMessages(void *argument) {
    // Parâmetros iniciais (valores base)
    int engine_speed = 127;           // RPM inicial (mantido)
    int coolant_temp = 0;             // Temperatura do motor (mantido)
    int oil_pressure = 0;             // Pressão inicial (mantido)
    int fuel_level = 0;               // Nível de combustível (mantido)
    int battery_voltage = 0;          // Tensão inicial (mantido)
    int turbo_pressure = 0;           // Pressão do turbo inicial (mantido)
    int intake_air_temp = 0;          // Temperatura do ar de admissão inicial (mantido)
    int vehicle_speed_x10 = 10;       // velocidade *10 (inicia 1.0 km/h => 10)
    int brake_status = 0;             // Estado do freio (0 = desativado, 1 = ativado)
    int aux_fuel_level = 0;           // Nível de combustível no tanque auxiliar inicial
    int seed_count = 0;               // Contagem inicial de sementes (valor enviado: 16 bits)
    int liters_sprayed = 0;           // Litros pulverizados inicial (valor enviado: 16 bits)
    int ambient_temp = 25;            // Temperatura ambiente inicial (°C) -> começamos em 25
    int fuel_level_main = 100;        // Nível de combustível no tanque principal inicial (%)

    // Timestamps para controle de intervalo (mantidos)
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

    // ---- constantes de simulação (ajustáveis) ----
    const int SPEED_MIN_X10 = 10;   // 1.0 km/h -> 10
    const int SPEED_RAMP_X10 = 45;  // 4.5 km/h -> 45 (ponto onde chegamos ao alvo)
    const int SPEED_STABLE_MIN_X10 = 45;
    const int SPEED_STABLE_MAX_X10 = 55; // 5.5 km/h -> 55

    const int SEED_MIN_START = 10;
    const int SEED_MAX_START = 50;
    const int SEED_MIN_FINAL = 245;
    const int SEED_MAX_FINAL = 265;

    const int SPRAY_MIN_START = 0;
    const int SPRAY_MAX_START = 100;
    const int SPRAY_MIN_FINAL = 1900;
    const int SPRAY_MAX_FINAL = 2005;

    // Temperatura: crescer de 25 -> 32 ao longo do dia
    const int TEMP_MIN = 25;
    const int TEMP_MAX = 32;
    const int TEMP_DEGREES = (TEMP_MAX - TEMP_MIN); // 7
    //const uint32_t TEMP_MESSAGE_INTERVAL_MS = 1000; // sua chamada já usa 1000 ms
    const uint32_t SECONDS_PER_DAY = 24 * 3600;
    // Mensagens por grau (aprox.) considerando 1 msg/s: 86400 / 7 ≈ 12343
    //const uint32_t MESSAGES_PER_DAY = SECONDS_PER_DAY / (TEMP_MESSAGE_INTERVAL_MS / 1000);
    //const uint32_t MESSAGES_PER_DEGREE = (MESSAGES_PER_DAY + TEMP_DEGREES/2) / TEMP_DEGREES; // arred.

    // Combustível: valores assumidos - ajuste se quiser (explico depois)
    const float FUEL_TANK_L = 200.0f;               // capacidade do tanque (L) - ajuste se necessário
    const float FUEL_CONS_L_PER_H_AT_5 = 10.0f;     // consumo a 5 km/h (L/h) - ajuste conforme trator
    const int FUEL_PERCENT_STEP = 5;                // decremento por passo (5%)
    const int FUEL_STEPS = 100 / FUEL_PERCENT_STEP; // 20 passos
    // tempo total para esvaziar em segundos e tempo por passo
    const float TOTAL_SECONDS_TO_EMPTY = (FUEL_TANK_L / FUEL_CONS_L_PER_H_AT_5) * 3600.0f; // ex: 20h -> 72000s
    const float SECONDS_PER_FUEL_STEP = TOTAL_SECONDS_TO_EMPTY / (float)FUEL_STEPS;         // ex: 3600s
    // se mensagens de combustível são a cada 1s => messages per step = SECONDS_PER_FUEL_STEP

    // controle de atualização interno (não altera envio)
    const uint32_t SIM_UPDATE_MS = 500; // atualiza lógica a cada 500 ms (suaviza e é leve)
    srand((unsigned int)xTaskGetTickCount()); // semente para rand (ok em embed)

    uint32_t last_update_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;
    uint32_t acc_temp_ms = 0;
    uint32_t acc_fuel_ms = 0;

    // Para suavização das transições
    const float SMOOTHING_ALPHA = 0.15f; // 0..1, maior = mais rápido para atingir target

    // loop de simulação
    while (1) {
        // tempo decorrido desde a última atualização da lógica de simulação
        uint32_t now_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;
        uint32_t delta_ms = (now_ms >= last_update_ms) ? (now_ms - last_update_ms) : 0;

        if (delta_ms >= SIM_UPDATE_MS) {
            last_update_ms = now_ms;

            // ----------------------------------------------------
            // 1) VELOCIDADE (vehicle_speed_x10) - sobe até 4.5 e depois oscila 4.5..5.5
            // ----------------------------------------------------
            if (vehicle_speed_x10 < SPEED_RAMP_X10) {
                // acelera progressivamente: +1..+3 (tenth) por update
                vehicle_speed_x10 += (rand() % 3) + 1;
                if (vehicle_speed_x10 > SPEED_RAMP_X10) vehicle_speed_x10 = SPEED_RAMP_X10;
            } else {
                // oscila suave entre 45 e 55
                int dv = (int)(rand() % 7) - 3; // -3..+3
                vehicle_speed_x10 += dv;
                if (vehicle_speed_x10 < SPEED_STABLE_MIN_X10) vehicle_speed_x10 = SPEED_STABLE_MIN_X10;
                if (vehicle_speed_x10 > SPEED_STABLE_MAX_X10) vehicle_speed_x10 = SPEED_STABLE_MAX_X10;
            }

            // brake_status: pequeno ruído (freios raramente ativos)
            brake_status = (rand() % 100 < 2) ? 1 : 0;

            // ----------------------------------------------------
            // 2) SEED COUNT (segue a velocidade) -> alvo 245..265
            // ----------------------------------------------------
            // progress 0..1 conforme velocidade entre min e ramp
            float speed_progress = 0.0f;
            if (vehicle_speed_x10 <= SPEED_MIN_X10) speed_progress = 0.0f;
            else {
                float denom = (float)(SPEED_RAMP_X10 - SPEED_MIN_X10);
                speed_progress = (float)(vehicle_speed_x10 - SPEED_MIN_X10) / denom;
                if (speed_progress < 0.0f) speed_progress = 0.0f;
                if (speed_progress > 1.0f) speed_progress = 1.0f;
            }

            // leva os targets de start -> final conforme speed_progress
            int seed_target_min = SEED_MIN_START + (int)((SEED_MIN_FINAL - SEED_MIN_START) * speed_progress + 0.5f);
            int seed_target_max = SEED_MAX_START + (int)((SEED_MAX_FINAL - SEED_MAX_START) * speed_progress + 0.5f);
            if (seed_target_min < SEED_MIN_START) seed_target_min = SEED_MIN_START;
            if (seed_target_max < seed_target_min) seed_target_max = seed_target_min;

            // escolhe target aleatório na faixa
            int seed_target = seed_target_min + (seed_target_max > seed_target_min ? (rand() % (seed_target_max - seed_target_min + 1)) : 0);

            // suaviza a chegada ao target (ex.: move uma fração do delta)
            int delta_seed = seed_target - seed_count;
            int change_seed = (int)(delta_seed * SMOOTHING_ALPHA) + ((rand() % 5) - 2); // ruído -2..+2
            seed_count += change_seed;
            // limites fortes
            if (seed_count < 0) seed_count = 0;
            if (seed_count > 10000) seed_count = 10000;

            // ----------------------------------------------------
            // 3) SPRAY (litros pulverizados) - inicia em 0 -> final ~2005, varia 1900..2005..
            // ----------------------------------------------------
            int spray_target_min = SPRAY_MIN_START + (int)((SPRAY_MIN_FINAL - SPRAY_MIN_START) * speed_progress + 0.5f);
            int spray_target_max = SPRAY_MAX_START + (int)((SPRAY_MAX_FINAL - SPRAY_MAX_START) * speed_progress + 0.5f);
            if (spray_target_min < SPRAY_MIN_START) spray_target_min = SPRAY_MIN_START;
            if (spray_target_max < spray_target_min) spray_target_max = spray_target_min;

            int spray_target = spray_target_min + (spray_target_max > spray_target_min ? (rand() % (spray_target_max - spray_target_min + 1)) : 0);

            int delta_spray = spray_target - liters_sprayed;
            int change_spray = (int)(delta_spray * SMOOTHING_ALPHA) + ((rand() % 11) - 5); // -5..+5
            liters_sprayed += change_spray;
            if (liters_sprayed < 0) liters_sprayed = 0;
            if (liters_sprayed > 30000) liters_sprayed = 30000; // segurança

            // ----------------------------------------------------
            // 4) TEMPERATURA AMBIENTE - sobe de 25 até 32 muito devagar
            // ----------------------------------------------------
            // acumula tempo decorrido para temperatura
            acc_temp_ms += delta_ms;
            // calc segundos por grau (equivalente a mensagens por grau quando msg interval = 1s)
            const uint32_t SECONDS_PER_DEGREE = (uint32_t)((float)SECONDS_PER_DAY / (float)TEMP_DEGREES + 0.5f); // ≈ 12343 s
            uint32_t ms_per_degree = SECONDS_PER_DEGREE * 1000U;

            if (ambient_temp < TEMP_MAX && acc_temp_ms >= ms_per_degree) {
                // sobe 1 grau a cada ms_per_degree
                uint32_t how_many = acc_temp_ms / ms_per_degree;
                ambient_temp += (int)how_many;
                if (ambient_temp > TEMP_MAX) ambient_temp = TEMP_MAX;
                acc_temp_ms = acc_temp_ms % ms_per_degree;
            }
            // se ambient_temp >= TEMP_MAX, mantemos (como pediu)

            // ----------------------------------------------------
            // 5) COMBUSTÍVEL - diminui 5% a cada "SECONDS_PER_FUEL_STEP" segundos
            // ----------------------------------------------------
            acc_fuel_ms += delta_ms;
            uint32_t ms_per_fuel_step = (uint32_t)(SECONDS_PER_FUEL_STEP * 1000.0f + 0.5f); // ex: 3600s -> 3.600.000 ms
            if (acc_fuel_ms >= ms_per_fuel_step) {
                uint32_t steps = acc_fuel_ms / ms_per_fuel_step;
                for (uint32_t s = 0; s < steps; ++s) {
                    fuel_level_main -= FUEL_PERCENT_STEP;
                    if (fuel_level_main < 0) fuel_level_main = 0;
                }
                acc_fuel_ms = acc_fuel_ms % ms_per_fuel_step;
            }

            // ----------------------------------------------------
            // Outros sensores simples (valores de exemplo / ruído)
            // ----------------------------------------------------
            // engine_speed: just keep as example but smoothed
            engine_speed += (rand() % 21) - 10; // -10..+10 por update
            if (engine_speed < 600) engine_speed = 600;
            if (engine_speed > 2200) engine_speed = 2200;

            oil_pressure = 250 + (rand() % 51) - 25; // 225..275
            battery_voltage = 138 + (rand() % 5) - 2; // 136..142 (representa 13.6..14.2 if scaled)
            turbo_pressure = 120 + (rand() % 41) - 20;
            intake_air_temp = ambient_temp + (rand() % 5) - 2;
        } // fim if(delta_ms >= SIM_UPDATE_MS)

        // ----------------------------
        // MONTAGEM DAS MENSAGENS (mesma forma de antes)
        // ----------------------------
        // Note: convert vehicle_speed_x10 back to a byte for sending (we send scaled*10)
        unsigned char engine_data[8] = {0x01, 0xFF, 0x00, (unsigned char)(engine_speed & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char coolant_data[8] = {0x02, 0x00, 0x00, (unsigned char)(coolant_temp & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char oil_data[8] = {0x03, 0x00, 0x00, (unsigned char)(oil_pressure & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char fuel_data[8] = {0x04, 0x00, 0x00, (unsigned char)(fuel_level & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char battery_data[8] = {0x05, 0x00, 0x00, (unsigned char)(battery_voltage & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char turbo_data[8] = {0x06, 0x00, 0x00, (unsigned char)(turbo_pressure & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char intake_data[8] = {0x07, 0x00, 0x00, (unsigned char)(intake_air_temp & 0xFF), 0x00, 0x00, 0x00, 0x00};
        // enviamos speed em décimos (ex: 45 => 4.5km/h)
        unsigned char speed_data[8] = {0x08, 0x00, 0x00, (unsigned char)(vehicle_speed_x10 & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char brake_data[8] = {0x09, 0x00, 0x00, (unsigned char)(brake_status & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char aux_fuel_data[8] = {0x0A, 0x00, 0x00, (unsigned char)(aux_fuel_level & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char seed_data[8] = {0x0B, 0x00, 0x00, (unsigned char)((seed_count >> 8) & 0xFF), (unsigned char)(seed_count & 0xFF), 0x00, 0x00, 0x00};
        unsigned char spray_data[8] = {0x0C, 0x00, 0x00, (unsigned char)((liters_sprayed >> 8) & 0xFF), (unsigned char)(liters_sprayed & 0xFF), 0x00, 0x00, 0x00};
        unsigned char temp_data[8] = {0x0D, 0x00, 0x00, (unsigned char)(ambient_temp & 0xFF), 0x00, 0x00, 0x00, 0x00};
        unsigned char fuel_main_data[8] = {0x0E, 0x00, 0x00, (unsigned char)(fuel_level_main & 0xFF), 0x00, 0x00, 0x00, 0x00};

        // ----------------------------
        // ENVIO (mantive os mesmos intervals e chamada)
        // ----------------------------
        send_timed_message(0x18FEE500, engine_data, 8, 200, &last_sent_engine);   // RPM
        send_timed_message(0x18FEF100, coolant_data, 8, 200, &last_sent_coolant); // Temperatura motor (ou sensor secund.)
        send_timed_message(0x18FEDA00, oil_data, 8, 200, &last_sent_oil);         // Pressão
        send_timed_message(0x18FEBF00, fuel_data, 8, 200, &last_sent_fuel);       // Combustível (genérico)
        send_timed_message(0x18FECA00, battery_data, 8, 200, &last_sent_battery); // Tensão
        send_timed_message(0x18FEF200, turbo_data, 8, 500, &last_sent_turbo);     // Pressão do turbo
        send_timed_message(0x18FEF300, intake_data, 8, 500, &last_sent_intake);   // Temperatura do ar
        send_timed_message(0x18F00400, speed_data, 8, 500, &last_sent_speed);     // Velocidade (décimos)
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



/*// Task para geração de mensagens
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
        send_timed_message(0x18FEF400, fuel_main_data, 8, 1000, &last_sent_fuel_main); // Nível de combustível principal-------------
        send_timed_message(0x18FEF500, temp_data, 8, 1000, &last_sent_temp);      // Temperatura ambiente-------------
        send_timed_message(0x18FEF600, spray_data, 8, 1000, &last_sent_spray);    // Litros pulverizados-------------
        send_timed_message(0x18FEF700, seed_data, 8, 1000, &last_sent_seed);      // Contagem de sementes-------------

        // Aguarda um curto intervalo antes de verificar novamente
        osDelay(pdMS_TO_TICKS(10));
    }
}*/
