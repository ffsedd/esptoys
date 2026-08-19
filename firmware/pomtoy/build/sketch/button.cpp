#line 1 "/home/m/dev/esptoys/firmware/pomtoy/button.cpp"
#include "button.h"

ButtonState initial_button_state()
{
    return {
        .raw_pressed = false,
        .stable_pressed = false,
        .changed_at_ms = 0};
}

ButtonState update_button(
    ButtonState state,
    bool raw_pressed,
    uint32_t now_ms,
    uint32_t debounce_ms)
{
    if (raw_pressed != state.raw_pressed)
    {
        return {
            .raw_pressed = raw_pressed,
            .stable_pressed = state.stable_pressed,
            .changed_at_ms = now_ms};
    }

    if (
        state.raw_pressed != state.stable_pressed &&
        now_ms - state.changed_at_ms >= debounce_ms)
    {
        return {
            .raw_pressed = state.raw_pressed,
            .stable_pressed = state.raw_pressed,
            .changed_at_ms = state.changed_at_ms};
    }

    return state;
}

ButtonEvent button_event(
    ButtonState previous,
    ButtonState current)
{
    if (!previous.stable_pressed && current.stable_pressed)
    {
        return ButtonEvent::Pressed;
    }

    if (previous.stable_pressed && !current.stable_pressed)
    {
        return ButtonEvent::Released;
    }

    return ButtonEvent::None;
}