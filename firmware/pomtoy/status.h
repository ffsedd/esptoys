#pragma once

#include "pomodoro.h"

void status_update(
    const TimerState &state,
    bool button_pressed,
    bool pir_active,
    uint16_t completed_pomodoros);