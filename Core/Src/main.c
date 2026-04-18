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
#include "dma.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "../../componen/PWM/PWM.h"
#include "../../componen/DRV8323RS/DRV8323RS.h"
#include "../../componen/TLE5012B/TLE5012B.h"
#include "../../componen/Current_Sensor/Current_Sensor.h"
#include "../../componen/FOC/Current_Loop.h"
#if APP_ENABLE_COMM
#include "../../componen/CDCTL/CDCTL.h"
#include "../../componen/TuneControl/TuneControl.h"
#include "../../componen/WaveTrace/WaveTrace.h"
#endif
#include "../../componen/Debug/Debug.h"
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
  MX_DMA_Init();
  MX_TIM1_Init();
  MX_SPI1_Init();
  MX_SPI2_Init();
  MX_SPI3_Init();
  MX_USART3_UART_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_I2C1_Init();

#if APP_ENABLE_COMM
  HAL_NVIC_SetPriority(DMA2_Channel1_IRQn, 2, 2);
  HAL_NVIC_EnableIRQ(DMA2_Channel1_IRQn);
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 2, 1);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
#endif

  Debug("boot: peripherals ready\r\n");

  /* USER CODE BEGIN 2 */


  /* USER CODE END 2 */
  Debug("boot: drv init\r\n");
  DRV8323RS_Init();
  Debug("boot: current sensor init\r\n");
  Current_Sensor_Init();
  Debug("boot: tle5012b init\r\n");
  TLE5012B_Init();
  Debug("boot: pwm start\r\n");
  PWM_Start();
  Debug("boot: current loop init begin\r\n");
  CurrentLoop_Init();
  {
    char calib_log[256];
    size_t calib_len = CurrentLoop_GetCalibLog(calib_log, sizeof(calib_log));
    Debug("boot: current loop init done, calib_len=%u\r\n", (unsigned)calib_len);
    if (calib_len > 0U)
    {
      Debug("boot: calib log:\r\n%s", calib_log);
      if (calib_log[calib_len - 1U] != '\n')
      {
        Debug("\r\n");
      }
    }
  }
#if APP_ENABLE_COMM
  Debug("boot: cdctl init begin\r\n");
  CDCTL_Init();
  Debug("boot: tunectl init begin\r\n");
  TuneControl_Init();
  Debug("boot: wavetrace init begin\r\n");
  WaveTrace_Init();
#else
  Debug("boot: comm bypass\r\n");
#endif
  Debug("boot: main loop enter\r\n");
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
#if APP_ENABLE_COMM
    CDCTL_Routine();
    TuneControl_Service();
    WaveTrace_Service();
#endif
#if APP_ENABLE_RUNTIME_LOG
    {
      static uint32_t last_log_ms = 0U;
      uint32_t now = HAL_GetTick();
      if ((now - last_log_ms) >= 200U)
      {
        last_log_ms = now;
        Current_Sensor_LoopState loop;
        float va = 0.0f;
        float vb = 0.0f;
        float vc = 0.0f;
        uint32_t late_cnt = TLE5012B_GetDmaLateCount();
        uint16_t late_used = TLE5012B_GetDmaLateUsedRaw();
        uint16_t late_seen = TLE5012B_GetDmaLateObservedRaw();
        Current_Sensor_GetLoopState(&loop);
        CurrentLoop_GetVabc(&va, &vb, &vc);
        Debug("run: raw=%u elec=%u ia=%d ib=%d ic=%d id=%.1f iq=%.1f va=%.0f vb=%.0f vc=%.0f bus=%.2f fault=%u late=%lu used=%u seen=%u\r\n",
              loop.angle_raw,
              loop.angle_elec,
              loop.ia,
              loop.ib,
              loop.ic,
              loop.id,
              loop.iq,
              va,
              vb,
              vc,
              Current_Sensor_GetBusVoltage(),
              DRV8323RS_FaultActive() ? 1U : 0U,
              (unsigned long)late_cnt,
              late_used,
              late_seen);
      }
    }
#endif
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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV3;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
  HAL_RCC_MCOConfig(RCC_MCO_PG10, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);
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
