// cxx_main.cpp
#include "cxx_main.h"

I2C_HandleTypeDef I2cHandle;
ssd1315_handle_t OledHandle;

TIM_HandleTypeDef PwmTimHandle;
TIM_HandleTypeDef SpdMesTimHandle;
TIM_OC_InitTypeDef PwmTimConfig;
TIM_IC_InitTypeDef SpdMesTimConfig;

Settings SysSettings;

uint16_t SpdA, SpdB, sleep_counter = 0;

// 主程序入口
void CppMain()
{
    SysSettings.sleep_time = 300;
    SysSettings.brightness = 63;

    uint8_t last_page_index = 0;

    while (1)
    {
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
            break;
        }

        ssd1315_gram_update(&OledHandle);

        if (!SW6208_IsA1PortON())
        {
            SW6208_PortA1Insert();
        }

        if (key_status != -1)
        {
            sleep_counter = 0;

            switch (key_status)
            {
            case KEY_UP_INDEX:
                key_status = -1;

                if (page_index == 0 || page_index == 1)
                {
                    last_page_index = page_index;
                    page_index++;
                    ease_counter = 20;
                }
                else if (page_index == 2)
                {
                    last_page_index = page_index;
                    page_index = 0;
                    ease_counter = 20;
                }

                break;
            case KEY_DOWN_INDEX:
                key_status = -1;

                if (page_index == 1 || page_index == 2)
                {
                    last_page_index = page_index;
                    page_index--;
                    ease_counter = 20;
                }
                else if (page_index == 0)
                {
                    last_page_index = page_index;
                    page_index = -1;
                    ease_counter = 20;
                }

                break;
            case KEY_RIGHT_INDEX:
                key_status = -1;

                if (page_index == 0)
                {
                    if (PwmTimConfig.Pulse < 1800)
                        PwmTimConfig.Pulse += 50;
                    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET)
                        applyPwmConf();
                }
                else if (page_index == 2)
                {
                    SysSettings.brightness = SysSettings.brightness < 255 ? SysSettings.brightness + 8 : 255;
                    ssd1315_set_contrast(&OledHandle, SysSettings.brightness);
                }

                break;
            case KEY_LEFT_INDEX:
                key_status = -1;

                if (page_index == 0)
                {
                    if (PwmTimConfig.Pulse > 0)
                        PwmTimConfig.Pulse -= 50;
                    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET)
                        applyPwmConf();
                }
                else if (page_index == 2)
                {
                    SysSettings.brightness = SysSettings.brightness > 0 ? SysSettings.brightness - 8 : 0;
                    ssd1315_set_contrast(&OledHandle, SysSettings.brightness);
                }

                break;

            case KEY_CENTER_INDEX:
                key_status = -1;
                if (page_index == 0 || page_index == 1)
                {
                    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET)
                        stopFan();
                }

                break;
            case KEY_CENTER_LONG_PRESS_INDEX:
                key_status = -1;
                if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET)
                {
                    applyPwmConf();
                    startFan();
                }
                break;
            case KEY_LEFT_LONG_PRESS_INDEX:
                key_status = -1;
                if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET)
                    applyPwmConf();
                if (page_index == 2)
                    ssd1315_set_contrast(&OledHandle, SysSettings.brightness);

                break;
            case KEY_RIGHT_LONG_PRESS_INDEX:
                key_status = -1;
                if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_SET)
                    applyPwmConf();
                if (page_index == 2)
                    ssd1315_set_contrast(&OledHandle, SysSettings.brightness);
                break;

            default:
                key_status = -1;
                break;
            }
        }
        else // Long press handling
        {
            for (uint8_t i = 0; i < 5; i++)
            {
                if (key_info_arr[i] <= -10)
                {
                    switch (i)
                    {
                    case KEY_UP_INDEX:
                        break;
                    case KEY_DOWN_INDEX:
                        break;
                    case KEY_LEFT_INDEX:
                        if (PwmTimConfig.Pulse > 0 && page_index == 0)
                            PwmTimConfig.Pulse -= 50;
                        if (page_index == 2 && SysSettings.brightness >= 8)
                            SysSettings.brightness -= 8;
                        break;
                    case KEY_RIGHT_INDEX:
                        if (PwmTimConfig.Pulse < 1800 && page_index == 0)
                            PwmTimConfig.Pulse += 50;
                        if (page_index == 2 && SysSettings.brightness <= 247)
                            SysSettings.brightness += 8;
                        break;

                    default:
                        break;
                    }
                }
            }
        }

        if (sleep_counter >= SysSettings.sleep_time)
        {
            stopFan();
            page_index = -1;
            ease_counter = 20;
            sleep_counter = 0;
        }

        key_handler_update();
        SW6208_WorkerUpdate();
        sleep_counter++;
    }
}