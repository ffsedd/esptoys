#line 1 "/home/m/dev/esptoys/firmware/pomtoy/ticker.cpp"
#include "ticker.h"

TickerState initial_ticker_state()
{
    return {
        .last_tick_ms = 0,
        .active = false};
}

TickerState update_ticker(
    TickerState state,
    bool active,
    uint32_t now_ms,
    uint32_t interval_ms)
{
    if (!active)
    {
        return {
            .last_tick_ms = now_ms,
            .active = false};
    }

    if (!state.active)
    {
        return {
            .last_tick_ms = now_ms,
            .active = true};
    }

    if (now_ms - state.last_tick_ms < interval_ms)
    {
        return state;
    }

    return {
        .last_tick_ms = now_ms,
        .active = true};
}

bool ticker_triggered(
    TickerState previous,
    TickerState current)
{
    return (
        current.active &&
        current.last_tick_ms != previous.last_tick_ms);
}