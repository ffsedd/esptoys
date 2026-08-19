#line 1 "/home/m/dev/esptoys/firmware/pomtoy/ticker.h"
#pragma once

#include <cstdint>

struct TickerState
{
    uint32_t last_tick_ms;
    bool active;
};

TickerState initial_ticker_state();

TickerState update_ticker(
    TickerState state,
    bool active,
    uint32_t now_ms,
    uint32_t interval_ms);

bool ticker_triggered(
    TickerState previous,
    TickerState current);