#include <Arduino.h>

#include "build_config.h"
#include "sound.h"

namespace
{

    constexpr uint32_t LETSGO_INTERVAL_MS =
        5UL * 60UL * 1000UL;

    void play_note(
        uint16_t frequency_hz,
        uint16_t duration_ms)
    {
        tone(
            BUZZER_PIN,
            frequency_hz,
            duration_ms);

        delay(
            duration_ms +
            PAUSE_MS);
    }

} // namespace

void play_tick()
{
    tone(
        BUZZER_PIN,
        TICK_FREQUENCY_HZ,
        TICK_DURATION_MS);
}

void play_start_tune()
{
    play_note(E4_HZ, NOTE_MS);
    play_note(A4_HZ, NOTE_MS);
    play_note(CS5_HZ, NOTE_MS);
    play_note(E5_HZ, NOTE_MS *2);
}

void play_finish_tune()
{
    // A major arpeggio.
    play_note(A4_HZ, NOTE_MS);
    play_note(CS5_HZ, NOTE_MS);
    play_note(E5_HZ, NOTE_MS);
    play_note(A5_HZ, NOTE_MS);

    // Resolution.
    delay(NOTE_MS + PAUSE_MS);
    play_note(CS5_HZ, NOTE_MS);

    tone(
        BUZZER_PIN,
        A5_HZ,
        NOTE_MS * 6);
}

void play_cancel_tune()
{
    play_note(A4_HZ, NOTE_MS);
    play_note(G4_HZ, NOTE_MS);
    play_note(F4_HZ, NOTE_MS);
    play_note(E4_HZ, NOTE_MS * 3);
}

void play_welcome_tune()
{
    play_note(A4_HZ, NOTE_MS);
    play_note(E5_HZ, NOTE_MS);
    play_note(A4_HZ, NOTE_MS);
    play_note(A4_HZ, NOTE_MS);
}

void play_letsgo_reminder()
{
    static uint32_t last_ms = 0;

    const uint32_t now_ms = millis();

    if (now_ms - last_ms < LETSGO_INTERVAL_MS)
    {
        return;
    }

    last_ms = now_ms;

    play_note(A4_HZ, NOTE_MS);
    play_note(E5_HZ, NOTE_MS);
    play_note(A4_HZ, NOTE_MS);
    play_note(E5_HZ, NOTE_MS);
    play_note(A4_HZ, NOTE_MS);
    play_note(E5_HZ, NOTE_MS);
}
