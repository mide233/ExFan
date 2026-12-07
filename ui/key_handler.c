#include "key_handler.h"

volatile int8_t key_status = -1; // 00n = press; 10n = long press
volatile int8_t key_info_arr[5] = {0, 0, 0, 0, 0}; // U D L R C

static volatile uint32_t key_press_tick[5] = {0, 0, 0, 0, 0};
static volatile uint8_t key_wake_mask = 0;

static GPIO_TypeDef *const key_ports[5] = {GPIOA, GPIOB, GPIOB, GPIOB, GPIOB};
static const uint16_t key_pins[5] = {GPIO_PIN_7, GPIO_PIN_2, GPIO_PIN_0, GPIO_PIN_3, GPIO_PIN_6};

static void key_finish_release(uint8_t index, uint32_t now)
{
    uint32_t dur10 = (now - key_press_tick[index]) / 10U;
    uint8_t clamped = (dur10 > 127U) ? 127U : (uint8_t)dur10;
    key_info_arr[index] = (int8_t)clamped;

    if (key_wake_mask & (1U << index))
    {
        key_wake_mask &= (uint8_t)~(1U << index);
        if (index == KEY_CENTER_INDEX && dur10 >= 32U)
        {
            key_status = (int8_t)(10 + index);
        }
    }
    else
    {
        if (dur10 >= 32U)
        {
            key_status = (int8_t)(10 + index);
        }
        else if (dur10 >= 2U)
        {
            key_status = (int8_t)index;
        }
    }
    last_activity_tick = now;
}

uint8_t key_any_pressed(void)
{
    for (uint8_t i = 0; i < 5U; i++)
    {
        if (HAL_GPIO_ReadPin(key_ports[i], key_pins[i]) == GPIO_PIN_SET)
            return 1U;
    }
    return 0U;
}

void key_clear_pending_exti(void)
{
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_0 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7);
}

void key_on_wakeup(void)
{
    uint32_t now = HAL_GetTick();
    __disable_irq();
    key_status = -1;
    key_wake_mask = 0;
    for (uint8_t i = 0; i < 5U; i++)
    {
        if (HAL_GPIO_ReadPin(key_ports[i], key_pins[i]) == GPIO_PIN_SET)
        {
            key_wake_mask |= (uint8_t)(1U << i);
            key_info_arr[i] = -1;
            key_press_tick[i] = now;
        }
        else
        {
            key_info_arr[i] = 0;
        }
    }
    __enable_irq();
}

void key_handler_update(void)
{
    uint32_t now = HAL_GetTick();
    for (uint8_t i = 0; i < 5U; i++)
    {
        uint8_t pressed = (HAL_GPIO_ReadPin(key_ports[i], key_pins[i]) == GPIO_PIN_SET) ? 1U : 0U;
        if (key_info_arr[i] < 0)
        {
            if (!pressed)
            {
                __disable_irq();
                if (key_info_arr[i] < 0)
                {
                    key_finish_release(i, now);
                }
                __enable_irq();
            }
            else
            {
                uint32_t pt = key_press_tick[i];
                uint32_t cur = HAL_GetTick();
                uint32_t dur10 = (cur - pt) / 10U;
                if (dur10 < 1U)
                    dur10 = 1U;
                else if (dur10 > 127U)
                    dur10 = 127U;
                key_info_arr[i] = -(int8_t)dur10;
                last_activity_tick = cur;
            }
        }
        else if (pressed)
        {
            __disable_irq();
            if (key_info_arr[i] >= 0)
            {
                key_info_arr[i] = -1;
                key_press_tick[i] = now;
                last_activity_tick = now;
            }
            __enable_irq();
        }
    }
}

void button_it_handler(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, uint8_t index)
{
    if (__HAL_GPIO_EXTI_GET_IT(GPIO_Pin))
    {
        uint32_t now = HAL_GetTick();
        if (HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_SET)
        {
            if (key_info_arr[index] >= 0)
            {
                key_info_arr[index] = -1;
                key_press_tick[index] = now;
                last_activity_tick = now;
            }
        }
        else
        {
            if (key_info_arr[index] < 0)
            {
                key_finish_release(index, now);
            }
        }

        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_Pin);
        HAL_GPIO_EXTI_Callback(GPIO_Pin);
    }
}

void EXTI0_1_IRQHandler(void)
{
    button_it_handler(GPIOB, GPIO_PIN_0, KEY_LEFT_INDEX);
}

void EXTI2_3_IRQHandler(void)
{
    button_it_handler(GPIOB, GPIO_PIN_2, KEY_DOWN_INDEX);
    button_it_handler(GPIOB, GPIO_PIN_3, KEY_RIGHT_INDEX);
}

void EXTI4_15_IRQHandler(void)
{
    if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_5)) // INT
    {
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_5);
        HAL_GPIO_EXTI_Callback(GPIO_PIN_5);
    }
    button_it_handler(GPIOB, GPIO_PIN_6, KEY_CENTER_INDEX);
    button_it_handler(GPIOA, GPIO_PIN_7, KEY_UP_INDEX);
}