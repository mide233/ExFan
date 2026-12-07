// cxx_main.h

#ifndef __CXX_MAIN_H_
#define __CXX_MAIN_H_

#ifdef __cplusplus
extern "C"
{
#endif

    // (for) C PART

#include <sys/stat.h>
#include <stdarg.h>
#include "air001xx_hal.h"
#include "util.h"
#include "driver_ssd1315.h"
#include "driver_ssd1315_hal.h"
#include "sw6208.h"
#include "ui.h"

#include "key_handler.h"

    typedef struct
    {
        uint16_t sleep_time;
        uint8_t brightness;
    } Settings;

    extern I2C_HandleTypeDef I2cHandle;
    extern ssd1315_handle_t OledHandle;

    extern TIM_HandleTypeDef PwmTimHandle;
    extern TIM_OC_InitTypeDef PwmTimConfig;
    extern TIM_HandleTypeDef SpdMesTimHandle;
    extern TIM_IC_InitTypeDef SpdMesTimConfig;

    extern Settings SysSettings;

    extern volatile uint16_t SpdA, SpdB;
    extern volatile uint32_t last_spd_a_tick, last_spd_b_tick;
    extern volatile uint32_t last_activity_tick;

    void CppMain(); // 主程序函数
    void SystemClockConfig(void);
    void TIM1_ResetSpeedCapture(void);

    uint8_t I2C_InitSafe(void);
    void I2C_RecoverBus(void);
    void I2C_PrepareSleep(void);
    void I2C_ResumeAfterSleep(void);
    uint8_t I2C_MemWriteSafe(uint16_t dev_addr, uint16_t mem_addr, uint8_t *data, uint16_t size, uint32_t timeout_ms);
    uint8_t I2C_MemReadSafe(uint16_t dev_addr, uint16_t mem_addr, uint8_t *data, uint16_t size, uint32_t timeout_ms);

    // C PART END

#ifdef __cplusplus
}

// CPP PART

// CPP PART END

#endif

#endif