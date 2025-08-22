/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  *******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "task_generate_messages.h" // Task de geração de mensagens
#include <stdio.h>    // Para printf
#include "cmsis_os.h" // Inclui as funções do FreeRTOS
#include "FreeRTOS.h"
#include "queue.h"
#include "print_filtered_message.h"
#include "filter_graph_messages.h"
#include "mutex_manager.h"
#include "e220.h"
#include "stm32g0xx_hal.h"
#include "stm32g0xx_hal_uart.h"
#include "stm32g0xx_hal_def.h"
#include "print_managers.h"
#include "global.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
osMutexId_t print_mutex = NULL;
osMutexId_t tx_mutex = NULL;
/* Monitoramento de throughput */
volatile uint32_t msgs_geradas = 0;
volatile uint32_t msgs_processadas = 0;
volatile uint32_t msgs_descartadas = 0;

/*commit aqq*/
/* Definitions for J1939Mensage */
osThreadId_t J1939MensageHandle;
const osThreadAttr_t J1939Mensage_attributes = {
  .name = "J1939Mensage",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 512 * 4//  .stack_size = 128 * 4
};
/* Definitions for FilterJ1939 */
osThreadId_t FilterJ1939Handle;
const osThreadAttr_t FilterJ1939_attributes = {
  .name = "FilterJ1939",
  .priority = (osPriority_t) osPriorityAboveNormal,
  .stack_size = 128 * 4
};
/* Definitions for DebugUART */
osThreadId_t DebugUARTHandle;
const osThreadAttr_t DebugUART_attributes = {
  .name = "DebugUART",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};
const osThreadAttr_t ImprimeTask_attributes = {
    .name = "ImprimeTask",
    .priority = (osPriority_t)osPriorityAboveNormal,
    .stack_size = 512 * 4
};//aumentei a prioridade
osThreadId_t ImprimeTaskHandle;

/* Definitions for message_queue */
osMessageQueueId_t message_queueHandle;
const osMessageQueueAttr_t message_queue_attributes = {
  .name = "message_queue"
};
osMessageQueueId_t message_queueHandle2;
const osMessageQueueAttr_t message_queue2_attributes = {
  .name = "message_queue2"
};

// Declaração da nova fila global
osMessageQueueId_t message_print_queue;
const osMessageQueueAttr_t message_print_queue_attributes = {
    .name = "message_print_queue"
};
osMessageQueueId_t message_buffer_queue = NULL;

const osThreadAttr_t MonitorTask_attributes = {
    .name = "MonitorTask",
    .priority = (osPriority_t)osPriorityLow,
    .stack_size = 128 * 4
};

osThreadId_t MonitorTaskHandle;
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART1_UART_Init(void);
void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);
void TaskImprime(void *argument);
void TaskMonitor(void *argument);
struct LoRa_Handler LoraTX = {0};
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// Função para redirecionar printf para UART (opcional)
int __io_putchar(int ch) {
    HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();

  MX_USART1_UART_Init();
  // Validação opcional
   if (huart1.Instance == NULL || huart1.gState != HAL_UART_STATE_READY) {
       safe_printf_uart(&huart2, "[ERRO] USART1 não está pronta.\r\n");
       while (1);
   }
  LoraTX.uart_handler = &huart1;
  // Teste se foi setado corretamente
  if (LoraTX.uart_handler == NULL || LoraTX.uart_handler->gState != HAL_UART_STATE_READY) {
      safe_printf_uart(&huart2, "[ERRO] LoraTX.uart_handler não configurado!\r\n");
      while (1);
  }

  /* USER CODE BEGIN 2 */
  // Sete o handler do LoRa

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  // Criação do mutex
  initialize_mutexes();
  if (print_mutex == NULL ) {
          safe_printf_uart(&huart2, "[ERRO] Mutex print_mutex não criado.\r\n");
          while (1);
      }
  if (tx_mutex == NULL ) {
            safe_printf_uart(&huart2, "[ERRO] Mutex tx_mutex não criado.\r\n");
            while (1);
        }
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  message_buffer_queue = osMessageQueueNew(60, sizeof(J1939_Message), NULL);
  if (message_buffer_queue == NULL) {
        safe_printf("Erro: Falha ao criar message_buffer_queue.\n");
        while (1);
  } else {
          safe_printf_uart(&huart2, "[INFO] message_buffer_queue criada com sucesso.\r\n");
      }

  /* creation of message_queue */
  message_queueHandle = osMessageQueueNew(200, sizeof(J1939_Message), &message_queue_attributes);
  if (message_queueHandle == NULL) {
        safe_printf("Erro: Falha ao criar message_queueHandle.\n");
        while (1);
    }
  /* creation of message_queue2 */
  message_queueHandle2 = osMessageQueueNew(40, sizeof(J1939_Message), &message_queue2_attributes);
  if (message_queueHandle2 == NULL) {
        safe_printf("Erro: Falha ao criar message_queueHandle2.\n");
        while (1);
    }

  message_print_queue = osMessageQueueNew(60, sizeof(char[128]), &message_print_queue_attributes);
  if (message_print_queue == NULL) {
       safe_printf("Erro: Falha ao criar message_print_queue.\n");
       while (1);
   }
  /*if (message_queueHandle == NULL || message_queueHandle2 == NULL || message_print_queue == NULL || message_buffer_queue == NULL) {
      safe_printf("Erro ao criar filas.\n");
  }*/

  /* Create the thread(s) */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of J1939Mensage */
  J1939MensageHandle = osThreadNew(StartDefaultTask, NULL, &J1939Mensage_attributes);

  /* creation of FilterJ1939 */
  FilterJ1939Handle = osThreadNew(StartTask02, NULL, &FilterJ1939_attributes);

  /* creation of DebugUART */
  DebugUARTHandle = osThreadNew(StartTask03, NULL, &DebugUART_attributes);


  ImprimeTaskHandle = osThreadNew(TaskImprime, NULL, &ImprimeTask_attributes);

  MonitorTaskHandle = osThreadNew(TaskMonitor, NULL, &MonitorTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : LED_GREEN_Pin */
  GPIO_InitStruct.Pin = LED_GREEN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(LED_GREEN_GPIO_Port, &GPIO_InitStruct);


  /*Configure GPIO pin : PA10 */
   GPIO_InitStruct.Pin = GPIO_PIN_10;
   GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
   GPIO_InitStruct.Pull = GPIO_NOPULL;
   GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
   HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

   /*Configure GPIO pin : PB5 */
   GPIO_InitStruct.Pin = GPIO_PIN_5;
   GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
   GPIO_InitStruct.Pull = GPIO_NOPULL;
   GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
   HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

   // USART2: PA2 (TX), PA3 (RX)
   GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
   GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
   GPIO_InitStruct.Alternate = GPIO_AF0_USART2; // USART2 (PA2/PA3)
   HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

   // USART1: PC4 (TX), PC5 (RX)
   GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5;
   GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
   GPIO_InitStruct.Alternate = GPIO_AF4_USART1; // USART1 (PC4/PC5)
   HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the J1939Mensage thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
    for (;;)
    {
        StartTaskGenerateMessages(NULL);
        osDelay(2);
    }
}
/* USER CODE BEGIN Header_StartTask02 *///

void StartTask02(void *argument) {
    J1939_Message received_msg;

    for (;;) {
        if (xQueueReceive(message_queueHandle, &received_msg, portMAX_DELAY) == pdPASS) {
            msgs_processadas++;
            filter_graph_messages(received_msg.id, received_msg.data, received_msg.dlc);
        }
        taskYIELD();
    }
}
/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the DebugUART thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
// Task para filtragem de mensagens
void StartTask03(void *argument) {
    J1939_Message received_msg;

    for (;;) {
        // Verifica o estado da segunda fila antes de receber
        UBaseType_t queue_space = uxQueueSpacesAvailable(message_queueHandle2);
        if (queue_space == 0) {
            safe_printf("ERRO: Fila secundária está cheia!\n");
        }

        // Recebe a mensagem da fila
        if (xQueueReceive(message_queueHandle2, &received_msg, portMAX_DELAY) != pdPASS) {
            safe_printf("ERRO: Falha ao receber mensagem da fila secundária.\n");
            continue;
        }

        // Imprime a mensagem filtrada
        print_filtered_message(received_msg);

        // Verifica o estado da fila após processamento
        queue_space = uxQueueSpacesAvailable(message_queueHandle2);
        if (queue_space == 0) {
            safe_printf("ERRO: Fila secundária está cheia após processamento!\n");
        }

        // Adiciona um delay pequeno para controlar a taxa de processamento
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
//////////////TASKIMPRIME
// ==== SLIP ====
#define SLIP_END     0xC0
#define SLIP_ESC     0xDB
#define SLIP_ESC_END 0xDC
#define SLIP_ESC_ESC 0xDD

static uint16_t crc16_ccitt_false(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; ++i) {
        crc ^= (uint16_t)data[i] << 8;
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static size_t slip_encode(const uint8_t* in, size_t in_len, uint8_t* out, size_t out_max) {
    size_t o = 0;
    for (size_t i = 0; i < in_len; ++i) {
        uint8_t c = in[i];
        if (c == SLIP_END) {
            if (o + 2 > out_max) return 0;
            out[o++] = SLIP_ESC; out[o++] = SLIP_ESC_END;
        } else if (c == SLIP_ESC) {
            if (o + 2 > out_max) return 0;
            out[o++] = SLIP_ESC; out[o++] = SLIP_ESC_ESC;
        } else {
            if (o + 1 > out_max) return 0;
            out[o++] = c;
        }
    }
    if (o + 1 > out_max) return 0;
    out[o++] = SLIP_END; // delimitador de fim de quadro
    return o;
}

void TaskImprime(void *argument) {
    J1939_Message received_msg;
    uint8_t raw[1 + 4 + 1 + 8 + 2];       // TYPE + ID + DLC + DATA + CRC
    uint8_t send_buffer[64];              // SLIP codificado
    LoraTX.uart_handler = &huart1;

    for (;;) {
        if (xQueueReceive(message_buffer_queue, &received_msg, pdMS_TO_TICKS(50)) == pdPASS) {
            size_t pos = 0;

            // TYPE
            raw[pos++] = 0x01;

            // CAN_ID big-endian
            raw[pos++] = (uint8_t)((received_msg.id >> 24) & 0xFF);
            raw[pos++] = (uint8_t)((received_msg.id >> 16) & 0xFF);
            raw[pos++] = (uint8_t)((received_msg.id >>  8) & 0xFF);
            raw[pos++] = (uint8_t)( received_msg.id        & 0xFF);

            // DLC
            uint8_t dlc = (received_msg.dlc <= 8) ? received_msg.dlc : 8;
            raw[pos++] = dlc;

            // DATA
            for (uint8_t i = 0; i < dlc; ++i) raw[pos++] = received_msg.data[i];

            // CRC16-CCITT (FALSE) sobre TYPE..DATA (big-endian na saída)
            uint16_t crc = crc16_ccitt_false(raw, pos);
            raw[pos++] = (uint8_t)((crc >> 8) & 0xFF); // Hi
            raw[pos++] = (uint8_t)( crc       & 0xFF); // Lo

            // SLIP encode
            size_t written = slip_encode(raw, pos, send_buffer, sizeof(send_buffer));
            if (written == 0) {
                safe_printf_uart(&huart2, "[WARN] SLIP encode overflow\n");
                continue;
            }

            if (osMutexAcquire(tx_mutex, pdMS_TO_TICKS(50)) == osOK) {
                E220_transmit_payload(&LoraTX, send_buffer, written);
                while (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_TC) == RESET) { }
                osMutexRelease(tx_mutex);
            } else {
                safe_printf_uart(&huart2, "[WARN] sem mutex TX\n");
            }

            // Com binário leve, você pode reduzir o delay
            vTaskDelay(pdMS_TO_TICKS(5));
        } else {
            osDelay(2);
        }
    }
}

///////////FIM TASKIMPRIME


void TaskMonitor(void *argument) {
    uint32_t prev_geradas = 0, prev_processadas = 0, prev_descartadas = 0;

    for (;;) {
        osDelay(pdMS_TO_TICKS(5000)); // a cada 5 segundos

        uint32_t g = msgs_geradas;
        uint32_t p = msgs_processadas;
        uint32_t d = msgs_descartadas;

        safe_printf("[MONITOR] Últimos 5s -> Geradas: %lu | Processadas: %lu | Descartadas: %lu\r\n",
                    g - prev_geradas,
                    p - prev_processadas,
                    d - prev_descartadas);

        prev_geradas = g;
        prev_processadas = p;
        prev_descartadas = d;
    }
}


/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM2 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM2) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
