#line 1 "/home/m/dev/esptoys/firmware/pomtoy/pomodoro.h"
#pragma once

#include <cstdint>

enum class Phase : uint8_t
{
    Idle,
    Work,
    Break
};

struct TimerState
{
    Phase phase;
    uint32_t started_at_ms;
};

enum class Event : uint8_t
{
    None,
    ButtonPressed,
    Timeout
};

TimerState initial_state();

uint32_t phase_duration_ms(Phase phase);

bool is_finished(
    TimerState state,
    uint32_t now_ms);

TimerState transition(
    TimerState state,
    Event event,
    uint32_t now_ms);

uint8_t led_brightness(
    TimerState state,
    uint32_t now_ms);