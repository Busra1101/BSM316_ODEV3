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
#include "tim.h"
#include "gpio.h"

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

/* USER CODE BEGIN PV */
volatile uint16_t blink_count = 4;

volatile uint8_t led_is_on = 0;
volatile uint8_t completed_blinks = 0;
volatile uint8_t wait_seconds = 0;

uint8_t button_previous = 1;
uint32_t last_button_check_time = 0;

uint32_t startup_tick = 0;
uint8_t startup_button_active = 0;
uint8_t startup_reset_done = 0;

#define FLASH_BLINK_COUNT_ADDRESS  0x0800FC00
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void Load_Blink_Count_From_Flash(void);
void Save_Blink_Count_To_Flash(uint16_t value);
void Factory_Reset(void);
void Process_Button(void);
void Turn_LED_On(void);
void Turn_LED_Off(void);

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

Load_Blink_Count_From_Flash();

startup_tick = HAL_GetTick();

if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)
{
  startup_button_active = 1;
  button_previous = 0;
}
else
{
  startup_button_active = 0;
  button_previous = 1;
}

HAL_TIM_Base_Start_IT(&htim2);
Turn_LED_Off();
HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    Process_Button();
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);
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

/* USER CODE BEGIN 4 */
void Turn_LED_On(void)
{
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
  led_is_on = 1;
}

void Turn_LED_Off(void)
{
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
  led_is_on = 0;
}

void Load_Blink_Count_From_Flash(void)
{
  uint16_t stored_value = *(uint16_t*)FLASH_BLINK_COUNT_ADDRESS;

  if (stored_value >= 4 && stored_value <= 7)
  {
    blink_count = stored_value;
  }
  else
  {
    blink_count = 4;
    Save_Blink_Count_To_Flash(blink_count);
  }
}

void Save_Blink_Count_To_Flash(uint16_t value)
{
  HAL_FLASH_Unlock();

  FLASH_EraseInitTypeDef erase_config;
  uint32_t page_error = 0;

  erase_config.TypeErase = FLASH_TYPEERASE_PAGES;
  erase_config.PageAddress = FLASH_BLINK_COUNT_ADDRESS;
  erase_config.NbPages = 1;

  HAL_FLASHEx_Erase(&erase_config, &page_error);
  HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, FLASH_BLINK_COUNT_ADDRESS, value);

  HAL_FLASH_Lock();
}

void Factory_Reset(void)
{
  blink_count = 4;
  Save_Blink_Count_To_Flash(blink_count);

  completed_blinks = 0;
  wait_seconds = 0;

  Turn_LED_Off();
}

void Process_Button(void)
{
  uint32_t now = HAL_GetTick();

  if (now - last_button_check_time < 50)
  {
    return;
  }

  last_button_check_time = now;

  uint8_t button_current = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);

  /*
    PA0 Pull-up:
    Basılmadı = 1
    Basıldı   = 0
  */

  if (startup_button_active == 1 && startup_reset_done == 0)
  {
    if (button_current == 0)
    {
      if (now - startup_tick >= 3000)
      {
        Factory_Reset();
        startup_reset_done = 1;
      }
    }
    else
    {
      startup_button_active = 0;
    }

    button_previous = button_current;
    return;
  }

  if (button_previous == 1 && button_current == 0)
  {
    if (blink_count < 7)
    {
      blink_count++;
    }
    else
    {
      blink_count = 4;
    }

    Save_Blink_Count_To_Flash(blink_count);

    completed_blinks = 0;
    wait_seconds = 0;
    Turn_LED_Off();
  }

  button_previous = button_current;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2)
  {
    if (completed_blinks < blink_count)
    {
      if (led_is_on == 0)
      {
        Turn_LED_On();
      }
      else
      {
        Turn_LED_Off();
        completed_blinks++;
      }
    }
    else
    {
      Turn_LED_Off();
      wait_seconds++;

      if (wait_seconds >= 4)
      {
        wait_seconds = 0;
        completed_blinks = 0;
      }
    }

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);
  }
}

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
