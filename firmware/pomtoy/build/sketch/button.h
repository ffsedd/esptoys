#line 1 "/home/m/dev/esptoys/firmware/pomtoy/button.h"
#pragma once

#include <cstdint>

struct ButtonState
{
    bool raw_pressed;
    bool stable_pressed;
    uint32_t changed_at_ms;
};

enum class ButtonEvent : uint8_t
{
    None,
    Pressed,
    Released
};

ButtonState initial_button_state();

ButtonState update_button(
    ButtonState state,
    bool raw_pressed,
    uint32_t now_ms,
    uint32_t debounce_ms);

ButtonEvent button_event(
    ButtonState previous,
    ButtonState current);