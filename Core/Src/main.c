/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE BEGIN PTD */
typedef struct {
    float temperature;   // In Celsius
    float vibrationRMS;  // In g (acceleration)
    float current;       // In Amperes
} MachineData;

typedef enum {
  STATE_NORMAL = 0,
  STATE_WARNING,
  STATE_FAULT
} HealthState_t;

typedef struct {
  float temperature;
  float vibrationRMS;
  HealthState_t state;
  char warningMsg[32];
} DisplayStatus_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart2;

/* Definitions for Vsensor_task */
osThreadId_t Vsensor_taskHandle;
const osThreadAttr_t Vsensor_task_attributes = {
  .name = "Vsensor_task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for Vanalyticstask */
osThreadId_t VanalyticstaskHandle;
const osThreadAttr_t Vanalyticstask_attributes = {
  .name = "Vanalyticstask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for Vdisplaytask */
osThreadId_t VdisplaytaskHandle;
const osThreadAttr_t Vdisplaytask_attributes = {
  .name = "Vdisplaytask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* USER CODE BEGIN PV */
/* USER CODE BEGIN PV */
MachineData fakeData = {0};
osMessageQueueId_t machineDataQueueHandle;
static DisplayStatus_t gDisplayStatus = {
  .temperature = 0.0f,
  .vibrationRMS = 0.0f,
  .state = STATE_NORMAL,
  .warningMsg = "NORMAL"
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART2_UART_Init(void);
void Startsensortask(void *argument);
void Startanalyticstask(void *argument);
void Startdisplaytask(void *argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* USER CODE BEGIN 0 */
#define AHT10_ADDR_7BIT   0x38
#define AHT10_ADDR_HAL    (AHT10_ADDR_7BIT << 1)

static HAL_StatusTypeDef AHT10_Init_And_Read(float *temp_c) {
  uint8_t init_cmd[3] = {0xE1, 0x08, 0x00};
  uint8_t meas_cmd[3] = {0xAC, 0x33, 0x00};
  uint8_t rx[6] = {0};

  if (HAL_I2C_Master_Transmit(&hi2c1, AHT10_ADDR_HAL, init_cmd, 3, 100) != HAL_OK) {
    return HAL_ERROR;
  }
  osDelay(20);

  if (HAL_I2C_Master_Transmit(&hi2c1, AHT10_ADDR_HAL, meas_cmd, 3, 100) != HAL_OK) {
    return HAL_ERROR;
  }
  osDelay(80);

  if (HAL_I2C_Master_Receive(&hi2c1, AHT10_ADDR_HAL, rx, 6, 100) != HAL_OK) {
    return HAL_ERROR;
  }

  uint32_t raw_temp = (((uint32_t)rx[3] & 0x0F) << 16) |
                      ((uint32_t)rx[4] << 8) |
                      ((uint32_t)rx[5]);
  *temp_c = (((float)raw_temp / 1048576.0f) * 200.0f) - 50.0f;
  return HAL_OK;
}
/* USER CODE END 0 */

/* USER CODE BEGIN 0 */
static void Display_SendLine(const char *msg)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)msg, (uint16_t)strlen(msg),  100);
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
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  machineDataQueueHandle = osMessageQueueNew(5, sizeof(MachineData), NULL);
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of Vsensor_task */
  Vsensor_taskHandle = osThreadNew(Startsensortask, NULL, &Vsensor_task_attributes);

  /* creation of Vanalyticstask */
  VanalyticstaskHandle = osThreadNew(Startanalyticstask, NULL, &Vanalyticstask_attributes);

  /* creation of Vdisplaytask */
  VdisplaytaskHandle = osThreadNew(Startdisplaytask, NULL, &Vdisplaytask_attributes);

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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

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
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_Startsensortask */
/**
  * @brief  Function implementing the Vsensor_task thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_Startsensortask */
/* USER CODE BEGIN PFP */
static HAL_StatusTypeDef AHT10_Init_And_Read(float *temp_c);
/* USER CODE END PFP */

void Startsensortask(void *argument)
{
  /* USER CODE BEGIN 5 */
	//static MachineData fakeData = {0};
	//static HAL_StatusTypeDef ahtStatus = HAL_ERROR;
	//MPU6050_Init();
  /* Infinite loop */
  for(;;)
  {
	  // Inside Startsensortask before pushing to machineDataQueueHandle:
	  float liveTemp = 0.0f;
	      if(AHT10_Init_And_Read(&liveTemp) == HAL_OK) {
	        fakeData.temperature = liveTemp;
	      }

	      GPIO_PinState vibState = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);
	      fakeData.vibrationRMS = (vibState == GPIO_PIN_SET) ? 1.0f : 0.0f;

	      osMessageQueuePut(machineDataQueueHandle, &fakeData, 0U, 0U);
	      osDelay(500);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_Startanalyticstask */
/**
* @brief Function implementing the Vanalyticstask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Startanalyticstask */
void Startanalyticstask(void *argument)
{
  /* USER CODE BEGIN Startanalyticstask */
  MachineData rxData = {0};
  uint8_t vibCount = 0;

  for(;;)
  {
    if (osMessageQueueGet(machineDataQueueHandle, &rxData, NULL, osWaitForever) == osOK)
    {
      if (rxData.vibrationRMS > 0.5f) {
        if (vibCount < 255U) vibCount++;
      } else {
        vibCount = 0U;
      }

      uint8_t tempFault = (rxData.temperature >= 35.0f) ? 1U : 0U;
      uint8_t vibFault  = (vibCount >= 4U) ? 1U : 0U;

      uint8_t tempWarn  = (!tempFault && rxData.temperature >= 30.0f) ? 1U : 0U;
      uint8_t vibWarn   = (!vibFault && vibCount >= 1U) ? 1U : 0U;


      const char *tempTag = tempFault ? "FAULT:TEMP" : (tempWarn ? "WARN:TEMP" : NULL);
      const char *vibTag  = vibFault  ? "FAULT:VIB"  : (vibWarn  ? "WARN:VIB"  : NULL);

      if (tempFault || vibFault) {
        gDisplayStatus.state = STATE_FAULT;
      } else if (tempWarn || vibWarn) {
        gDisplayStatus.state = STATE_WARNING;
      } else {
        gDisplayStatus.state = STATE_NORMAL;
      }

      if (tempTag && vibTag) {
        snprintf(gDisplayStatus.warningMsg, sizeof(gDisplayStatus.warningMsg),
                 "%s + %s", tempTag, vibTag);
      } else if (tempTag) {
        snprintf(gDisplayStatus.warningMsg, sizeof(gDisplayStatus.warningMsg),
                 "%s", tempTag);
      } else if (vibTag) {
        snprintf(gDisplayStatus.warningMsg, sizeof(gDisplayStatus.warningMsg),
                 "%s", vibTag);
      } else {
        snprintf(gDisplayStatus.warningMsg, sizeof(gDisplayStatus.warningMsg),
                 "NORMAL");
      }

      gDisplayStatus.temperature = rxData.temperature;
      gDisplayStatus.vibrationRMS = rxData.vibrationRMS;
    }
  }
  /* USER CODE END Startanalyticstask */
}

/* USER CODE BEGIN Header_Startdisplaytask */
/**
* @brief Function implementing the Vdisplaytask thread.
* @param argument: Not used
* @retval None
*/
/* Example using PA1 as BUZZER_Pin on GPIOA (replace with your CubeMX pin if different) */


/* USER CODE END Header_Startdisplaytask */
#define BUZZER_GPIO_Port GPIOA
#define BUZZER_Pin       GPIO_PIN_1

static void Buzzer_Set(GPIO_PinState state)
{
  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, state);
}
void Startdisplaytask(void *argument)
{
  /* USER CODE BEGIN Startdisplaytask */
  char lineBuf[128];
  uint8_t warnToggle = 0U;

  for(;;)
  {
    float tempVal = gDisplayStatus.temperature;
    int tempWhole = (int)tempVal;
    int tempFrac  = (int)((tempVal - (float)tempWhole) * 100.0f);
    if (tempFrac < 0) tempFrac = -tempFrac;

    int vibVal = (int)gDisplayStatus.vibrationRMS;

    if (gDisplayStatus.state == STATE_FAULT) {
      Buzzer_Set(GPIO_PIN_SET);
      warnToggle = 0U;
    } else if (gDisplayStatus.state == STATE_WARNING) {
      warnToggle ^= 1U;
      Buzzer_Set(warnToggle ? GPIO_PIN_SET : GPIO_PIN_RESET);
    } else {
      warnToggle = 0U;
      Buzzer_Set(GPIO_PIN_RESET);
    }

    snprintf(lineBuf, sizeof(lineBuf),
             "Temp: %d.%02d C | Vib: %d | State: %d | Msg: %s\r\n",
             tempWhole, tempFrac, vibVal, (int)gDisplayStatus.state,
             gDisplayStatus.warningMsg);

    Display_SendLine(lineBuf);
    osDelay(1000);
  }
  /* USER CODE END Startdisplaytask */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1)
  {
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
