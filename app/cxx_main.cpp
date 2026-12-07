// cxx_main.cpp
#include "cxx_main.h"

I2C_HandleTypeDef I2cHandle;
ssd1315_handle_t OledHandle;

TIM_HandleTypeDef PwmTimHandle;
TIM_HandleTypeDef SpdMesTimHandle;
TIM_OC_InitTypeDef PwmTimConfig;
TIM_IC_InitTypeDef SpdMesTimConfig;

Settings SysSettings;

volatile uint16_t SpdA = 0, SpdB = 0;
volatile uint32_t last_spd_a_tick = 0, last_spd_b_tick = 0;
volatile uint32_t last_activity_tick = 0;

// 主程序入口
void CppMain()
{
    SysSettings.sleep_time = 300;
    SysSettings.brightness = 63;

    uint32_t now = HAL_GetTick();
    last_activity_tick = now;
    uint32_t last_ui_tick = now - 25U;
    uint32_t last_sw_tick = now - 100U;
    uint32_t last_repeat_tick = now;

    while (1)
    {
        now = HAL_GetTick();

        fanService();
        key_handler_update();

        if ((now - last_ui_tick) >= 25U)
        {
            last_ui_tick = now;

            // UI START
            ssd1315_clear_by_color(&OledHandle, 0x00, 0);

            switch (page_index)
            {
            case -1:
                ui_page_sleep();
                break;
            case 0:
                ui_page_main();
                break;
            case 1:
                ui_page_fan_status();
                break;
            case 2:
                ui_page_setting();
                break;

            default:
                page_index = 0;
                break;
            }

            if (page_index != -1 || ease_counter > 0)
            {
                ssd1315_gram_update(&OledHandle);
            }
        }

        now = HAL_GetTick();
        if (fan_phase != FAN_RAIL && (now - last_sw_tick) >= 100U)
        {
            last_sw_tick = now;
            SW6208_WorkerUpdate();

            if (!fanIsActive() && SW6208_Status.online && !SW6208_IsA1PortON() &&
                (now - a1_insert_tick) >= 2000U)
            {
                ensureA1Port();
            }
        }

        if (key_status != -1)
        {
            int8_t key = key_status;
            key_status = -1;
            last_activity_tick = HAL_GetTick();

            switch (key)
            {
            case KEY_UP_INDEX:
                if (page_index == 0 || page_index == 1)
                {
                    page_index++;
                    ease_counter = 20;
                }
                else if (page_index == 2)
                {
                    page_index = 0;
                    ease_counter = 20;
                }
                break;

            case KEY_DOWN_INDEX:
                if (page_index == 1 || page_index == 2)
                {
                    page_index--;
                    ease_counter = 20;
                }
                else if (page_index == 0 && !fanIsActive())
                {
                    page_index = -1;
                    ease_counter = 20;
                }
                break;

            case KEY_RIGHT_INDEX:
                if (page_index == 0)
                {
                    PwmTimConfig.Pulse = (PwmTimConfig.Pulse + 50U <= FAN_PWM_PERIOD) ? (PwmTimConfig.Pulse + 50U) : FAN_PWM_PERIOD;
                    applyPwmConf();
                }
                else if (page_index == 2)
                {
                    SysSettings.brightness = SysSettings.brightness <= 247U ? (uint8_t)(SysSettings.brightness + 8U) : 255U;
                    ssd1315_set_contrast(&OledHandle, SysSettings.brightness);
                }
                break;

            case KEY_LEFT_INDEX:
                if (page_index == 0)
                {
                    PwmTimConfig.Pulse = (PwmTimConfig.Pulse >= FAN_MIN_DUTY + 50U) ? (PwmTimConfig.Pulse - 50U) : FAN_MIN_DUTY;
                    applyPwmConf();
                }
                else if (page_index == 2)
                {
                    SysSettings.brightness = SysSettings.brightness >= 8U ? (uint8_t)(SysSettings.brightness - 8U) : 0U;
                    ssd1315_set_contrast(&OledHandle, SysSettings.brightness);
                }
                break;

            case KEY_CENTER_INDEX:
                if (page_index == 0 || page_index == 1)
                {
                    if (fanIsActive())
                        stopFan();
                }
                break;

            case KEY_CENTER_LONG_PRESS_INDEX:
                if (page_index == 0 || page_index == 1)
                {
                    if (!fanIsActive())
                        startFan();
                }
                break;

            case KEY_LEFT_LONG_PRESS_INDEX:
            case KEY_RIGHT_LONG_PRESS_INDEX:
                applyPwmConf();
                if (page_index == 2)
                    ssd1315_set_contrast(&OledHandle, SysSettings.brightness);
                break;

            default:
                break;
            }
        }
        else if ((now - last_repeat_tick) >= 50U) // Long press auto-repeat
        {
            for (uint8_t i = 0; i < 5; i++)
            {
                if (key_info_arr[i] <= -30)
                {
                    last_repeat_tick = now;
                    last_activity_tick = now;
                    switch (i)
                    {
                    case KEY_LEFT_INDEX:
                        if (page_index == 0 && PwmTimConfig.Pulse > FAN_MIN_DUTY)
                        {
                            PwmTimConfig.Pulse = (PwmTimConfig.Pulse >= FAN_MIN_DUTY + 50U) ? (PwmTimConfig.Pulse - 50U) : FAN_MIN_DUTY;
                            applyPwmConf();
                        }
                        if (page_index == 2 && SysSettings.brightness >= 8U)
                        {
                            SysSettings.brightness -= 8U;
                            ssd1315_set_contrast(&OledHandle, SysSettings.brightness);
                        }
                        break;
                    case KEY_RIGHT_INDEX:
                        if (page_index == 0 && PwmTimConfig.Pulse < FAN_PWM_PERIOD)
                        {
                            PwmTimConfig.Pulse = (PwmTimConfig.Pulse + 50U <= FAN_PWM_PERIOD) ? (PwmTimConfig.Pulse + 50U) : FAN_PWM_PERIOD;
                            applyPwmConf();
                        }
                        if (page_index == 2 && SysSettings.brightness <= 247U)
                        {
                            SysSettings.brightness += 8U;
                            ssd1315_set_contrast(&OledHandle, SysSettings.brightness);
                        }
                        break;
                    default:
                        break;
                    }
                }
            }
        }

        uint32_t act_tick = last_activity_tick;
        if (!fanIsActive() && page_index != -1 &&
            (HAL_GetTick() - act_tick) >= ((uint32_t)SysSettings.sleep_time * 33U))
        {
            stopFan();
            page_index = -1;
            ease_counter = 20;
            last_activity_tick = HAL_GetTick();
        }
    }
}