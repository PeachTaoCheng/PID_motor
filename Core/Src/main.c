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
#include "adc.h"
#include "tim.h"
#include "gpio.h"
#include "usart.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "OLED.h"
#include "RP.h"
#include "motor.h"
#include "pid.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
PID_Struct pid_motor;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
volatile uint32_t System_Timer;
volatile uint32_t last_timer_update = 0;
volatile uint32_t last_timer_oled = 0;
volatile int16_t Encoder_Value;

#define KP_MAX 2.5f
#define KI_MAX 1.05f
#define KD_MAX 1.0f
#define TARGET_MAX 40.0f

#define TARGET_ANGLE_MAX 408    //转一周408个边沿
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  MX_ADC2_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Encoder_Start(&htim3 , TIM_CHANNEL_ALL);
  OLED_Init();
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  PID_Init(&pid_motor, 0.5f, 0.05f, 0.0f, 100.0f);
  pid_set_target(&pid_motor, 35.0f);
  

  OLED_Printf(0, 0, OLED_6X8, "kp=");
  OLED_Printf(0, 8, OLED_6X8, "ki=");
  OLED_Printf(0, 16, OLED_6X8, "kd=");
  // 【修复 2】把定时器中断开启放在最后，确保PID参数已经被正确初始化
  HAL_TIM_Base_Start_IT(&htim4);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    float kp, ki, kd, Target;         //用于更新并用于显示
    // 【修复 1 & 3】移除高频 set_target，并将屏幕刷新率降到 100ms
    if(System_Timer - last_timer_update >= 10)
    {
      last_timer_update = System_Timer;
      kp = (int)((RP_GetValue(2) / 4095.0f * KP_MAX) * 100) / 100.0f;
      ki = (int)((RP_GetValue(3) / 4095.0f * KI_MAX) * 100) / 100.0f;
      kd = (int)((RP_GetValue(4) / 4095.0f * KD_MAX) * 1000) / 1000.0f;
      // Target = (RP_GetValue(1) / 4095.0f * TARGET_MAX);
      Target = ((RP_GetValue(1) / 4095.0f * (2*TARGET_ANGLE_MAX)) - TARGET_ANGLE_MAX);
      pid_update(&pid_motor, kp, ki, kd);
      pid_set_target(&pid_motor, Target);
    }
    
    if(System_Timer - last_timer_oled >= 50)
    {
      last_timer_oled = System_Timer;
      int16_t Actual = (int16_t)pid_motor.actual;
      int16_t Target = (int16_t)pid_motor.target; 
      int8_t Output = (int8_t)pid_motor.output;

      char usart_buffer[100];
      sprintf(usart_buffer, "%d,%d,%d\r\n",Target, Actual, Output);
      HAL_UART_Transmit(&huart1, (uint8_t*)usart_buffer, strlen(usart_buffer), HAL_MAX_DELAY);

      OLED_ShowFloatNum(18, 0, kp, 1, 3, OLED_6X8);
      OLED_ShowFloatNum(18, 8, ki, 1, 3, OLED_6X8);
      OLED_ShowFloatNum(18, 16, kd, 1, 3, OLED_6X8);
      
      OLED_Printf(0, 24, OLED_6X8, "Target=%d", (int)Target);
      OLED_Printf(0, 32, OLED_6X8, "Actual=%d", Actual);
      OLED_Update();
      
      
    }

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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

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
#ifdef USE_FULL_ASSERT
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
