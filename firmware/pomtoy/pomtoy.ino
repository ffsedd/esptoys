#include <Arduino.h>

#include "build_config.h"
#include "button.h"
#include "matrix.h"
#include "pomodoro.h"
#include "sound.h"
#include "status.h"
#include "ticker.h"
#include "sysinfo.h"

namespace
{

    struct AppState
    {
        TimerState timer;
        ButtonState button;
        TickerState ticker;
        uint16_t completed_pomodoros;
    };

    AppState initial_app_state()
    {
        return {
            .timer = initial_state(),
            .button = initial_button_state(),
            .ticker = initial_ticker_state(),
            .completed_pomodoros = 0};
    }

    AppState app = initial_app_state();

    uint32_t last_status_ms = 0;
    uint32_t last_matrix_ms = 0;

    bool read_button()
    {
        return digitalRead(BUTTON_PIN) == LOW;
    }

    Event read_event(uint32_t now_ms)
    {
        const ButtonState previous = app.button;

        app.button = update_button(
            app.button,
            read_button(),
            now_ms,
            BUTTON_DEBOUNCE_MS);

        if (
            button_event(previous, app.button) ==
            ButtonEvent::Pressed)
        {
            return Event::ButtonPressed;
        }

        if (is_finished(app.timer, now_ms))
        {
            return Event::Timeout;
        }

        return Event::None;
    }

    void update_leds()
    {
        const bool work = app.timer.phase == Phase::Work;
        const bool break_phase = app.timer.phase == Phase::Break;

        digitalWrite(RED_LED_PIN, work ? HIGH : LOW);
        digitalWrite(GREEN_LED_PIN, break_phase ? HIGH : LOW);
    }

    void handle_event(
        Event event,
        uint32_t now_ms)
    {
        if (event == Event::None)
        {
            return;
        }

        const TimerState previous =
            app.timer;

        app.timer = transition(
            app.timer,
            event,
            now_ms);

        if (
            event == Event::ButtonPressed &&
            previous.phase == Phase::Idle &&
            app.timer.phase == Phase::Work)
        {
            play_start_tune();
        }

        if (
            event == Event::ButtonPressed &&
            previous.phase == Phase::Work &&
            app.timer.phase == Phase::Idle)
        {
            play_cancel_tune();
        }

        if (
            event == Event::Timeout &&
            previous.phase == Phase::Work &&
            app.timer.phase == Phase::Break)
        {
            ++app.completed_pomodoros;

            matrix_show(
                app.completed_pomodoros,
                0);

            play_finish_tune();
        }
    }

    void update_ticker(uint32_t now_ms)
    {
        const bool active =
            app.timer.phase == Phase::Work;

        const TickerState previous =
            app.ticker;

        app.ticker = ::update_ticker(
            app.ticker,
            active,
            now_ms,
            TICK_INTERVAL_MS);

        if (ticker_triggered(
                previous,
                app.ticker))
        {
            play_tick();
        }
    }

    uint8_t work_progress_percent(
        uint32_t now_ms)
    {
        if (app.timer.phase != Phase::Work)
        {
            return 100;
        }

        const uint32_t elapsed =
            now_ms - app.timer.started_at_ms;

        const uint32_t duration =
            phase_duration_ms(Phase::Work);

        if (elapsed >= duration)
        {
            return 100;
        }

        return static_cast<uint8_t>(
            elapsed * 100UL / duration);
    }
} // namespace

void setup()
{
    Serial.begin(BAUDRATE);

    setCpuFrequencyMhz(CPU_FREQ_MHZ);
    delay(300);

    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(RED_LED_PIN, OUTPUT);
    pinMode(GREEN_LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, LOW);

    matrix_init();
    matrix_show(app.completed_pomodoros, 0);

    Serial.println();
    Serial.println("Pomodoro");

    Serial.print("Device: ");
    Serial.println(DEVICE_ID);

    Serial.print("Debounce: ");
    Serial.print(BUTTON_DEBOUNCE_MS);
    Serial.println(" ms");

    Serial.println("------------------- System Ready -------------------");
    play_welcome_tune();
}

// Add a tracker near your other timing variables
uint32_t boot_sysinfo_ms = 0;
bool sysinfo_printed = false;

void loop()
{
    const uint32_t now_ms = millis();

    // Wait for serial - Run once after 8 seconds without blocking boot
    if (!sysinfo_printed && now_ms >= 8000)
    {
        sysinfo_printed = true;
        print_sysinfo();
    }

    handle_event(
        read_event(now_ms),
        now_ms);

    update_leds();

    update_ticker(now_ms);

    if (now_ms - last_matrix_ms >= 1000)
    {
        last_matrix_ms = now_ms;

        matrix_show(
            app.completed_pomodoros,
            work_progress_percent(now_ms));
    }

    if (now_ms - last_status_ms >= 1000)
    {
        last_status_ms = now_ms;

        print_status(
            app.timer,
            now_ms,
            app.button.stable_pressed,
            app.completed_pomodoros);
    }

    delay(1); // a little power saving? no effect at 20MHz?
}