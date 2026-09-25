#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <esp_task_wdt.h>
#include <driver/gpio.h>

#include "config.h"

// =============================================================================
// Web servers
// =============================================================================

WebServer server(80);
WebSocketsServer web_socket = WebSocketsServer(81);

// =============================================================================
// Motor
//
//             IN1   IN2
// FL          0      2
// RL          3      4
// FR          5      6
// RR         10      7
//
// DRV8833 SLEEP = GPIO8
//
// One LEDC channel per motor. On a direction change, the LEDC output moves
// between IN1 and IN2.
// =============================================================================

class Motor
{
public:
    Motor(const char* name, uint8_t in1, uint8_t in2)
        : name_(name), in1_(in1), in2_(in2), pwm_pin_(in1)
    {
    }

    // One-time GPIO/LEDC setup.
    bool begin()
    {
        pinMode(in1_, OUTPUT);
        pinMode(in2_, OUTPUT);

        digitalWrite(in1_, LOW);
        digitalWrite(in2_, LOW);

        if (!ledcAttach(in1_, PWM_FREQUENCY, PWM_RESOLUTION))
        {
            Serial.printf(
                "[PWM] ERROR: %s GPIO%u attach failed\n",
                name_,
                in1_
            );

            return false;
        }

        pwm_pin_ = in1_;
        direction_ = 0;

        ledcWrite(pwm_pin_, 0);

        Serial.printf(
            "[PWM] %s GPIO%u attached\n",
            name_,
            pwm_pin_
        );

        return true;
    }

    // speed:
    //   +255 = full forward
    //      0 = stopped
    //   -255 = full reverse
    //
    // DRV8833:
    //   Forward: IN1 = PWM, IN2 = LOW
    //   Reverse: IN1 = LOW, IN2 = PWM
    void setSpeed(int speed)
    {
        speed = constrain(speed, -MAX_SPEED, MAX_SPEED);

        if (speed == 0)
        {
            stop();
            return;
        }

        const int8_t new_direction = speed > 0 ? 1 : -1;
        const uint8_t new_pwm_pin = speed > 0 ? in1_ : in2_;
        const uint8_t duty = static_cast<uint8_t>(abs(speed));

        if (direction_ != new_direction)
        {
            if (!moveToPin(new_pwm_pin))
                return;

            direction_ = new_direction;
        }

        // Keep the inactive input LOW.
        digitalWrite(
            new_direction > 0 ? in2_ : in1_,
            LOW
        );

        ledcWrite(pwm_pin_, duty);
        pwm_ = duty;
    }

    // Electrical stop (coast):
    // PWM off, both inputs LOW.
    void stop()
    {
        ledcWrite(pwm_pin_, 0);

        digitalWrite(in1_, LOW);
        digitalWrite(in2_, LOW);

        direction_ = 0;
        pwm_ = 0;
    }

private:
    // Detach LEDC from the current input, force both inputs LOW for a dead
    // time, then attach LEDC to the new input.
    //
    // This prevents directly switching the DRV8833 from one direction
    // to the other.
    bool moveToPin(uint8_t new_pwm_pin)
    {
        if (pwm_pin_ == new_pwm_pin)
            return true;

        ledcWrite(pwm_pin_, 0);
        ledcDetach(pwm_pin_);

        pinMode(pwm_pin_, OUTPUT);
        digitalWrite(pwm_pin_, LOW);

        digitalWrite(in1_, LOW);
        digitalWrite(in2_, LOW);

        delay(MOTOR_DEAD_TIME_MS);

        if (!ledcAttach(
                new_pwm_pin,
                PWM_FREQUENCY,
                PWM_RESOLUTION))
        {
            Serial.printf(
                "[PWM] ERROR: %s GPIO%u reattach failed\n",
                name_,
                new_pwm_pin
            );

            // Fail safe.
            digitalWrite(in1_, LOW);
            digitalWrite(in2_, LOW);

            direction_ = 0;
            pwm_ = 0;

            return false;
        }

        pwm_pin_ = new_pwm_pin;

        ledcWrite(pwm_pin_, 0);

        return true;
    }

    const char* name_;

    uint8_t in1_;
    uint8_t in2_;

    // Pin currently carrying LEDC PWM.
    uint8_t pwm_pin_;

    uint8_t pwm_ = 0;

    // 1 = IN1 PWM
    // -1 = IN2 PWM
    // 0 = stopped
    int8_t direction_ = 0;
};

// =============================================================================
// Motors
// =============================================================================

Motor motors[MOTOR_COUNT] = {
    Motor("FL", FL_IN1, FL_IN2),
    Motor("RL", RL_IN1, RL_IN2),
    Motor("FR", FR_IN1, FR_IN2),
    Motor("RR", RR_IN1, RR_IN2),
};

int left_speed = 0;
int right_speed = 0;

uint32_t last_command_ms = 0;
uint32_t last_activity_ms = 0;

// =============================================================================
// DRV8833 power control
// =============================================================================

void wake_drv8833()
{
    digitalWrite(DRV8833_SLEEP_L, HIGH);
    digitalWrite(DRV8833_SLEEP_R, HIGH);
}

void sleep_drv8833()
{
    digitalWrite(DRV8833_SLEEP_L, LOW);
    digitalWrite(DRV8833_SLEEP_R, LOW);
}

// =============================================================================
// Motor group helpers
// =============================================================================

bool initialize_motors()
{
    bool ok = true;

    for (Motor& motor : motors)
        ok &= motor.begin();

    return ok;
}

void set_motors(int left, int right)
{
    left_speed = constrain(left, -MAX_SPEED, MAX_SPEED);
    right_speed = constrain(right, -MAX_SPEED, MAX_SPEED);

    for (uint8_t i : LEFT_MOTORS)
        motors[i].setSpeed(left_speed);

    for (uint8_t i : RIGHT_MOTORS)
        motors[i].setSpeed(right_speed);

    last_command_ms = millis();
}

void stop_motors()
{
    left_speed = 0;
    right_speed = 0;

    for (Motor& motor : motors)
        motor.stop();
}

// =============================================================================
// Deep sleep
// =============================================================================

void enter_deep_sleep()
{
    Serial.println();
    Serial.println("[POWER] 60s inactivity threshold reached.");
    Serial.println("[POWER] Stopping motors and putting DRV8833 to sleep...");

    stop_motors();
    sleep_drv8833();

    // Keep DRV8833_SLEEP LOW during deep sleep.
    gpio_hold_en((gpio_num_t)DRV8833_SLEEP_L);
    gpio_hold_en((gpio_num_t)DRV8833_SLEEP_R);
    gpio_deep_sleep_hold_en();

    // Close network services.
    web_socket.close();
    server.stop();

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    Serial.println("[POWER] Entering deep sleep...");
    Serial.flush();

    esp_deep_sleep_start();
}

// =============================================================================
// Web page
// =============================================================================

constexpr char HTML[] = R"rawliteral(
<!DOCTYPE html>
<html>

<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>RoboCar</title>

<style>

body {
    font-family: system-ui, -apple-system, BlinkMacSystemFont,
                 "Segoe UI", Roboto, sans-serif;
    text-align: center;
    margin: 20px;
    background: #222;
    color: white;
    user-select: none;
}

h1 {
    margin-bottom: 5px;
}

#status {
    margin: 15px;
    font-size: 18px;
}

.controls {
    display: grid;
    grid-template-columns: 100px 100px 100px;
    gap: 10px;
    justify-content: center;
}

button {
    width: 100px;
    height: 80px;
    border-radius: 15px;
    border: none;
    touch-action: none;
    background: #444;
    display: flex;
    align-items: center;
    justify-content: center;
    cursor: pointer;
}

button:active {
    background: #666;
}

.stop {
    background: #d33;
}

.stop:active {
    background: #f44;
}

.arrow-up {
    width: 0;
    height: 0;
    border-left: 14px solid transparent;
    border-right: 14px solid transparent;
    border-bottom: 24px solid white;
}

.arrow-down {
    width: 0;
    height: 0;
    border-left: 14px solid transparent;
    border-right: 14px solid transparent;
    border-top: 24px solid white;
}

.arrow-left {
    width: 0;
    height: 0;
    border-top: 14px solid transparent;
    border-bottom: 14px solid transparent;
    border-right: 24px solid white;
}

.arrow-right {
    width: 0;
    height: 0;
    border-top: 14px solid transparent;
    border-bottom: 14px solid transparent;
    border-left: 24px solid white;
}

.stop-sq {
    width: 22px;
    height: 22px;
    background: white;
    border-radius: 3px;
}

.speed {
    margin: 25px;
}

input {
    width: 250px;
}

</style>

</head>

<body>

<h1>RoboCar</h1>

<div id="status">Connecting...</div>

<div class="controls">

    <div></div>

    <button
        onpointerdown="start(1, 1)"
        onpointerup="stop()"
        onpointercancel="stop()"
        onpointerleave="stop()">
        <span class="arrow-up"></span>
    </button>

    <div></div>

    <button
        onpointerdown="start(-1, 1)"
        onpointerup="stop()"
        onpointercancel="stop()"
        onpointerleave="stop()">
        <span class="arrow-left"></span>
    </button>

    <button class="stop" onclick="stop()">
        <span class="stop-sq"></span>
    </button>

    <button
        onpointerdown="start(1, -1)"
        onpointerup="stop()"
        onpointercancel="stop()"
        onpointerleave="stop()">
        <span class="arrow-right"></span>
    </button>

    <div></div>

    <button
        onpointerdown="start(-1, -1)"
        onpointerup="stop()"
        onpointercancel="stop()"
        onpointerleave="stop()">
        <span class="arrow-down"></span>
    </button>

    <div></div>

</div>

<div class="speed">

    <label>
        Speed:
        <span id="speedValue">120</span>
    </label>

    <br>

    <input
        id="speed"
        type="range"
        min="0"
        max="255"
        value="120"
        oninput="updateSpeed()">

</div>

<script>

let socket = null;
let timer = null;

function connect()
{
    socket = new WebSocket(
        "ws://" + location.hostname + ":81/"
    );

    socket.onopen = function()
    {
        document.getElementById("status").textContent =
            "Connected";
    };

    socket.onclose = function()
    {
        document.getElementById("status").textContent =
            "Disconnected";

        clearInterval(timer);
        timer = null;

        setTimeout(connect, 1000);
    };

    socket.onerror = function()
    {
        document.getElementById("status").textContent =
            "Connection error";
    };
}

function updateSpeed()
{
    document.getElementById("speedValue").textContent =
        document.getElementById("speed").value;
}

function send(left, right)
{
    if (
        socket === null ||
        socket.readyState !== WebSocket.OPEN
    )
        return;

    const speed =
        Number(document.getElementById("speed").value);

    socket.send(
        JSON.stringify({
            left: left * speed,
            right: right * speed
        })
    );
}

function start(left, right)
{
    send(left, right);

    clearInterval(timer);

    timer = setInterval(
        function()
        {
            send(left, right);
        },
        100
    );
}

function stop()
{
    clearInterval(timer);
    timer = null;

    send(0, 0);
}

connect();

</script>

</body>

</html>
)rawliteral";

// =============================================================================
// HTTP server
// =============================================================================

void handle_root()
{
    server.send(200, "text/html", HTML);
}

// =============================================================================
// WebSocket event handler
// =============================================================================

void web_socket_event(
    uint8_t client,
    WStype_t type,
    uint8_t* payload,
    size_t length)
{
    if (type == WStype_CONNECTED)
    {
        Serial.printf(
            "WebSocket client %u connected\n",
            client
        );

        last_activity_ms = millis();

        return;
    }

    if (type == WStype_DISCONNECTED)
    {
        Serial.printf(
            "WebSocket client %u disconnected\n",
            client
        );

        // Safety: immediately stop.
        stop_motors();

        return;
    }

    if (type != WStype_TEXT)
        return;

    JsonDocument doc;

    DeserializationError error =
        deserializeJson(doc, payload, length);

    if (error)
    {
        Serial.print("JSON Parse Failed: ");
        Serial.println(error.c_str());

        return;
    }

    const int left = doc["left"] | 0;
    const int right = doc["right"] | 0;

    set_motors(left, right);

    // Reset inactivity timer while driving.
    if (left != 0 || right != 0)
        last_activity_ms = millis();

    Serial.printf(
        "MOTOR L=%4d R=%4d\n",
        left_speed,
        right_speed
    );
}

// =============================================================================
// Setup
// =============================================================================

void setup()
{
    Serial.begin(115200);

    delay(500);

    Serial.println();
    Serial.println("========================================");
    Serial.println("RoboCar 4WD + 2x DRV8833");
    Serial.println("4 LEDC channels / dynamic direction");
    Serial.println("========================================");

    // Release deep-sleep GPIO hold if waking from deep sleep.
    gpio_hold_dis((gpio_num_t)DRV8833_SLEEP_L);
    gpio_hold_dis((gpio_num_t)DRV8833_SLEEP_R);

    pinMode(DRV8833_SLEEP_L, OUTPUT);
    pinMode(DRV8833_SLEEP_R, OUTPUT);

    sleep_drv8833();

    if (!initialize_motors())
    {
        Serial.println();
        Serial.println("[ERROR] Motor PWM initialization failed.");

        sleep_drv8833();

        while (true)
            delay(1000);
    }

    wake_drv8833();

    Serial.println("[MOTOR] DRV8833 enabled.");

    stop_motors();

    last_command_ms = millis();
    last_activity_ms = millis();

    // =========================================================================
    // Wi-Fi Access Point
    // =========================================================================

    WiFi.mode(WIFI_AP);

    WiFi.softAP(
        AP_SSID,
        AP_PASSWORD
    );

    WiFi.setTxPower(WIFI_POWER_8_5dBm);

    // =========================================================================
    // Watchdog
    // =========================================================================

    esp_task_wdt_config_t twdt_config = {
        .timeout_ms = WDT_TIMEOUT_MS,
        .idle_core_mask = 0,
        .trigger_panic = true
    };

    esp_task_wdt_init(&twdt_config);
    esp_task_wdt_add(NULL);

    // =========================================================================
    // Status
    // =========================================================================

    Serial.println();
    Serial.println("RoboCar ready.");

    Serial.print("SSID: ");
    Serial.println(AP_SSID);

    Serial.print("IP:   ");
    Serial.println(WiFi.softAPIP());

    // =========================================================================
    // HTTP + WebSocket servers
    // =========================================================================

    server.on(
        "/",
        handle_root
    );

    server.begin();

    web_socket.begin();

    web_socket.onEvent(
        web_socket_event
    );
}

// =============================================================================
// Loop
// =============================================================================

void loop()
{
    esp_task_wdt_reset();

    server.handleClient();

    web_socket.loop();

    const uint32_t current_ms = millis();

    // =========================================================================
    // Motor command timeout
    //
    // If commands stop arriving for 500 ms while driving, stop the car.
    // =========================================================================

    if (
        current_ms - last_command_ms > MOTOR_TIMEOUT_MS &&
        (left_speed != 0 || right_speed != 0)
    )
    {
        stop_motors();
    }

    // =========================================================================
    // Deep sleep
    //
    // After 60 seconds without driving.
    // =========================================================================

    if (
        current_ms - last_activity_ms > DEEP_SLEEP_TIMEOUT_MS
    )
    {
        enter_deep_sleep();
    }
}