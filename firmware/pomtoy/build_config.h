#pragma once

#include <Arduino.h>

// DEVICE -----------------------------------------
constexpr char DEVICE_ID[] = "POMTOY";

// SYSTEM -----------------------------------------
constexpr uint8_t CPU_FREQ_MHZ = 20; // 20-160; min 80 for wifi

constexpr uint32_t STATUS_INTERVAL_MS = 2000;
constexpr uint32_t SYSINFO_DELAY_MS = 8 * 1000;

// TIMER -----------------------------------------
constexpr uint32_t WORK_DURATION_MS = 15 * 60 * 1000;
constexpr uint32_t BREAK_DURATION_MS = 5 * 60 * 1000;
// constexpr uint32_t WORK_DURATION_MS = 1 * 10 * 1000;
// constexpr uint32_t BREAK_DURATION_MS = 1 * 10 * 1000;

// PINS -----------------------------------------
constexpr uint8_t MATRIX_DIN_PIN = 10;
constexpr uint8_t MATRIX_CLK_PIN = 8;
constexpr uint8_t MATRIX_CS_PIN = 9;

constexpr uint8_t BUTTON_PIN = 4;

constexpr uint8_t BUZZER_PIN = 1;

constexpr uint8_t RED_LED_PIN = 5;
constexpr uint8_t GREEN_LED_PIN = 6;
constexpr uint8_t PIR_PIN = 3;
// SERIAL -----------------------------------------
constexpr uint32_t BAUDRATE = 115200;

// MATRIX -----------------------------------------
constexpr uint8_t MATRIX_INTENSITY = 0x04; // 0x00 - 0x0F
constexpr uint32_t MATRIX_INTERVAL_MS = 1000;

// BUTTON -----------------------------------------
constexpr uint32_t BUTTON_DEBOUNCE_MS = 100;

// TICKER -----------------------------------------
constexpr uint16_t TICK_FREQUENCY_HZ = 1000;
constexpr uint16_t TICK_DURATION_MS = 12;
constexpr uint32_t TICK_INTERVAL_MS = 1000;

// SOUND -----------------------------------------
constexpr uint16_t E4_HZ = 329;
constexpr uint16_t F4_HZ = 349;
constexpr uint16_t G4_HZ = 392;
constexpr uint16_t A4_HZ = 440;
constexpr uint16_t CS5_HZ = 554;
constexpr uint16_t CS6_HZ = 1108;
constexpr uint16_t E5_HZ = 659;
constexpr uint16_t A5_HZ = 880;

constexpr uint16_t NOTE_MS = 100;
constexpr uint16_t PAUSE_MS = 15;

constexpr uint8_t MAX_IDLE_REMINDERS = 3;

// PIR -----------------------------------------

constexpr uint32_t PIR_SLEEP_DELAY_MS = 1 * 10 * 1000;
