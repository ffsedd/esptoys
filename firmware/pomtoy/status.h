#pragma once

#include <stdint.h>

#include "pomodoro.h"

void status_update(
    const TimerState &state,
    bool button_pressed,
    uint16_t completed_pomodoros);