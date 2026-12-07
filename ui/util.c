#include "util.h"

float sqrtf(float x)
{
    if (x < 0.0f)
    {
        return 0.0f; /* return 0 for negative numbers */
    }
    if (x == 0.0f || x == 1.0f)
    {
        return x;
    }

    /* Newton-Raphson method */
    float guess = x * 0.5f; /* initial guess */
    float prev_guess = 0.0f;

    /* iterate until convergence (about 4-5 iterations for float precision) */
    for (int i = 0; i < 6; i++)
    {
        prev_guess = guess;
        guess = 0.5f * (guess + x / guess);

        /* check for convergence */
        float diff = guess - prev_guess;
        if (diff < 0.0f)
            diff = -diff; /* abs */
        if (diff < 0.001f)
            break; /* good enough precision */
    }

    return guess;
}

float roundf(float x)
{
    if (x >= 0.0f)
    {
        return (float)(int)(x + 0.5f);
    }
    else
    {
        return (float)(int)(x - 0.5f);
    }
}

// 轻量级格式化函数，支持 %d, %02d, %s, %c
int mini_sprintf(char *buffer, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    char *buf_ptr = buffer;
    const char *fmt_ptr = format;

    while (*fmt_ptr)
    {
        if (*fmt_ptr == '%')
        {
            fmt_ptr++;

            // 检查是否有前导零标志
            uint8_t pad_zero = 0;
            if (*fmt_ptr == '0')
            {
                pad_zero = 1;
                fmt_ptr++;
            }

            // 获取宽度
            uint8_t width = 0;
            while (*fmt_ptr >= '0' && *fmt_ptr <= '9')
            {
                width = width * 10 + (*fmt_ptr - '0');
                fmt_ptr++;
            }

            switch (*fmt_ptr)
            {
            case 'd':
            {
                int num = va_arg(args, int);
                if (num < 0)
                {
                    *buf_ptr++ = '-';
                    num = -num;
                    if (width > 0)
                        width--; // 减去负号占用的位置
                }

                // 转换数字到字符串
                char temp[12];
                int digit_count = 0;
                if (num == 0)
                {
                    temp[digit_count++] = '0';
                }
                else
                {
                    while (num > 0)
                    {
                        temp[digit_count++] = (num % 10) + '0';
                        num /= 10;
                    }
                }

                // 添加前导零
                if (pad_zero && width > digit_count)
                {
                    for (int i = 0; i < (width - digit_count); i++)
                    {
                        *buf_ptr++ = '0';
                    }
                }

                // 反向复制数字到输出缓冲区
                while (digit_count > 0)
                {
                    *buf_ptr++ = temp[--digit_count];
                }
                break;
            }
            case 's':
            {
                char *str = va_arg(args, char *);
                while (*str)
                {
                    *buf_ptr++ = *str++;
                }
                break;
            }
            case 'c':
            {
                char ch = (char)va_arg(args, int);
                *buf_ptr++ = ch;
                break;
            }
            case '%':
            {
                *buf_ptr++ = '%';
                break;
            }
            default:
                // 不支持的格式符，直接复制
                *buf_ptr++ = '%';
                *buf_ptr++ = *fmt_ptr;
                break;
            }
        }
        else
        {
            *buf_ptr++ = *fmt_ptr;
        }
        fmt_ptr++;
    }

    *buf_ptr = '\0';
    va_end(args);
    return buf_ptr - buffer;
}

char *float_to_str(float value, uint8_t round)
{
    static char buffer[32];
    int int_part = (int)value;
    int frac_part = (int)((value - int_part) * (round > 1 ? 100 : 10));

    if (value < 0)
    {
        mini_sprintf(buffer, round > 1 ? "-%d.%02d" : "-%d.%d", -int_part, -frac_part);
    }
    else
    {
        mini_sprintf(buffer, round > 1 ? "%d.%02d" : "%d.%d", int_part, frac_part);
    }

    return buffer;
}

float easeOutExpo(float x)
{
    if (x == 1.0f)
        return 1.0f;

    // 简化的近似实现
    // 使用多项式近似指数函数
    float t = 1.0f - x;
    float approx = t * t * t * t * t * t * t * t * t * t; // t^10

    return 1.0f - approx;
}

float easeInExpo(float x)
{
    if (x == 0.0f)
        return 0.0f;

    // 简化的近似实现
    // 使用多项式近似指数函数
    float approx = x * x * x * x * x * x * x * x * x * x; // x^10

    return approx;
}

volatile uint8_t fan_phase = FAN_IDLE;
uint32_t a1_insert_tick = 0;

static uint8_t a1_settling = 0;
static uint32_t fan_phase_tick = 0;
static uint32_t last_vbus_poll_tick = 0;
static uint8_t vbus_ok_cnt = 0;
static uint8_t fan_retry_cnt = 0;

static void setFanDutyRaw(uint32_t pulse)
{
    if (pulse > FAN_PWM_PERIOD)
        pulse = FAN_PWM_PERIOD;
    __HAL_TIM_SET_COMPARE(&PwmTimHandle, TIM_CHANNEL_1, pulse);
}

void applyPwmConf(void)
{
    if (fan_phase == FAN_RUNNING)
    {
        setFanDutyRaw(PwmTimConfig.Pulse);
    }
}

uint8_t fanIsActive(void)
{
    return (fan_phase != FAN_IDLE) ? 1U : 0U;
}

uint8_t ensureA1Port(void)
{
    SW6208_PortLoad();
    if (SW6208_Status.online && SW6208_IsA1PortON())
        return 1U;

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
    for (uint8_t attempt = 0; attempt < 3U; attempt++)
    {
        SW6208_PortA1Insert();
        a1_insert_tick = HAL_GetTick();
        a1_settling = 1U;
        HAL_Delay(25);
        SW6208_PortLoad();
        if (SW6208_Status.online && SW6208_IsA1PortON())
            return 1U;
    }
    return 0U;
}

void startFan(void)
{
    if (fan_phase != FAN_IDLE)
        return;

    uint32_t now = HAL_GetTick();
    last_activity_tick = now;

    setFanDutyRaw(0U);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
    TIM1_ResetSpeedCapture();
    fan_retry_cnt = 0U;
    vbus_ok_cnt = 0U;

    SW6208_PortLoad();
    if (!SW6208_IsA1PortON())
    {
        ensureA1Port();
        now = HAL_GetTick();
    }

    if (a1_settling && (now - a1_insert_tick) >= FAN_PORT_SETTLE_MS)
    {
        a1_settling = 0U;
    }

    if (a1_settling)
    {
        fan_phase = FAN_ARM;
        fan_phase_tick = now;
    }
    else
    {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
        fan_phase = FAN_RAIL;
        fan_phase_tick = now;
        last_vbus_poll_tick = now - FAN_12V_POLL_MS;
    }
}

void stopFan(void)
{
    fan_phase = FAN_IDLE;
    vbus_ok_cnt = 0U;
    fan_retry_cnt = 0U;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
    setFanDutyRaw(0U);

    HAL_NVIC_DisableIRQ(TIM1_BRK_UP_TRG_COM_IRQn);
    HAL_NVIC_DisableIRQ(TIM1_CC_IRQn);
    TIM1_ResetSpeedCapture();
}

void fanService(void)
{
    uint32_t now = HAL_GetTick();

    if (a1_settling && (now - a1_insert_tick) >= FAN_PORT_SETTLE_MS)
    {
        a1_settling = 0U;
    }

    if (fan_phase == FAN_IDLE)
        return;

    last_activity_tick = now;

    if (SpdA != 0U && (now - last_spd_a_tick) > FAN_RPM_TIMEOUT_MS)
        SpdA = 0U;
    if (SpdB != 0U && (now - last_spd_b_tick) > FAN_RPM_TIMEOUT_MS)
        SpdB = 0U;

    switch (fan_phase)
    {
    case FAN_ARM:
        if (!a1_settling)
        {
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
            fan_phase = FAN_RAIL;
            fan_phase_tick = now;
            vbus_ok_cnt = 0U;
            last_vbus_poll_tick = now - FAN_12V_POLL_MS;
        }
        break;

    case FAN_RAIL:
        if ((now - last_vbus_poll_tick) >= FAN_12V_POLL_MS)
        {
            last_vbus_poll_tick = now;
            uint16_t vbus_raw = 0U;
            if (SW6208_ReadVBUSNow(&vbus_raw) == 0U && vbus_raw >= FAN_12V_ADC_MIN)
            {
                vbus_ok_cnt++;
                if (vbus_ok_cnt >= 2U)
                {
                    TIM1_ResetSpeedCapture();
                    HAL_NVIC_EnableIRQ(TIM1_BRK_UP_TRG_COM_IRQn);
                    HAL_NVIC_EnableIRQ(TIM1_CC_IRQn);
                    if (PwmTimConfig.Pulse == 0U)
                    {
                        setFanDutyRaw(0U);
                        fan_phase = FAN_RUNNING;
                    }
                    else
                    {
                        setFanDutyRaw(FAN_KICK_DUTY);
                        fan_phase = FAN_KICK;
                        fan_phase_tick = now;
                    }
                    break;
                }
            }
            else
            {
                vbus_ok_cnt = 0U;
            }
        }

        if ((now - fan_phase_tick) >= FAN_12V_WAIT_MS)
        {
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
            setFanDutyRaw(0U);
            if (fan_retry_cnt < FAN_12V_MAX_RETRY)
            {
                fan_retry_cnt++;
                SW6208_PortLoad();
                if (!SW6208_IsA1PortON())
                {
                    ensureA1Port();
                    fan_phase = FAN_ARM;
                    fan_phase_tick = HAL_GetTick();
                }
                else
                {
                    fan_phase = FAN_DWELL;
                    fan_phase_tick = now;
                }
            }
            else
            {
                stopFan();
            }
        }
        break;

    case FAN_DWELL:
        if ((now - fan_phase_tick) >= FAN_12V_DWELL_MS)
        {
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
            fan_phase = FAN_RAIL;
            fan_phase_tick = now;
            vbus_ok_cnt = 0U;
            last_vbus_poll_tick = now - FAN_12V_POLL_MS;
        }
        break;

    case FAN_KICK:
        if ((now - fan_phase_tick) >= FAN_KICK_MS)
        {
            uint32_t target = PwmTimConfig.Pulse;
            if (target <= FAN_KICK_DUTY)
            {
                setFanDutyRaw(target);
                fan_phase = FAN_RUNNING;
            }
            else
            {
                fan_phase = FAN_RAMP;
                fan_phase_tick = now;
            }
        }
        break;

    case FAN_RAMP:
    {
        uint32_t target = PwmTimConfig.Pulse;
        uint32_t elapsed = now - fan_phase_tick;
        if (target <= FAN_KICK_DUTY || elapsed >= FAN_RAMP_MS)
        {
            setFanDutyRaw(target);
            fan_phase = FAN_RUNNING;
        }
        else
        {
            uint32_t duty = FAN_KICK_DUTY + ((target - FAN_KICK_DUTY) * elapsed) / FAN_RAMP_MS;
            setFanDutyRaw(duty);
        }
        break;
    }

    case FAN_RUNNING:
        setFanDutyRaw(PwmTimConfig.Pulse);
        break;

    default:
        stopFan();
        break;
    }
}

void enterSleep(void)
{
    stopFan();

    /* 休眠时允许SW6208在32秒后自动关闭A1口省电 */
    SW6208_SetSleepLightLoad(1U);

    /* 正确顺序关闭OLED：先关显示和电荷泵，再断VDDB */
    ssd1315_sleep_off();
    HAL_Delay(5);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);

    /* 休眠前安全停用I2C外设，避免门控时钟截断STOP位 */
    I2C_PrepareSleep();

    /* 等待按键全部松开（带超时防卡死），避免松手边沿立刻误唤醒 */
    uint32_t wait_start = HAL_GetTick();
    while (key_any_pressed() && (HAL_GetTick() - wait_start) < 1000U)
    {
    }

    /* 配置STOP唤醒稳压器/Flash稳定时间留足裕量 */
    MODIFY_REG(PWR->CR1, PWR_CR1_MRRDY_TIME | PWR_CR1_FLS_SLPTIME | PWR_CR1_HSION_CTRL,
               PWR_WAKEUP_LPR_TO_MR_DELAY_5US | PWR_WAKEUP_FLASH_DELAY_5US | PWR_WAKEUP_HSIEN_AFTER_MR);

    /* 关中断防竞态进入STOP：Cortex-M0+在PRIMASK=1时仍可被使能的EXTI唤醒WFI */
    __disable_irq();
    if (!key_any_pressed())
    {
        key_clear_pending_exti();
        HAL_SuspendTick();
        HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
        CLEAR_BIT(PWR->CR1, PWR_CR1_LPR);
        HAL_ResumeTick();
    }
    __enable_irq();

    /* 恢复48MHz主频与1ms SysTick（此时Tick已恢复，RCC超时计数正常） */
    SystemClockConfig();
    I2C_ResumeAfterSleep();

    /* 正确顺序唤醒OLED：先供VDDB，等待电容充满稳定，再完整重初始化电荷泵与显示 */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
    HAL_Delay(20);
    ssd1315_wakeup_init(SysSettings.brightness);

    /* 恢复SW6208清醒配置并立即拉起A1口开始BC1.2握手 */
    SW6208_StatusLoad();
    if (SW6208_Status.online && SW6208_IsInitialized() == 0U)
    {
        SW6208_Init();
    }
    SW6208_SetSleepLightLoad(0U);
    ensureA1Port();

    /* 清理唤醒按键短按残留并刷新活跃时间 */
    key_on_wakeup();
    last_activity_tick = HAL_GetTick();
}