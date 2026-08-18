#pragma once

#include <Arduino.h>

#include "pomodoro.h"

void print_status(
    const TimerState &state,
    uint32_t now_ms,
    bool button_pressed,
    uint16_t completed_pomodoros);