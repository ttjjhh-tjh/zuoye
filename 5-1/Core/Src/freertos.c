/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include"tim.h"
#include"adc.h"
#include"usart.h"
#include"CRCs.h"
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
/* USER CODE BEGIN Variables */
volatile uint8_t  g_mode      = 0; 
volatile uint16_t g_potAngle  = 90; 
volatile uint16_t g_upperAngle= 90; 
extern uint8_t rxByte;
/* USER CODE END Variables */
/* Definitions for ServoTask */
osThreadId_t ServoTaskHandle;
const osThreadAttr_t ServoTask_attributes = {
  .name = "ServoTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for InputTask */
osThreadId_t InputTaskHandle;
const osThreadAttr_t InputTask_attributes = {
  .name = "InputTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for CommTask */
osThreadId_t CommTaskHandle;
const osThreadAttr_t CommTask_attributes = {
  .name = "CommTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for LedTask */
osThreadId_t LedTaskHandle;
const osThreadAttr_t LedTask_attributes = {
  .name = "LedTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for uartQueue */
osMessageQueueId_t uartQueueHandle;
const osMessageQueueAttr_t uartQueue_attributes = {
  .name = "uartQueue"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartServoTask(void *argument);
void StartInputTask(void *argument);
void StartCommTask(void *argument);
void StartLedTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of uartQueue */
  uartQueueHandle = osMessageQueueNew (32, 1, &uartQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of ServoTask */
  ServoTaskHandle = osThreadNew(StartServoTask, NULL, &ServoTask_attributes);

  /* creation of InputTask */
  InputTaskHandle = osThreadNew(StartInputTask, NULL, &InputTask_attributes);

  /* creation of CommTask */
  CommTaskHandle = osThreadNew(StartCommTask, NULL, &CommTask_attributes);

  /* creation of LedTask */
  LedTaskHandle = osThreadNew(StartLedTask, NULL, &LedTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartServoTask */
/**
  * @brief  Function implementing the ServoTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartServoTask */
void StartServoTask(void *argument)
{
  /* USER CODE BEGIN StartServoTask */
  TickType_t last=xTaskGetTickCount();
  uint16_t angle,ccr;
  
  HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_1);
  /* Infinite loop */
  for(;;)
  {
    if(g_mode==0)
    {
      angle=90;
    }
    else if(g_mode==1)
    {
      angle=g_potAngle;
    }
    else
    {
      angle=g_upperAngle;
    }

    ccr=500+angle*2000/180;
    __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,ccr);

    vTaskDelayUntil(&last,20);
  }
  /* USER CODE END StartServoTask */
}

/* USER CODE BEGIN Header_StartInputTask */
/**
* @brief Function implementing the InputTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartInputTask */
void StartInputTask(void *argument)
{
  /* USER CODE BEGIN StartInputTask */
  TickType_t last=xTaskGetTickCount();
  uint8_t keyCnt=0;
  uint8_t keyReady=1;
  /* Infinite loop */
  for(;;)
  {
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1,10);
    uint16_t adc=HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    g_potAngle=(uint16_t)(adc*180/4095);

    if(HAL_GPIO_ReadPin(GPIOA,KEY_Pin)==GPIO_PIN_RESET)
    {
      if(keyCnt<4)
      {
        keyCnt++;
      }
    }
    else
    {
      keyCnt=0;
      keyReady=1;
    }
    if((keyCnt>=4) && keyReady)
    {
      keyReady=0;
      if(g_mode==0)
      {
        g_mode=1;
      }
      else if(g_mode==1)
      {
        g_mode=2;
      }
      else
      {
        g_mode=0;
      }
    }
    vTaskDelayUntil(&last, 5);
  }
  /* USER CODE END StartInputTask */
}

/* USER CODE BEGIN Header_StartCommTask */
/**
* @brief Function implementing the CommTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartCommTask */
void StartCommTask(void *argument)
{
  /* USER CODE BEGIN StartCommTask */
  HAL_UART_Receive_IT(&huart1, &rxByte, 1);

  uint8_t frame[3];
  uint8_t idx=0;
  uint8_t b;
  /* Infinite loop */
  for(;;)
  {
    if(osMessageQueueGet(uartQueueHandle,&b,NULL,osWaitForever)!=osOK)
    {
      continue;
    }
    if(idx==0)
    {
      if(b==0xA5)
      {
        frame[0]=b;
        idx=1;
      }
    }
    else if(idx==1)
    {
      frame[1]=b;
      idx=2;
    }
    else 
    {
      frame[2]=b;
      idx=0;
      if(CRC08_Verify(frame,3)==1)
      {
        if(frame[1]>180)
        {
          g_upperAngle=180;
        }
        else
        {
          g_upperAngle=frame[1];
        }
        HAL_UART_Transmit(&huart1,frame,3,100);
      }
    } 

    
  }
  /* USER CODE END StartCommTask */
}

/* USER CODE BEGIN Header_StartLedTask */
/**
* @brief Function implementing the LedTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartLedTask */
void StartLedTask(void *argument)
{
  /* USER CODE BEGIN StartLedTask */
  uint8_t lastMode=255;
  TickType_t lastToggle=xTaskGetTickCount();
  /* Infinite loop */
  for(;;)
  {
    if(g_mode!=lastMode)
    {
      lastMode=g_mode;
      lastToggle=xTaskGetTickCount();
    }
    if(g_mode==1)
    {
      HAL_GPIO_WritePin(GPIOA,LED_Pin,GPIO_PIN_SET);
    }
    else
    {
      uint32_t toggleMs=(g_mode==0)?500:100;
      if((xTaskGetTickCount()-lastToggle)>=toggleMs)
      {
        lastToggle=xTaskGetTickCount();
        HAL_GPIO_TogglePin(GPIOA,LED_Pin);
      }
    }
    vTaskDelay(10);
  }
  /* USER CODE END StartLedTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

