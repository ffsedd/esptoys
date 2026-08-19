#line 1 "/home/m/dev/esptoys/firmware/pomtoy/status.h"
#pragma once

#include <stdint.h>

#include "pomodoro.h"

void status_update(
    const TimerState &state,
    bool button_pressed,
    uint16_t completed_pomodoros);