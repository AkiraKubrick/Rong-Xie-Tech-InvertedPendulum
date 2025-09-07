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
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>


#include "OLED.h"
#include "LED.h"
#include "Key.h"
#include "RP.h"
#include "Motor.h"
#include "Encoder.h"
#include "AD.h"
#include "PID.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CENTER_ANGLE 2005
#define CENTER_RANGE 500

#define START_PWM 35
#define COUNT_DOWN_TIME 100
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t keynum;
uint8_t RunState;
uint16_t Angle;
int16_t Speed=0,Location=0;

PID_t AnglePID={
  .Target = CENTER_ANGLE,
  .Kp=0.2,
  .Ki=0.01,
  .Kd=1.0,

  .OutMax = 100,
  .OutMin=  -100,
};

PID_t LocationPID={
  .Target = 0,
  .Kp=0.4,
  .Ki=0.01,
  .Kd=4.0,

  .OutMax = 100,
  .OutMin=  -100,
};

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {

  static uint16_t count1=0, count2=0,countdown=COUNT_DOWN_TIME,case1_count=0;
  static uint16_t Angle0,Angle1,Angle2;

  if (htim==&htim1) {
    Key_Tick();
    Angle=AD_GetValue();
    Speed=Encoder_Get();
    Location+=Speed;

    switch (RunState) {
      case 0: {
        Motor_SetPWM(0);
        break;
      }
      case 1: {
        case1_count=(case1_count+1)%40;
        if (case1_count==0) {
          Angle2=Angle1;
          Angle1=Angle0;
          Angle0=Angle;

          if (Angle0>CENTER_ANGLE+CENTER_RANGE &&
            Angle1>CENTER_ANGLE+CENTER_RANGE &&
            Angle2>CENTER_ANGLE+CENTER_RANGE &&
            Angle0>Angle1 && Angle2>Angle1) {
            RunState=21;
          }
          if (Angle0<CENTER_ANGLE-CENTER_RANGE &&
            Angle1<CENTER_ANGLE-CENTER_RANGE &&
            Angle2<CENTER_ANGLE-CENTER_RANGE &&
            Angle0<Angle1 && Angle2<Angle1) {
            RunState=31;
          }
          if (Angle0>CENTER_ANGLE-CENTER_RANGE && Angle0<CENTER_ANGLE+CENTER_RANGE
            && Angle1>CENTER_ANGLE-CENTER_RANGE && Angle1<CENTER_ANGLE+CENTER_RANGE) {
            RunState=4;
            Location=0;
          }

        }
        break;
      }
      case 21: {
        Motor_SetPWM(START_PWM);
        RunState=22;
        break;
      }
      case 22: {
        if (--countdown==0) {
          countdown=COUNT_DOWN_TIME;
          RunState=23;
        }
        break;
      }
      case 23:{
        Motor_SetPWM(-START_PWM);
        RunState=24;
        break;
      }
      case 24:{
        if (--countdown==0) {
          Motor_SetPWM(0);
          countdown=COUNT_DOWN_TIME;
          RunState=1;
        }
        break;
      }
      case 31:{
        Motor_SetPWM(-START_PWM);
        RunState=32;
        break;
      }
      case 32:{
        if (--countdown==0) {
          countdown=COUNT_DOWN_TIME;
          RunState=33;
        }
        break;
      }
      case 33:{
        Motor_SetPWM(START_PWM);
        RunState=34;
        break;
      }
      case 34:{
        if (--countdown==0) {
          Motor_SetPWM(0);
          countdown=COUNT_DOWN_TIME;
          RunState=1;
        }
        break;
      }
      case 4: {
        if (Angle>CENTER_ANGLE+CENTER_RANGE || Angle<CENTER_ANGLE-CENTER_RANGE) {
          RunState=0;
        }
        count1=(count1+1)%5;
        if (count1==0) {
          AnglePID.Actual=Angle;
          PID_Update(&AnglePID);
          Motor_SetPWM(AnglePID.Out);
        }
        count2=(count2+1)%50;
        if (count2==0) {
          LocationPID.Actual=Location;
          PID_Update(&LocationPID);
          AnglePID.Target=CENTER_ANGLE-LocationPID.Out;
        }
        break;
      }
    }
  }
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
  MX_TIM1_Init();
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  OLED_Init();
  LED_Init();
  RP_Init();
  Key_Init();
  Motor_Init();
  Encoder_Init();
  AD_Init();

  HAL_TIM_Base_Start_IT(&htim1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    keynum=Key_GetNum();
    switch (keynum) {
      case 1:
        if (RunState==0) {
          RunState=21;
        }else{RunState=0;}
        break;
      case 2:
        LocationPID.Target+=204;
        if (LocationPID.Target>2040) {LocationPID.Target=2040;};
        break;
      case 3:
        LocationPID.Target-=204;
        if (LocationPID.Target<-2040) {LocationPID.Target=-2040;};
        break;
    }


    if (RunState){LED_ON();}
    else{LED_OFF();}

    LocationPID.Kp=RP_GetValue(1)/4095.0*1;
    LocationPID.Ki=RP_GetValue(2)/4095.0*0.1;
    LocationPID.Kd=RP_GetValue(3)/4095.0*9;

    OLED_Printf(42,0,OLED_6X8,"%02d",RunState);

    OLED_Printf(0,0,OLED_6X8,"Angle");
    OLED_Printf(0,12,OLED_6X8,"Kp:%05.3f",AnglePID.Kp);
    OLED_Printf(0,20,OLED_6X8,"Ki:%05.3f",AnglePID.Ki);
    OLED_Printf(0,28,OLED_6X8,"Kd:%05.3f",AnglePID.Kd);
    OLED_Printf(0,40,OLED_6X8,"Tar:%04.0f",AnglePID.Target);
    OLED_Printf(0,48,OLED_6X8,"Act:%04d",Angle);
    OLED_Printf(0,56,OLED_6X8,"Out:%+04.0f",AnglePID.Out);

    OLED_Printf(64,0,OLED_6X8,"Location");
    OLED_Printf(64,12,OLED_6X8,"Kp:%05.3f",LocationPID.Kp);
    OLED_Printf(64,20,OLED_6X8,"Ki:%05.3f",LocationPID.Ki);
    OLED_Printf(64,28,OLED_6X8,"Kd:%05.3f",LocationPID.Kd);
    OLED_Printf(64,40,OLED_6X8,"Tar:%+05.0f",LocationPID.Target);
    OLED_Printf(64,48,OLED_6X8,"Act:%+05d",Location);
    OLED_Printf(64,56,OLED_6X8,"Out:%+04.0f",LocationPID.Out);
    OLED_Update();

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
