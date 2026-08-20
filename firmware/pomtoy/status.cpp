#include "status.h"
#include "build_config.h"
#include <Arduino.h>

namespace
{

    const char *phase_name(Phase phase)
    {
        switch (phase)
        {
        case Phase::Idle:
            return "IDLE";

        case Phase::Work:
            return "WORK";

        case Phase::Break:
            return "BREAK";
        }

        return "UNKNOWN";
    }

    void format_duration(
        uint32_t duration_ms,
        char *buffer,
        size_t size)
    {
        const uint32_t total_seconds =
            duration_ms / 1000;

        const uint32_t minutes =
            total_seconds / 60;

        const uint32_t seconds =
            total_seconds % 60;

        snprintf(
            buffer,
            size,
            "%02lu:%02lu",
            static_cast<unsigned long>(minutes),
            static_cast<unsigned long>(seconds));
    }

    void print(
        const TimerState &state,
        bool button_pressed,
        bool pir_active,
        uint16_t completed_pomodoros)
    {
        const uint32_t now_ms = millis();

        char remaining[8] = "00:00";
        char elapsed[8] = "00:00";

        const uint32_t elapsed_ms =
            now_ms - state.started_at_ms;

        if (state.phase != Phase::Idle)
        {
            const uint32_t duration =
                phase_duration_ms(state.phase);

            const uint32_t remaining_ms =
                elapsed_ms >= duration
                    ? 0
                    : duration - elapsed_ms;

            format_duration(
                remaining_ms,
                remaining,
                sizeof(remaining));

            format_duration(
                elapsed_ms,
                elapsed,
                sizeof(elapsed));
        }
        else
        {
            format_duration(
                elapsed_ms,
                elapsed,
                sizeof(elapsed));
        }

        const float cpu_temperature =
            temperatureRead();

        Serial.printf(
            "%02lu:%02lu:%02lu  "
            "POMO=%u  "
            "PHASE=%-5s  "
            "REMAIN=%s  "
            "ELAPSED=%s  "
            "BTN=%d  "
            "PIR=%d  "
            "CPU=%.1fC\n",
            static_cast<unsigned long>(
                (now_ms / 3600000UL) % 24),
            static_cast<unsigned long>(
                (now_ms / 60000UL) % 60),
            static_cast<unsigned long>(
                (now_ms / 1000UL) % 60),
            static_cast<unsigned int>(
                completed_pomodoros),
            phase_name(state.phase),
            remaining,
            elapsed,
            button_pressed ? 1 : 0,
            pir_active ? 1 : 0,
            cpu_temperature);
    }

} // namespace

void status_update(
    const TimerState &state,
    bool button_pressed,
    bool pir_active,
    uint16_t completed_pomodoros)
{
    static uint32_t last_ms = UINT32_MAX;

    const uint32_t now_ms = millis();

    if (
        last_ms != UINT32_MAX &&
        now_ms - last_ms < STATUS_INTERVAL_MS)
    {
        return;
    }

    last_ms = now_ms;

    print(
        state,
        button_pressed,
        pir_active,
        completed_pomodoros);
}