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
#include "stm32f1xx_hal_gpio.h"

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
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

#define STEP_ENA_Pin STEPPER_IN2_Pin
#define STEP_ENA_GPIO_Port STEPPER_IN2_GPIO_Port
#define STEP_DIR_Pin STEPPER_IN3_Pin
#define STEP_DIR_GPIO_Port STEPPER_IN3_GPIO_Port
#define STEP_PUL_Pin STEPPER_IN4_Pin
#define STEP_PUL_GPIO_Port STEPPER_IN4_GPIO_Port

/* User knobs */
static const uint32_t user_microstep = 2U;
static const uint32_t user_pressure_beat_bpm = 60U;
static const uint32_t user_pressure_systole_percent = 50U;
static const uint32_t user_pressure_stroke_um = 2500U;

/* Fixed/safe internals */
static const uint32_t motor_full_steps_per_rev = 200U;
static const uint32_t step_pulse_high_us = 10U;
static const uint32_t step_dir_setup_us = 30U;
static const uint32_t screw_lead_um_per_rev = 1000U;
static const uint32_t motor_to_screw_rev_num = 1U;
static const uint32_t motor_to_screw_rev_den = 1U;
static const uint32_t step_rate_max_sps = 2200U;
static uint8_t step_enable_active_high = 1U;
static uint8_t step_dir_forward_low = 1U;
static uint8_t step_pulse_active_low = 1U;
static uint32_t heartbeat_last_toggle_ms = 0U;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

static void Stepper_Enable(uint8_t enable);
static void Stepper_SetDirection(uint8_t forward);
static void Stepper_Pulse(uint32_t steps, uint32_t pulse_low_us);
static void Stepper_PulseRamped(uint32_t steps, uint32_t pulse_low_us_cruise);
static void Stepper_RunPressureCycle(void);
static uint32_t Stepper_CalcPulseLowUs(uint32_t phase_duration_us, uint32_t steps);
static uint32_t Stepper_CalcMaxStepsForPhase(uint32_t phase_duration_us, uint32_t max_rate_sps);
static uint32_t Stepper_CalcMinPhaseUs(uint32_t steps, uint32_t max_rate_sps);
static void Stepper_DwtInit(void);
static void Stepper_DelayUs(uint32_t delay_us);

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
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  Stepper_DwtInit();
  Stepper_Enable(1U);
  heartbeat_last_toggle_ms = HAL_GetTick();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    Stepper_Enable(1U);
    Stepper_RunPressureCycle();

    HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
    heartbeat_last_toggle_ms = HAL_GetTick();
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
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, STEPPER_EN1_Pin|STEPPER_EN2_Pin|STEPPER_IN1_Pin|STEPPER_IN2_Pin
                          |STEPPER_IN3_Pin|STEPPER_IN4_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : STEPPER_EN1_Pin STEPPER_EN2_Pin STEPPER_IN1_Pin STEPPER_IN2_Pin
                           STEPPER_IN3_Pin STEPPER_IN4_Pin */
  GPIO_InitStruct.Pin = STEPPER_EN1_Pin|STEPPER_EN2_Pin|STEPPER_IN1_Pin|STEPPER_IN2_Pin
                        |STEPPER_IN3_Pin|STEPPER_IN4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  HAL_GPIO_WritePin(STEP_ENA_GPIO_Port, STEP_ENA_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(STEP_PUL_GPIO_Port, STEP_PUL_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(STEP_DIR_GPIO_Port, STEP_DIR_Pin, GPIO_PIN_RESET);

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

static void Stepper_Enable(uint8_t enable)
{
  GPIO_PinState en_state;

  if (enable != 0U)
  {
    en_state = (step_enable_active_high != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
  }
  else
  {
    en_state = (step_enable_active_high != 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET;
  }

  HAL_GPIO_WritePin(STEP_ENA_GPIO_Port, STEP_ENA_Pin, en_state);
}

static void Stepper_SetDirection(uint8_t forward)
{
  GPIO_PinState dir_state;

  if (forward != 0U)
  {
    dir_state = (step_dir_forward_low != 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET;
  }
  else
  {
    dir_state = (step_dir_forward_low != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
  }

  HAL_GPIO_WritePin(STEP_DIR_GPIO_Port, STEP_DIR_Pin, dir_state);
}

static void Stepper_Pulse(uint32_t steps, uint32_t pulse_low_us)
{
  for (uint32_t index = 0U; index < steps; index++)
  {
    HAL_GPIO_WritePin(STEP_PUL_GPIO_Port, STEP_PUL_Pin, (step_pulse_active_low != 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    Stepper_DelayUs(step_pulse_high_us);
    HAL_GPIO_WritePin(STEP_PUL_GPIO_Port, STEP_PUL_Pin, (step_pulse_active_low != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    Stepper_DelayUs(pulse_low_us);
  }
}

static void Stepper_PulseRamped(uint32_t steps, uint32_t pulse_low_us_cruise)
{
  uint32_t ramp_steps;
  uint32_t pulse_low_us_start;

  if (steps < 12U)
  {
    Stepper_Pulse(steps, pulse_low_us_cruise);
    return;
  }

  ramp_steps = steps / 5U;
  if (ramp_steps < 6U)
  {
    ramp_steps = 6U;
  }
  if ((2U * ramp_steps) >= steps)
  {
    ramp_steps = steps / 3U;
  }

  pulse_low_us_start = pulse_low_us_cruise + 280U;

  for (uint32_t index = 0U; index < steps; index++)
  {
    uint32_t pulse_low_us = pulse_low_us_cruise;

    if (index < ramp_steps)
    {
      pulse_low_us = pulse_low_us_start - ((index * (pulse_low_us_start - pulse_low_us_cruise)) / ramp_steps);
    }
    else if (index >= (steps - ramp_steps))
    {
      uint32_t tail_index = index - (steps - ramp_steps);
      pulse_low_us = pulse_low_us_cruise + ((tail_index * (pulse_low_us_start - pulse_low_us_cruise)) / ramp_steps);
    }

    HAL_GPIO_WritePin(STEP_PUL_GPIO_Port, STEP_PUL_Pin, (step_pulse_active_low != 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    Stepper_DelayUs(step_pulse_high_us);
    HAL_GPIO_WritePin(STEP_PUL_GPIO_Port, STEP_PUL_Pin, (step_pulse_active_low != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    Stepper_DelayUs(pulse_low_us);
  }
}

static uint32_t Stepper_CalcPulseLowUs(uint32_t phase_duration_us, uint32_t steps)
{
  uint32_t step_slot_us;

  if (steps == 0U)
  {
    return 200U;
  }

  step_slot_us = phase_duration_us / steps;
  if (step_slot_us <= (step_pulse_high_us + 4U))
  {
    return 4U;
  }

  return step_slot_us - step_pulse_high_us;
}

static uint32_t Stepper_CalcMinPhaseUs(uint32_t steps, uint32_t max_rate_sps)
{
  uint32_t min_phase_us;

  if (max_rate_sps == 0U)
  {
    return 1000000U;
  }

  min_phase_us = (uint32_t)((((uint64_t)steps * 1000000ULL) + (max_rate_sps - 1U)) / max_rate_sps);
  if (min_phase_us == 0U)
  {
    min_phase_us = 1U;
  }

  return min_phase_us;
}

static uint32_t Stepper_CalcMaxStepsForPhase(uint32_t phase_duration_us, uint32_t max_rate_sps)
{
  uint32_t max_steps;

  if (max_rate_sps == 0U)
  {
    return 1U;
  }

  max_steps = (uint32_t)(((uint64_t)phase_duration_us * max_rate_sps) / 1000000U);
  if (max_steps == 0U)
  {
    max_steps = 1U;
  }

  return max_steps;
}

static void Stepper_RunPressureCycle(void)
{
  uint32_t microsteps_per_motor_rev = motor_full_steps_per_rev * user_microstep;
  uint32_t motor_microsteps_per_screw_rev;
  uint32_t requested_stroke_steps;
  uint32_t stroke_steps;
  uint32_t beat_period_us;
  uint32_t systole_percent;
  uint32_t systole_us;
  uint32_t diastole_us;
  uint32_t max_systole_steps;
  uint32_t max_diastole_steps;
  uint32_t min_systole_us;
  uint32_t min_diastole_us;
  uint32_t systole_low_us;
  uint32_t diastole_low_us;

  if (motor_to_screw_rev_den == 0U)
  {
    return;
  }

  if (user_pressure_beat_bpm == 0U)
  {
    return;
  }

  beat_period_us = 60000000U / user_pressure_beat_bpm;

  systole_percent = user_pressure_systole_percent;
  if (systole_percent < 20U)
  {
    systole_percent = 20U;
  }
  if (systole_percent > 80U)
  {
    systole_percent = 80U;
  }

  systole_us = (beat_period_us * systole_percent) / 100U;
  diastole_us = beat_period_us - systole_us;

  motor_microsteps_per_screw_rev = (uint32_t)(((uint64_t)microsteps_per_motor_rev * motor_to_screw_rev_num) / motor_to_screw_rev_den);
  if (motor_microsteps_per_screw_rev == 0U)
  {
    motor_microsteps_per_screw_rev = 1U;
  }

  requested_stroke_steps = (uint32_t)((((uint64_t)user_pressure_stroke_um * motor_microsteps_per_screw_rev) + (screw_lead_um_per_rev / 2U)) / screw_lead_um_per_rev);

  if (requested_stroke_steps == 0U)
  {
    requested_stroke_steps = 1U;
  }

  max_systole_steps = Stepper_CalcMaxStepsForPhase(systole_us, step_rate_max_sps);
  max_diastole_steps = Stepper_CalcMaxStepsForPhase(diastole_us, step_rate_max_sps);

  stroke_steps = requested_stroke_steps;
  if (stroke_steps > max_systole_steps)
  {
    stroke_steps = max_systole_steps;
  }
  if (stroke_steps > max_diastole_steps)
  {
    stroke_steps = max_diastole_steps;
  }

  min_systole_us = Stepper_CalcMinPhaseUs(stroke_steps, step_rate_max_sps);
  min_diastole_us = Stepper_CalcMinPhaseUs(stroke_steps, step_rate_max_sps);

  if (systole_us < min_systole_us)
  {
    systole_us = min_systole_us;
  }

  if (diastole_us < min_diastole_us)
  {
    diastole_us = min_diastole_us;
  }

  systole_low_us = Stepper_CalcPulseLowUs(systole_us, stroke_steps);
  diastole_low_us = Stepper_CalcPulseLowUs(diastole_us, stroke_steps);

  Stepper_SetDirection(1U);
  Stepper_DelayUs(step_dir_setup_us);
  Stepper_PulseRamped(stroke_steps, systole_low_us);

  Stepper_SetDirection(0U);
  Stepper_DelayUs(step_dir_setup_us);
  Stepper_PulseRamped(stroke_steps, diastole_low_us);
}

static void Stepper_DwtInit(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0U;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static void Stepper_DelayUs(uint32_t delay_us)
{
  uint32_t start_cycle = DWT->CYCCNT;
  uint32_t cycles_to_wait = (SystemCoreClock / 1000000U) * delay_us;

  while ((DWT->CYCCNT - start_cycle) < cycles_to_wait)
  {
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
