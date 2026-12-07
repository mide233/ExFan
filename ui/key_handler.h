#ifndef __KEY_HANDLER_H
#define __KEY_HANDLER_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include "cxx_main.h"

#define KEY_UP_INDEX 0
#define KEY_DOWN_INDEX 1
#define KEY_LEFT_INDEX 2
#define KEY_RIGHT_INDEX 3
#define KEY_CENTER_INDEX 4
#define KEY_UP_LONG_PRESS_INDEX 10
#define KEY_DOWN_LONG_PRESS_INDEX 11
#define KEY_LEFT_LONG_PRESS_INDEX 12
#define KEY_RIGHT_LONG_PRESS_INDEX 13
#define KEY_CENTER_LONG_PRESS_INDEX 14

    extern volatile int8_t key_info_arr[5];
    extern volatile int8_t key_status;

    void key_handler_update(void);
    uint8_t key_any_pressed(void);
    void key_on_wakeup(void);
    void key_clear_pending_exti(void);

#ifdef __cplusplus
}
#endif

#endif /* __KEY_HANDLER_H */