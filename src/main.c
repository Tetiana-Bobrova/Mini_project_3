#include "stm32f4xx_hal.h"
#include <stdbool.h>
#include <stdio.h>

// ---------- pins ----------
#define ENC_PORT GPIOA
#define ENC_A_PIN GPIO_PIN_0 // CLK
#define ENC_B_PIN GPIO_PIN_1 // DT

#define ENC_BTN_PORT GPIOB
#define ENC_BTN_PIN GPIO_PIN_0 // Button (SW)

#define UART_PORT GPIOA
#define UART_TX_PIN GPIO_PIN_2 // UART
#define UART_RX_PIN GPIO_PIN_3

// ---------- globals ----------
TIM_HandleTypeDef htim2;
UART_HandleTypeDef huart2;

int32_t encoder_value = 0;
uint16_t encoder_previous = 0;
int16_t encoder_ticks = 0;

static void GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};

    // Encoder A/B
    g.Pin = ENC_A_PIN | ENC_B_PIN;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = GPIO_AF1_TIM2;
    HAL_GPIO_Init(ENC_PORT, &g);

    // Encoder button SW
    g.Pin = ENC_BTN_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(ENC_BTN_PORT, &g);

    // USART2 TX
    g.Pin = UART_TX_PIN;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(UART_PORT, &g);
}

static void TIM2_Encoder_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 0;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 0xFFFF;
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    TIM_Encoder_InitTypeDef e = {0};
    e.EncoderMode = TIM_ENCODERMODE_TI12;
    e.IC1Polarity = TIM_ICPOLARITY_RISING;
    e.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    e.IC1Prescaler = TIM_ICPSC_DIV1;
    e.IC1Filter = 15;
    e.IC2Polarity = TIM_ICPOLARITY_RISING;
    e.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    e.IC2Prescaler = TIM_ICPSC_DIV1;
    e.IC2Filter = 15;

    HAL_TIM_Encoder_Init(&htim2, &e);
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
}

static void USART2_Init(void)
{
    __HAL_RCC_USART2_CLK_ENABLE();

    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;

    HAL_UART_Init(&huart2);
}

void Error_Handler(void);

int32_t Select_Value(void)
{
    int32_t value = 0;

    encoder_ticks = 0;
    encoder_previous = (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);
    printf("%ld", (long)value);

    while (1)
    {
        uint16_t encoder_current =
            (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);

        if (encoder_current != encoder_previous)
        {
            int16_t difference =
                (int16_t)(encoder_current - encoder_previous);

            encoder_ticks += difference;
            encoder_previous = encoder_current;

            if (encoder_ticks >= 4)
            {
                value++;
                encoder_ticks -= 4;
                printf("\r%ld   ", (long)value);
            }
            else if (encoder_ticks <= -4)
            {
                value--;
                encoder_ticks += 4;
                printf("\r%ld   ", (long)value);
            }
        }

        if (HAL_GPIO_ReadPin(ENC_BTN_PORT, ENC_BTN_PIN) == GPIO_PIN_RESET)
        {
            HAL_Delay(20);

            if (HAL_GPIO_ReadPin(ENC_BTN_PORT, ENC_BTN_PIN) == GPIO_PIN_RESET)
            {
                while (HAL_GPIO_ReadPin(ENC_BTN_PORT, ENC_BTN_PIN) == GPIO_PIN_RESET)
                {
                }

                HAL_Delay(20);

                printf("\r%ld\r\n", (long)value);

                return value;
            }
        }

        HAL_Delay(10);
    }
}

char Select_Operation(void)
{
    const char operations[] = {'+', '-', '*', '/'};

    int operation_index = 0;

    encoder_ticks = 0;
    encoder_previous = (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);

    printf("%c", operations[operation_index]);

    while (1)
    {
        uint16_t encoder_current =
            (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);

        if (encoder_current != encoder_previous)
        {
            int16_t difference =
                (int16_t)(encoder_current - encoder_previous);

            encoder_ticks += difference;
            encoder_previous = encoder_current;

            if (encoder_ticks >= 4)
            {
                operation_index++;

                if (operation_index >= 4)
                    operation_index = 0;

                encoder_ticks -= 4;

                printf("\r%c   ", operations[operation_index]);
            }
            else if (encoder_ticks <= -4)
            {
                operation_index--;

                if (operation_index < 0)
                    operation_index = 3;

                encoder_ticks += 4;

                printf("\r%c   ", operations[operation_index]);
            }
        }

        if (HAL_GPIO_ReadPin(ENC_BTN_PORT, ENC_BTN_PIN) == GPIO_PIN_RESET)
        {
            HAL_Delay(20);

            if (HAL_GPIO_ReadPin(ENC_BTN_PORT, ENC_BTN_PIN) == GPIO_PIN_RESET)
            {
                while (HAL_GPIO_ReadPin(ENC_BTN_PORT, ENC_BTN_PIN) == GPIO_PIN_RESET)
                {
                }

                HAL_Delay(20);

                printf("\r%c\r\n", operations[operation_index]);

                return operations[operation_index];
            }
        }

        HAL_Delay(10);
    }
}

float Calculate(int32_t a, char operation, int32_t b)
{
    switch (operation)
    {
    case '+':
        return a + b;

    case '-':
        return a - b;

    case '*':
        return a * b;

    case '/':
        if (b == 0)
        {
            printf("Error: division by zero!\r\n");
            return 0;
        }
        return (float)a / b;

    default:
        printf("Error: unknown operation!\r\n");
        return 0;
    }
}

int main(void)
{
    HAL_Init();

    GPIO_Init();
    TIM2_Encoder_Init();
    USART2_Init();
    setvbuf(stdout, NULL, _IONBF, 0);

    encoder_previous = (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);

    int32_t first_number;
    int32_t second_number;
    char operation;
    float result;

    while (1)
    {
        printf("\r\n=== STM32 CALCULATOR ===\r\n");
        printf("Select first number: \r\n");
        first_number = Select_Value();

        printf("Select operation: \n");
        operation = Select_Operation();

        printf("Select second number: \n");
        second_number = Select_Value();

        if (operation == '/' && second_number == 0)
        {
            Calculate(first_number, operation, second_number);
            continue;
        }

        result = Calculate(first_number, operation, second_number);

        printf("\r\nResult: %ld %c %ld = %.2f\r\n",
               (long)first_number,
               operation,
               (long)second_number,
               result);
    }
}

#ifdef __cplusplus
extern "C"
{
#endif
    // ---------------- Interrupt handlers ----------------

    void SysTick_Handler(void)
    {
        HAL_IncTick();
    }

    int _write(int fd, char *ptr, int len)
    {
        (void)fd;
        HAL_UART_Transmit(&huart2, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
        return len;
    }

#ifdef __cplusplus
}
#endif

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}
