#pragma once

#include <stdint.h>

#include "pomodoro.h"

void status_init();

void print_status(
    const TimerState &state,
    uint32_t now_ms,
    bool button_pressed,
    uint16_t completed_pomodoros);