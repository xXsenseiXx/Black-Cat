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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "fonts.h"
#include "nrf24.h"
#include "ssd1306.h"
#include "stdio.h"
#include "string.h"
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
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN PV */
typedef enum {
  STATE_MENU,
  STATE_CW_JAM,
  STATE_GFSK_JAM,
  STATE_SMART_JAM
} SystemState;

SystemState currentState = STATE_MENU;
int menuIndex = 0; // 0=CW, 1=GFSK, 2=Smart
const char *menuItems[] = {"1. Noise Barrage", "2. Packet Flood",
                           "3. Reactive Jam"};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
uint8_t IsPressed(GPIO_TypeDef *Port, uint16_t Pin) {
  if (HAL_GPIO_ReadPin(Port, Pin) == GPIO_PIN_RESET) {
    HAL_Delay(50); // Debounce delay
    if (HAL_GPIO_ReadPin(Port, Pin) == GPIO_PIN_RESET) {
      // Wait for release (optional, prevents auto-repeat)
      while (HAL_GPIO_ReadPin(Port, Pin) == GPIO_PIN_RESET)
        ;
      return 1;
    }
  }
  return 0;
}

void DWT_Delay_Init(void) {
  if (!(CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk)) {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; // Enable Trace
    DWT->CYCCNT = 0;                                // Reset Cycle Counter
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;            // Enable Cycle Counter
  }
}

void DWT_Delay_us(volatile uint32_t microseconds) {
  uint32_t clk_cycle_start = DWT->CYCCNT;

  // Calculate number of cycles needed
  // SystemCoreClock is usually 96000000 or 100000000 (Check your Clock Config)
  // microseconds * (Clock / 1000000) = Cycles
  microseconds *= (HAL_RCC_GetHCLKFreq() / 1000000);

  // Wait until cycle counter reaches the target
  while ((DWT->CYCCNT - clk_cycle_start) < microseconds)
    ;
}
uint8_t NRF24_Check(GPIO_TypeDef *port, uint16_t pin) {
  // 1. Select the module
  // We assume NRF24_Init was already called for this pin to set config

  // 2. Write a test value (0x55) to the RF_CH register (0x05)
  // We use 0x55 (01010101) because it toggles the bits, good for checking
  // connections.
  NRF24_WriteReg(port, pin, 0x05, 0x55);

  // 3. Read it back
  uint8_t result = NRF24_ReadReg(port, pin, 0x05);

  // 4. Reset it back to 0 just in case
  NRF24_WriteReg(port, pin, 0x05, 0x00);

  // 5. Check match
  if (result == 0x55)
    return 1; // OK
  return 0;   // Error
}
/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick.
   */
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
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
  DWT_Delay_Init();
  SSD1306_Init();

  // 1. Setup Pins for all 3 modules
  // Init essentially sets CE Low and Configures basic SPI settings
  NRF24_Init(GPIOB, GPIO_PIN_0); // Mod 1
  NRF24_Init(GPIOA, GPIO_PIN_0); // Mod 2
  NRF24_Init(GPIOA, GPIO_PIN_4); // Mod 3 (Change to your actual pin)

  // 2. RUN DIAGNOSTICS
  SSD1306_Clear();
  SSD1306_GotoXY(0, 0);
  SSD1306_Puts("SYSTEM CHECK...", &Font_7x10, 1);

  // Check Module 1
  uint8_t stat1 = NRF24_Check(GPIOB, GPIO_PIN_0);
  SSD1306_GotoXY(0, 15);
  SSD1306_Puts("MOD 1: ", &Font_7x10, 1);
  if (stat1)
    SSD1306_Puts("OK", &Font_7x10, 1);
  else
    SSD1306_Puts("ERR", &Font_7x10, 1);

  // Check Module 2
  uint8_t stat2 = NRF24_Check(GPIOA, GPIO_PIN_0);
  SSD1306_GotoXY(0, 25);
  SSD1306_Puts("MOD 2: ", &Font_7x10, 1);
  if (stat2)
    SSD1306_Puts("OK", &Font_7x10, 1);
  else
    SSD1306_Puts("ERR", &Font_7x10, 1);

  // Check Module 3
  uint8_t stat3 = NRF24_Check(GPIOA, GPIO_PIN_4); // Check your pin!
  SSD1306_GotoXY(0, 35);
  SSD1306_Puts("MOD 3: ", &Font_7x10, 1);
  if (stat3)
    SSD1306_Puts("OK", &Font_7x10, 1);
  else
    SSD1306_Puts("ERR", &Font_7x10, 1);

  SSD1306_UpdateScreen();
  HAL_Delay(3000); // Give you time to read it

  // 3. START THE JAMMER CONFIGURATION
  // We re-initialize the wave settings now

  CE_Disable(); // Turn off radio before config

  if (stat1)
    NRF24_StartWave(GPIOB, GPIO_PIN_0, 0);
  if (stat2)
    NRF24_StartWave(GPIOA, GPIO_PIN_0, 42);
  if (stat3)
    NRF24_StartWave(GPIOA, GPIO_PIN_4, 84);

  // Turn ON only the working modules
  CE_Enable();

  uint8_t updateScreen = 1;

  // Variables for Jamming Loops - FULL BAND COVERAGE (0-125)
  // 3 modules sweep in parallel, offset by 42 channels each = 126 channels
  // total Module 1: 0-41, Module 2: 42-83, Module 3: 84-125
  uint8_t c1 = 0, c2 = 42, c3 = 84;

  // Garbage data for GFSK packet flooding
  // Use pseudo-random pattern for wider spectral content
  uint8_t garbage[32];
  for (int i = 0; i < 32; i++)
    garbage[i] = (uint8_t)((i * 0x9D) ^ 0xA5); // Pseudo-random pattern

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {
    // --- STATE: MAIN MENU ---
    if (currentState == STATE_MENU) {
      // 1. Check Buttons
      if (IsPressed(GPIOB, GPIO_PIN_13)) { // DOWN (PB13)
        menuIndex++;
        if (menuIndex > 2)
          menuIndex = 0;
        updateScreen = 1;
      }
      if (IsPressed(GPIOB, GPIO_PIN_12)) { // UP (PB12)
        menuIndex--;
        if (menuIndex < 0)
          menuIndex = 2;
        updateScreen = 1;
      }
      if (IsPressed(GPIOB, GPIO_PIN_14)) { // SELECT (PB14)
        // Transition to selected mode
        if (menuIndex == 0)
          currentState = STATE_CW_JAM;
        else if (menuIndex == 1)
          currentState = STATE_GFSK_JAM;
        else if (menuIndex == 2)
          currentState = STATE_SMART_JAM;

        updateScreen = 1;
        SSD1306_Clear(); // Clear old menu
      }

      // 2. Draw Menu (Only if changed)
      if (updateScreen) {
        SSD1306_Clear();
        SSD1306_GotoXY(0, 0);
        SSD1306_Puts("SELECT MODE:", &Font_7x10, 1);

        for (int i = 0; i < 3; i++) {
          SSD1306_GotoXY(10, 15 + (i * 15));
          if (i == menuIndex)
            SSD1306_Puts(">", &Font_7x10, 1); // Cursor
          SSD1306_Puts((char *)menuItems[i], &Font_7x10, 1);
        }
        SSD1306_UpdateScreen();
        updateScreen = 0;
      }
    }

    // --- STATE: CW JAMMING (The one you implemented) ---
    else if (currentState == STATE_CW_JAM) {
      // 1. REINITIALIZE RADIOS FOR CW MODE (needed after GFSK)
      SSD1306_Clear();
      SSD1306_GotoXY(10, 20);
      SSD1306_Puts("CONFIGURING...", &Font_11x18, 1);
      SSD1306_UpdateScreen();

      // Reset channel counters
      c1 = 1;
      c2 = 33;
      c3 = 66;

      CE_Disable();
      if (stat1)
        NRF24_StartWave(GPIOB, GPIO_PIN_0, c1);
      if (stat2)
        NRF24_StartWave(GPIOA, GPIO_PIN_0, c2);
      if (stat3)
        NRF24_StartWave(GPIOA, GPIO_PIN_4, c3);
      CE_Enable(); // Turn on CW output

      // 2. Draw Status
      SSD1306_Clear();
      SSD1306_GotoXY(20, 20);
      SSD1306_Puts("CW JAMMING", &Font_11x18, 1);
      SSD1306_GotoXY(10, 45);
      SSD1306_Puts("[SEL] to Stop", &Font_7x10, 1);
      SSD1306_UpdateScreen();

      // THE JAM LOOP - SYNCHRONIZED FULL BAND SWEEP
      // All 3 modules sweep together covering channels 0-125
      while (1) {
        // 1. SYNCHRONIZED CHANNEL UPDATE
        // Each module covers 42 channels in parallel
        if (stat1)
          NRF24_SetChannel(GPIOB, GPIO_PIN_0, c1);
        if (stat2)
          NRF24_SetChannel(GPIOA, GPIO_PIN_0, c2);
        if (stat3)
          NRF24_SetChannel(GPIOA, GPIO_PIN_4, c3);

        // Increment all channels together (synchronized sweep)
        c1++;
        c2++;
        c3++;

        // Wrap around at band edges
        if (c1 > 41)
          c1 = 0; // Module 1: channels 0-41
        if (c2 > 83)
          c2 = 42; // Module 2: channels 42-83
        if (c3 > 125)
          c3 = 84; // Module 3: channels 84-125

        // Minimal delay - as fast as the chip allows
        DWT_Delay_us(100); // Reduced from 140us for faster sweep

        // 2. Check Exit Condition
        // We check the button directly without blocking
        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_RESET) {
          // Wait for release
          while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_RESET)
            ;

          // Stop Radios (Safety)
          CE_Disable();

          // Return to Menu
          currentState = STATE_MENU;
          updateScreen = 1;
          break; // Break the Jam Loop
        }
      }
    }

    // --- STATE: PACKET FLOOD (GFSK Jamming) ---
    else if (currentState == STATE_GFSK_JAM) {
      // 1. INITIALIZE RADIOS FOR TX MODE
      SSD1306_Clear();
      SSD1306_GotoXY(10, 20);
      SSD1306_Puts("CONFIGURING...", &Font_11x18, 1);
      SSD1306_UpdateScreen();

      // Reset channel counters
      c1 = 1;
      c2 = 33;
      c3 = 66;

      CE_Disable();
      if (stat1)
        NRF24_InitTxJam(GPIOB, GPIO_PIN_0, c1);
      if (stat2)
        NRF24_InitTxJam(GPIOA, GPIO_PIN_0, c2);
      if (stat3)
        NRF24_InitTxJam(GPIOA, GPIO_PIN_4, c3);

      // 2. UI Update
      SSD1306_Clear();
      SSD1306_GotoXY(5, 20);
      SSD1306_Puts("PACKET FLOOD", &Font_11x18, 1);
      SSD1306_GotoXY(10, 45);
      SSD1306_Puts("[SEL] to Stop", &Font_7x10, 1);
      SSD1306_UpdateScreen();

      // 3. JAM LOOP - Transmit garbage packets rapidly
      while (1) {
        // Load garbage payload into each module's TX FIFO
        if (stat1)
          NRF24_TransmitJam(GPIOB, GPIO_PIN_0, garbage);
        if (stat2)
          NRF24_TransmitJam(GPIOA, GPIO_PIN_0, garbage);
        if (stat3)
          NRF24_TransmitJam(GPIOA, GPIO_PIN_4, garbage);

        // Fire! Pulse CE to transmit all packets simultaneously
        CE_Enable();
        DWT_Delay_us(400); // 130us PLL lock + 170us TX time + margin
        CE_Disable();

        // SYNCHRONIZED CHANNEL HOPPING - Full band coverage
        // All modules increment together for coordinated sweep
        c1++;
        c2++;
        c3++;

        // Wrap at band boundaries
        if (c1 > 41)
          c1 = 0; // Module 1: 0-41
        if (c2 > 83)
          c2 = 42; // Module 2: 42-83
        if (c3 > 125)
          c3 = 84; // Module 3: 84-125

        // Update all channels simultaneously
        if (stat1)
          NRF24_SetChannel(GPIOB, GPIO_PIN_0, c1);
        if (stat2)
          NRF24_SetChannel(GPIOA, GPIO_PIN_0, c2);
        if (stat3)
          NRF24_SetChannel(GPIOA, GPIO_PIN_4, c3);

        // Exit Condition
        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_RESET) {
          while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_RESET)
            ;
          CE_Disable();
          currentState = STATE_MENU;
          updateScreen = 1;
          break;
        }
      }
    }

    // --- STATE: SMART JAM (Not Implemented) ---
    else if (currentState == STATE_SMART_JAM) {
      SSD1306_Clear();
      SSD1306_GotoXY(0, 20);
      SSD1306_Puts("REACTIVE JAM", &Font_7x10, 1);
      SSD1306_GotoXY(0, 40);
      SSD1306_Puts("Not Implemented", &Font_7x10, 1);
      SSD1306_UpdateScreen();

      HAL_Delay(1000);

      // Wait for click to go back
      while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) == GPIO_PIN_SET)
        ;
      currentState = STATE_MENU;
      updateScreen = 1;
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
void SystemClock_Config(void) {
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
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 100;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief I2C1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_I2C1_Init(void) {

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 400000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */
}

/**
 * @brief SPI1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_SPI1_Init(void) {

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */
}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */
  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0 | GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, CS_Pin | CE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA0 PA4 */
  GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : CS_Pin CE_Pin */
  GPIO_InitStruct.Pin = CS_Pin | CE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : IRQ_Pin PB12 PB13 PB14 */
  GPIO_InitStruct.Pin = IRQ_Pin | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1) {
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
void assert_failed(uint8_t *file, uint32_t line) {
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line
     number, ex: printf("Wrong parameters value: file %s on line %d\r\n", file,
     line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
