#line 1 "/home/m/dev/esptoys/firmware/pomtoy/matrix.cpp"
#include "matrix.h"

#include <Arduino.h>

#include "build_config.h"

namespace
{

    constexpr uint8_t REG_DIGIT0 = 0x01;
    constexpr uint8_t REG_SCAN_LIMIT = 0x0B;
    constexpr uint8_t REG_SHUTDOWN = 0x0C;
    constexpr uint8_t REG_DISPLAY_TEST = 0x0F;
    constexpr uint8_t REG_INTENSITY = 0x0A;

    constexpr uint8_t MATRIX_SIZE = 8;
    constexpr uint8_t MAX_POMODOROS = 56;

    void send_byte(uint8_t value)
    {
        shiftOut(
            MATRIX_DIN_PIN,
            MATRIX_CLK_PIN,
            MSBFIRST,
            value);
    }

    void write_register(
        uint8_t reg,
        uint8_t value)
    {
        digitalWrite(
            MATRIX_CS_PIN,
            LOW);

        send_byte(reg);
        send_byte(value);

        digitalWrite(
            MATRIX_CS_PIN,
            HIGH);
    }

    void show_matrix(
        const uint8_t rows[MATRIX_SIZE])
    {
        for (uint8_t row = 0; row < MATRIX_SIZE; ++row)
        {
            // Physical matrix rows are vertically reversed.
            const uint8_t physical_row =
                MATRIX_SIZE - 1 - row;

            write_register(
                REG_DIGIT0 + physical_row,
                rows[row]);
        }
    }

    void clear_matrix()
    {
        constexpr uint8_t EMPTY_ROWS[MATRIX_SIZE] = {
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00};

        show_matrix(EMPTY_ROWS);
    }

    uint8_t progress_pattern(
        uint8_t progress_percent)
    {
        if (progress_percent >= 100)
        {
            return 0x00;
        }

        if (progress_percent == 0)
        {
            return 0xFF;
        }

        const uint8_t remaining =
            static_cast<uint8_t>(
                8U - (progress_percent * 8U / 100U));

        if (remaining == 0)
        {
            return 0x00;
        }

        return static_cast<uint8_t>(
            0xFFU << (8U - remaining));
    }

    void show(
        uint16_t completed_pomodoros,
        uint8_t work_progress_percent)
    {
        uint8_t rows[MATRIX_SIZE] = {
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00};

        // Rows 0-6: completed pomodoros.
        const uint16_t completed =
            completed_pomodoros > MAX_POMODOROS
                ? MAX_POMODOROS
                : completed_pomodoros;

        for (uint16_t index = 0; index < completed; ++index)
        {
            const uint8_t row =
                static_cast<uint8_t>(index / 8);

            const uint8_t column =
                static_cast<uint8_t>(index % 8);

            rows[row] |=
                static_cast<uint8_t>(
                    1U << column);
        }

        // Row 7: work progress countdown.
        rows[7] =
            progress_pattern(work_progress_percent);

        show_matrix(rows);
    }

} // namespace

void matrix_init()
{
    pinMode(
        MATRIX_DIN_PIN,
        OUTPUT);

    pinMode(
        MATRIX_CLK_PIN,
        OUTPUT);

    pinMode(
        MATRIX_CS_PIN,
        OUTPUT);

    digitalWrite(
        MATRIX_CS_PIN,
        HIGH);

    write_register(
        REG_SHUTDOWN,
        0x01);

    write_register(
        REG_DISPLAY_TEST,
        0x00);

    write_register(
        REG_SCAN_LIMIT,
        0x07);

    write_register(
        REG_INTENSITY,
        MATRIX_INTENSITY);

    clear_matrix();
}

void matrix_update(
    uint16_t completed_pomodoros,
    uint8_t work_progress_percent)
{
    static uint32_t last_ms = 0;

    const uint32_t now_ms = millis();

    if (now_ms - last_ms < MATRIX_INTERVAL_MS)
    {
        return;
    }

    last_ms = now_ms;

    show(
        completed_pomodoros,
        work_progress_percent);
}