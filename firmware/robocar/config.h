#pragma once

#include <Arduino.h>


// =============================================================================
// Wi-Fi
// =============================================================================

constexpr char AP_SSID[] = "RoboCar1";
constexpr char AP_PASSWORD[] = "robocar123";



// =============================================================================
// Hardware pins
// =============================================================================

// DRV8833 SLEEP
constexpr uint8_t DRV8833_SLEEP_L = 8;
constexpr uint8_t DRV8833_SLEEP_R = 9;
// avoid PIN 9 - freezes board when connected
// avoid PIN 20,21 - not working

// Motors
constexpr uint8_t FL_IN1 = 4;
constexpr uint8_t FL_IN2 = 3;
// avoid PIN 2 - goes high during sleep

constexpr uint8_t RL_IN1 = 1;
constexpr uint8_t RL_IN2 = 0;

constexpr uint8_t FR_IN1 = 10;
constexpr uint8_t FR_IN2 = 7 ;

constexpr uint8_t RR_IN1 = 5;
constexpr uint8_t RR_IN2 = 6;

constexpr uint8_t MOTOR_COUNT = 4;

// Motor indexes
constexpr uint8_t FL = 0;
constexpr uint8_t RL = 1;
constexpr uint8_t FR = 2;
constexpr uint8_t RR = 3;

constexpr uint8_t LEFT_MOTORS[] = {FL, RL};
constexpr uint8_t RIGHT_MOTORS[] = {FR, RR};

// =============================================================================
// Watchdog / safety
// =============================================================================

constexpr uint32_t WDT_TIMEOUT_MS = 2000;
constexpr uint32_t MOTOR_TIMEOUT_MS = 500;
constexpr uint32_t DEEP_SLEEP_TIMEOUT_MS = 60000;

// =============================================================================
// Motor control
// =============================================================================

constexpr int MAX_SPEED = 255;

constexpr uint32_t PWM_FREQUENCY = 4000;
constexpr uint8_t PWM_RESOLUTION = 8;

// Time during which both DRV8833 inputs are LOW before reversing.
constexpr uint16_t MOTOR_DEAD_TIME_MS = 5;

