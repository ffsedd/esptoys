#line 1 "/home/m/dev/esptoys/firmware/pomtoy/pomodoro.cpp"
#include "pomodoro.h"

#include "build_config.h"

TimerState initial_state()
{
    return {
        .phase = Phase::Idle,
        .started_at_ms = 0};
}

uint32_t phase_duration_ms(Phase phase)
{
    switch (phase)
    {
    case Phase::Idle:
        return 0;

    case Phase::Work:
        return WORK_DURATION_MS;

    case Phase::Break:
        return BREAK_DURATION_MS;
    }

    return 0;
}

bool is_finished(
    TimerState state,
    uint32_t now_ms)
{
    if (state.phase == Phase::Idle)
    {
        return false;
    }

    return now_ms - state.started_at_ms >=
           phase_duration_ms(state.phase);
}

TimerState transition(
    TimerState state,
    Event event,
    uint32_t now_ms)
{
    switch (event)
    {
    case Event::None:
        return state;

    case Event::ButtonPressed:
        switch (state.phase)
        {
        case Phase::Idle:
            return {
                .phase = Phase::Work,
                .started_at_ms = now_ms};

        case Phase::Work:
        case Phase::Break:
            return initial_state();
        }
        break;

    case Event::Timeout:
        switch (state.phase)
        {
        case Phase::Idle:
            return state;

        case Phase::Work:
            return {
                .phase = Phase::Break,
                .started_at_ms = now_ms};

        case Phase::Break:
            return initial_state();
        }
        break;
    }

    return state;
}