#pragma once

#include <Arduino.h>

// DEVICE -----------------------------------------
constexpr char DEVICE_ID[] = "ROBOCAR1";

// SYSTEM -----------------------------------------
constexpr uint8_t CPU_FREQ_MHZ = 20; // 20-160; min 80 for wifi

constexpr uint32_t STATUS_INTERVAL_MS = 2000;
constexpr uint32_t SYSINFO_DELAY_MS = 8 * 1000;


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


