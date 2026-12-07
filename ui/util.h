#ifndef __UTIL_H_
#define __UTIL_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include "cxx_main.h"

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif
#define FAN_PWM_PERIOD      1800U
#define FAN_MIN_DUTY        300U
#define FAN_KICK_DUTY       540U
#define FAN_KICK_MS         300U
#define FAN_RAMP_MS         240U
#define FAN_PORT_SETTLE_MS  1450U
#define FAN_12V_WAIT_MS     650U
#define FAN_12V_ADC_MIN     2700U
#define FAN_12V_POLL_MS     25U
#define FAN_12V_DWELL_MS    400U
#define FAN_12V_MAX_RETRY   3U
#define FAN_RPM_TIMEOUT_MS  500U

    typedef enum
    {
        FAN_IDLE = 0,
        FAN_ARM,
        FAN_RAIL,
        FAN_DWELL,
        FAN_KICK,
        FAN_RAMP,
        FAN_RUNNING
    } FanPhase;

    extern volatile uint8_t fan_phase;
    extern uint32_t a1_insert_tick;

    float roundf(float x);
    float sqrtf(float x);
    int mini_sprintf(char *buffer, const char *format, ...);

    char *float_to_str(float value, uint8_t round);
    float easeOutExpo(float x);
    float easeInExpo(float x);

    void applyPwmConf(void);
    uint8_t ensureA1Port(void);
    uint8_t fanIsActive(void);
    void fanService(void);
    void startFan(void);
    void stopFan(void);
    void enterSleep(void);

#ifdef __cplusplus
}
#endif

#endif