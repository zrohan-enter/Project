/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "fonts.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    STATE_INPUT_OP1,
    STATE_OPERATOR_SELECTED,
    STATE_INPUT_OP2,
    STATE_RESULT_DISPLAYED
} CalculatorState_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// Rows (Outputs)
#define R1_PORT GPIOA
#define R1_PIN GPIO_PIN_0
#define R2_PORT GPIOA
#define R2_PIN GPIO_PIN_1
#define R3_PORT GPIOA
#define R3_PIN GPIO_PIN_2
#define R4_PORT GPIOA
#define R4_PIN GPIO_PIN_3

// Columns (Inputs)
#define C1_PORT GPIOA
#define C1_PIN GPIO_PIN_4
#define C2_PORT GPIOA
#define C2_PIN GPIO_PIN_5
#define C3_PORT GPIOA
#define C3_PIN GPIO_PIN_6
#define C4_PORT GPIOA
#define C4_PIN GPIO_PIN_7
/* USER CODE END PD */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */
static long long operand1 = 0;
static long long operand2 = 0;
static char currentOperator = ' ';
static CalculatorState_t calculatorState = STATE_INPUT_OP1;
static char displayBuffer[20];
static char currentInput[10];
static int inputIndex = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
char getPressedKey(void);
void updateDisplay(void);
void calculateResult(void);
void clearCalculator(void);
char mapOperatorChar(char key);
/* USER CODE END PFP */

/* USER CODE BEGIN 0 */
char getPressedKey(void) {
    char key = '\0';
    uint16_t rowPins[] = {GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_2, GPIO_PIN_3};
    uint16_t colPins[] = {GPIO_PIN_4, GPIO_PIN_5, GPIO_PIN_6, GPIO_PIN_7};
    char keys[4][4] = {
        {'1', '2', '3', 'A'},
        {'4', '5', '6', 'B'},
        {'7', '8', '9', 'C'},
        {'*', '0', '#', 'D'}
    };

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            HAL_GPIO_WritePin(GPIOA, rowPins[j], (i == j) ? GPIO_PIN_RESET : GPIO_PIN_SET);
        }

        for (int j = 0; j < 4; j++) {
            if (HAL_GPIO_ReadPin(GPIOA, colPins[j]) == GPIO_PIN_RESET) {
                key = keys[i][j];
                HAL_Delay(20);
                while (HAL_GPIO_ReadPin(GPIOA, colPins[j]) == GPIO_PIN_RESET);
                return key;
            }
        }
    }

    for (int i = 0; i < 4; i++) {
        HAL_GPIO_WritePin(GPIOA, rowPins[i], GPIO_PIN_SET);
    }
    return 0;
}

void updateDisplay(void) {
    SSD1306_Fill(SSD1306_COLOR_BLACK);
    SSD1306_GotoXY(0, 10);
    SSD1306_Puts(displayBuffer, &Font_7x10, SSD1306_COLOR_WHITE);
    SSD1306_UpdateScreen();
}

void clearCalculator(void) {
    operand1 = 0;
    operand2 = 0;
    currentOperator = ' ';
    calculatorState = STATE_INPUT_OP1;
    inputIndex = 0;
    memset(currentInput, 0, sizeof(currentInput));
    sprintf(displayBuffer, "Cleared");
    updateDisplay();
}

char mapOperatorChar(char key) {
    switch (key) {
        case 'A': return '+';
        case 'B': return '-';
        case 'C': return '*';
        case 'D': return '/';
        default: return '?';
    }
}

void calculateResult(void) {
    long long result = 0;
    switch (currentOperator) {
        case 'A':
            result = operand1 + operand2;
            break;
        case 'B':
            result = operand1 - operand2;
            break;
        case 'C':
            result = operand1 * operand2;
            break;
        case 'D':
            if (operand2 != 0) {
                result = operand1 / operand2;
            } else {
                sprintf(displayBuffer, "Error: Div0");
                updateDisplay();
                return;
            }
            break;
        default:
            sprintf(displayBuffer, "Invalid Op");
            updateDisplay();
            return;
    }

    sprintf(displayBuffer, "%lld", result);
    updateDisplay();

    operand1 = result;
    operand2 = 0;
    inputIndex = 0;
    memset(currentInput, 0, sizeof(currentInput));
}
/* USER CODE END 0 */

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_I2C1_Init();

  SSD1306_Init();
  SSD1306_Fill(SSD1306_COLOR_BLACK);
  SSD1306_UpdateScreen();

  SSD1306_GotoXY(0, 0);
  SSD1306_Puts("Calculator", &Font_7x10, SSD1306_COLOR_WHITE);
  SSD1306_GotoXY(0, 20);
  SSD1306_Puts("Ready", &Font_7x10, SSD1306_COLOR_WHITE);
  SSD1306_UpdateScreen();
  HAL_Delay(1000);

  clearCalculator();

  while (1)
  {
    char key = getPressedKey();
    if (key != '\0')
    {
      if (key >= '0' && key <= '9') {
        if (calculatorState == STATE_RESULT_DISPLAYED || calculatorState == STATE_OPERATOR_SELECTED) {
            if (calculatorState == STATE_RESULT_DISPLAYED) {
                clearCalculator();
            }
            inputIndex = 0;
            memset(currentInput, 0, sizeof(currentInput));
            calculatorState = (currentOperator == ' ') ? STATE_INPUT_OP1 : STATE_INPUT_OP2;
        }

        if (inputIndex < sizeof(currentInput) - 1) {
            currentInput[inputIndex++] = key;
            currentInput[inputIndex] = '\0';
            sprintf(displayBuffer, "%s", currentInput);
            updateDisplay();
        }
      }
      else if (key == 'A' || key == 'B' || key == 'C' || key == 'D') {
        if (inputIndex > 0) {
            operand1 = atoll(currentInput);
            currentOperator = key;
            calculatorState = STATE_OPERATOR_SELECTED;

            sprintf(displayBuffer, "%lld %c", operand1, mapOperatorChar(currentOperator));
            updateDisplay();

            inputIndex = 0;
            memset(currentInput, 0, sizeof(currentInput));
        }
      }
      else if (key == '#') {
        if (calculatorState == STATE_INPUT_OP2 && inputIndex > 0) {
            operand2 = atoll(currentInput);
            calculateResult();
            calculatorState = STATE_RESULT_DISPLAYED;
        } else if (calculatorState == STATE_INPUT_OP1 && inputIndex > 0 && currentOperator != ' ') {
            operand2 = operand1;
            calculateResult();
            calculatorState = STATE_RESULT_DISPLAYED;
        }
      }
      else if (key == '*') {
        clearCalculator();
      }

      HAL_Delay(150); // Debounce
    }
  }
}

/* SystemClock_Config, MX_GPIO_Init, MX_I2C1_Init, and Error_Handler remain unchanged */
/* Add those from your original file */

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
  hi2c1.Init.ClockSpeed = 400000;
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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA0 PA1 PA2 PA3 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA4 PA5 PA6 PA7 */
  GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
