#include <Arduino.h>

// DRV8833 Sleep/Enable Pin
constexpr int DRV8833_SLEEP = 10;

// Motor IN1 Pins (PWM Driven)
constexpr int FL_IN1 = 5;
constexpr int RL_IN1 = 20;
constexpr int FR_IN1 = 0;
constexpr int RR_IN1 = 3;

// Motor IN2 Pins (Direction Control)
constexpr int FL_IN2 = 6;
constexpr int RL_IN2 = 21;
constexpr int FR_IN2 = 1;
constexpr int RR_IN2 = 4;

// Track active test stage
int test_step = 0;
unsigned long last_step_time = 0;
constexpr unsigned long STEP_DURATION_MS = 1500;

void stop_all() {
    // Zero out PWM channels
    ledcWrite(FL_IN1, 0);
    ledcWrite(RL_IN1, 0);
    ledcWrite(FR_IN1, 0);
    ledcWrite(RR_IN1, 0);

    // Set direction pins LOW
    digitalWrite(FL_IN2, LOW);
    digitalWrite(RL_IN2, LOW);
    digitalWrite(FR_IN2, LOW);
    digitalWrite(RR_IN2, LOW);
}

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println("=========================================");
    Serial.println("  4WD Full Individual & All-Motor Test   ");
    Serial.println("=========================================");

    // Enable motor driver
    pinMode(DRV8833_SLEEP, OUTPUT);
    digitalWrite(DRV8833_SLEEP, HIGH);

    // Set direction pins as standard digital outputs
    pinMode(FL_IN2, OUTPUT);
    pinMode(RL_IN2, OUTPUT);
    pinMode(FR_IN2, OUTPUT);
    pinMode(RR_IN2, OUTPUT);

    // Staggered PWM frequencies (from your working setup)
    ledcAttach(FL_IN1, 500, 8);
    ledcAttach(RL_IN1, 1000, 8);
    ledcAttach(FR_IN1, 2000, 8);
    ledcAttach(RR_IN1, 4000, 8);

    stop_all();
    Serial.println("Starting sequential motor checks...\n");
}

void loop() {
    unsigned long current_time = millis();

    if (current_time - last_step_time >= STEP_DURATION_MS) {
        last_step_time = current_time;
        stop_all(); // Always stop briefly between steps

        switch (test_step) {
            case 0:
                Serial.println("[1/6] Front-Left FORWARD");
                ledcWrite(FL_IN1, 220);
                break;

            case 1:
                Serial.println("[2/6] Rear-Left FORWARD");
                ledcWrite(RL_IN1, 220);
                break;

            case 2:
                Serial.println("[3/6] Front-Right FORWARD");
                ledcWrite(FR_IN1, 220);
                break;

            case 3:
                Serial.println("[4/6] Rear-Right FORWARD");
                ledcWrite(RR_IN1, 200);
                break;

            case 4:
                Serial.println("[5/6] ALL MOTORS FORWARD");
                ledcWrite(FL_IN1, 220);
                ledcWrite(RL_IN1, 220);
                ledcWrite(FR_IN1, 220);
                ledcWrite(RR_IN1, 200);
                break;

            case 5:
                Serial.println("[6/6] STOPPED");
                // Handled by stop_all()
                break;
        }

        test_step = (test_step + 1) % 6;
    }

    yield(); // Keep CPU & Watchdogs happy
}