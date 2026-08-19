#line 1 "/home/m/dev/esptoys/firmware/pomtoy/pomtoy.ino"
#include <Arduino.h>

#include "build_config.h"
#include "button.h"
#include "matrix.h"
#include "pomodoro.h"
#include "sound.h"
#include "status.h"
#include "sysinfo.h"
#include "ticker.h"

namespace
{

    constexpr uint8_t MAX_IDLE_REMINDERS = 6;

    struct AppState
    {
        TimerState timer;
        ButtonState button;
        TickerState ticker;
        uint16_t completed_pomodoros;
        uint32_t idle_reminder_count;
    };

    struct Inputs
    {
        ButtonState button;
        bool timeout;
    };

    struct Actions
    {
        bool play_start_tune;
        bool play_cancel_tune;
        bool play_finish_tune;
        uint8_t idle_reminder_count;
        bool play_tick;
    };

    struct Evaluation
    {
        AppState state;
        Actions actions;
    };

    AppState initial_app_state(uint32_t now_ms)
    {
        AppState state = {
            .timer = initial_state(),
            .button = initial_button_state(),
            .ticker = initial_ticker_state(),
            .completed_pomodoros = 0,
            .idle_reminder_count = 0};

        state.timer.started_at_ms = now_ms;

        return state;
    }

    AppState app;

    bool sysinfo_printed = false;

    bool read_button()
    {
        return digitalRead(BUTTON_PIN) == LOW;
    }

    Inputs read_inputs(
        const AppState &state,
        uint32_t now_ms)
    {
        const ButtonState button = update_button(
            state.button,
            read_button(),
            now_ms,
            BUTTON_DEBOUNCE_MS);

        return {
            .button = button,
            .timeout = is_finished(
                state.timer,
                now_ms)};
    }

    uint8_t work_progress_percent(
        const TimerState &timer,
        uint32_t now_ms)
    {
        if (timer.phase != Phase::Work)
        {
            return 100;
        }

        const uint32_t elapsed =
            now_ms - timer.started_at_ms;

        const uint32_t duration =
            phase_duration_ms(Phase::Work);

        if (elapsed >= duration)
        {
            return 100;
        }

        return static_cast<uint8_t>(
            elapsed * 100UL / duration);
    }

    Evaluation evaluate(
        const AppState &state,
        const Inputs &inputs,
        uint32_t now_ms)
    {
        AppState next = state;
        Actions actions{};

        next.button = inputs.button;

        Event event = Event::None;

        if (
            button_event(
                state.button,
                inputs.button) == ButtonEvent::Pressed)
        {
            event = Event::ButtonPressed;
        }
        else if (inputs.timeout)
        {
            event = Event::Timeout;
        }

        if (event != Event::None)
        {
            next.timer = transition(
                state.timer,
                event,
                now_ms);

            if (
                event == Event::ButtonPressed &&
                state.timer.phase == Phase::Idle &&
                next.timer.phase == Phase::Work)
            {
                actions.play_start_tune = true;
            }

            if (
                event == Event::ButtonPressed &&
                state.timer.phase == Phase::Work &&
                next.timer.phase == Phase::Idle)
            {
                actions.play_cancel_tune = true;
            }

            if (
                event == Event::Timeout &&
                state.timer.phase == Phase::Work &&
                next.timer.phase == Phase::Break)
            {
                ++next.completed_pomodoros;
                actions.play_finish_tune = true;
            }
        }

        const bool entered_idle =
            state.timer.phase != Phase::Idle &&
            next.timer.phase == Phase::Idle;

        const bool left_idle =
            state.timer.phase == Phase::Idle &&
            next.timer.phase != Phase::Idle;

        if (entered_idle)
        {
            next.timer.started_at_ms = now_ms;
            next.idle_reminder_count = 0;
        }

        if (left_idle)
        {
            next.idle_reminder_count = 0;
        }

        if (next.timer.phase == Phase::Idle)
        {
            const uint32_t idle_time =
                now_ms - next.timer.started_at_ms;

            const uint32_t reminder_count =
                idle_time / BREAK_DURATION_MS;

            if (reminder_count > next.idle_reminder_count)
            {
                next.idle_reminder_count =
                    reminder_count;

                actions.idle_reminder_count =
                    static_cast<uint8_t>(
                        min(
                            reminder_count,
                            static_cast<uint32_t>(
                                MAX_IDLE_REMINDERS)));

                Serial.printf(
                    "IDLE reminder_count=%lu, play=%u\n",
                    static_cast<unsigned long>(
                        reminder_count),
                    static_cast<unsigned>(
                        actions.idle_reminder_count));
            }
        }

        const bool ticker_active =
            next.timer.phase == Phase::Work;

        next.ticker = ::update_ticker(
            state.ticker,
            ticker_active,
            now_ms,
            TICK_INTERVAL_MS);

        actions.play_tick =
            ticker_triggered(
                state.ticker,
                next.ticker);

        return {
            .state = next,
            .actions = actions};
    }

    void apply_actions(
        const Actions &actions)
    {
        if (actions.play_start_tune)
        {
            play_start_tune();
        }

        if (actions.play_cancel_tune)
        {
            play_cancel_tune();
        }

        if (actions.play_finish_tune)
        {
            play_finish_tune();
        }

        for (
            uint8_t i = 0;
            i < actions.idle_reminder_count;
            ++i)
        {
            play_idle_reminder();
        }

        if (actions.play_tick)
        {
            play_tick();
        }
    }

    void write_outputs(
        const AppState &state,
        uint32_t now_ms)
    {
        const bool work =
            state.timer.phase == Phase::Work;

        const bool break_phase =
            state.timer.phase == Phase::Break;

        digitalWrite(
            RED_LED_PIN,
            work ? HIGH : LOW);

        digitalWrite(
            GREEN_LED_PIN,
            break_phase ? HIGH : LOW);

        matrix_update(
            state.completed_pomodoros,
            work_progress_percent(
                state.timer,
                now_ms));

        status_update(
            state.timer,
            state.button.stable_pressed,
            state.completed_pomodoros);
    }

} // namespace

#line 299 "/home/m/dev/esptoys/firmware/pomtoy/pomtoy.ino"
void setup();
#line 334 "/home/m/dev/esptoys/firmware/pomtoy/pomtoy.ino"
void loop();
#line 299 "/home/m/dev/esptoys/firmware/pomtoy/pomtoy.ino"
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

    app = initial_app_state(millis());

    Serial.println();
    Serial.println("Pomodoro");

    Serial.print("Device: ");
    Serial.println(DEVICE_ID);

    Serial.print("Debounce: ");
    Serial.print(BUTTON_DEBOUNCE_MS);
    Serial.println(" ms");

    Serial.println(
        "------------------- System Ready -------------------");

    play_welcome_tune();
}

void loop()
{
    const uint32_t now_ms = millis();

    const Inputs inputs =
        read_inputs(
            app,
            now_ms);

    const Evaluation result =
        evaluate(
            app,
            inputs,
            now_ms);

    app = result.state;

    apply_actions(
        result.actions);

    write_outputs(
        app,
        now_ms);

    if (
        !sysinfo_printed &&
        now_ms >= SYSINFO_DELAY_MS)
    {
        sysinfo_printed = true;
        print_sysinfo();
    }

    delay(1);
}
