#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include <ArduinoJson.h>

// -----------------------------------------------------------------------------
// Wi-Fi access point
// -----------------------------------------------------------------------------
constexpr char AP_SSID[] = "RoboCar";
constexpr char AP_PASSWORD[] = "robocar123";

WebServer server(80);
WebSocketsServer web_socket = WebSocketsServer(81);

// -----------------------------------------------------------------------------
// TB6612FNG - Re-mapped to Safe ESP32-C3 Pins
// -----------------------------------------------------------------------------

// Motor A (Left)
constexpr int PWMA = 21;
constexpr int AIN1 = 10;
constexpr int AIN2 = 20;

constexpr int STBY = 0;

// Motor B (Right)
constexpr int BIN1 = 1;
constexpr int BIN2 = 7;
constexpr int PWMB = 6;

// -----------------------------------------------------------------------------
// Motor & Inactivity State
// -----------------------------------------------------------------------------
constexpr int MAX_SPEED = 255;
constexpr uint32_t MOTOR_TIMEOUT_MS = 500;
constexpr uint32_t DEEP_SLEEP_TIMEOUT_MS = 60000; // 60 Seconds Inactivity

int left_speed = 0;
int right_speed = 0;
uint32_t last_command_ms = 0;
uint32_t last_activity_ms = 0;

// -----------------------------------------------------------------------------
// Motor control
// -----------------------------------------------------------------------------
void motor(int in1, int in2, int pwm, int speed)
{
    speed = constrain(speed, -MAX_SPEED, MAX_SPEED);

    if (speed > 0)
    {
        digitalWrite(in1, HIGH);
        digitalWrite(in2, LOW);
    }
    else if (speed < 0)
    {
        digitalWrite(in1, LOW);
        digitalWrite(in2, HIGH);
    }
    else
    {
        digitalWrite(in1, LOW);
        digitalWrite(in2, LOW);
    }

    // Core 3.3.8 Safe PWM writing
    ledcWrite(pwm, abs(speed));
}

void set_motors(int left, int right)
{
    left_speed = constrain(left, -MAX_SPEED, MAX_SPEED);
    right_speed = constrain(right, -MAX_SPEED, MAX_SPEED);

    motor(AIN1, AIN2, PWMA, left_speed);
    motor(BIN1, BIN2, PWMB, right_speed);

    last_command_ms = millis();
}

void stop_motors()
{
    left_speed = 0;
    right_speed = 0;

    motor(AIN1, AIN2, PWMA, 0);
    motor(BIN1, BIN2, PWMB, 0);
}

// -----------------------------------------------------------------------------
// Power Management: Standby & Deep Sleep
// -----------------------------------------------------------------------------
void enter_deep_sleep()
{
    Serial.println("\n[POWER] 60s inactivity threshold reached.");
    Serial.println("[POWER] Setting TB6612FNG driver to STANDBY mode (STBY LOW)...");
    
    // Stop active PWM drive
    stop_motors();
    
    // Disable motor driver power output stage
    digitalWrite(STBY, LOW);
    
    // Flush network sessions & drop Wi-Fi radio
    web_socket.close();
    server.stop();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    
    Serial.println("[POWER] Entering Deep Sleep now...");
    Serial.flush();
    
    // Start ESP32 Deep Sleep
    esp_deep_sleep_start();
}

// -----------------------------------------------------------------------------
// Web page HTML (Bulletproof CSS Shapes - Zero Font Dependency)
// -----------------------------------------------------------------------------
constexpr char HTML[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>RoboCar</title>

<style>
body { 
    font-family: system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; 
    text-align: center; 
    margin: 20px; 
    background: #222; 
    color: white; 
    user-select: none; 
}
h1 { margin-bottom: 5px; }
#status { margin: 15px; font-size: 18px; }
.controls { display: grid; grid-template-columns: 100px 100px 100px; gap: 10px; justify-content: center; }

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
button:active { background: #666; }
.stop { background: #d33; }
.stop:active { background: #f44; }

/* Pure CSS Icons (Bypasses missing OS symbol fonts) */
.arrow-up { width: 0; height: 0; border-left: 14px solid transparent; border-right: 14px solid transparent; border-bottom: 24px solid white; }
.arrow-down { width: 0; height: 0; border-left: 14px solid transparent; border-right: 14px solid transparent; border-top: 24px solid white; }
.arrow-left { width: 0; height: 0; border-top: 14px solid transparent; border-bottom: 14px solid transparent; border-right: 24px solid white; }
.arrow-right { width: 0; height: 0; border-top: 14px solid transparent; border-bottom: 14px solid transparent; border-left: 24px solid white; }
.stop-sq { width: 22px; height: 22px; background: white; border-radius: 3px; }

.speed { margin: 25px; }
input { width: 250px; }
</style>

</head>
<body>
<h1>RoboCar</h1>
<div id="status">Connecting...</div>
<div class="controls">
    <div></div>
    <button onpointerdown="start(1, 1)" onpointerup="stop()" onpointercancel="stop()" onpointerleave="stop()"><span class="arrow-up"></span></button>
    <div></div>
    <button onpointerdown="start(-1, 1)" onpointerup="stop()" onpointercancel="stop()" onpointerleave="stop()"><span class="arrow-left"></span></button>
    <button class="stop" onclick="stop()"><span class="stop-sq"></span></button>
    <button onpointerdown="start(1, -1)" onpointerup="stop()" onpointercancel="stop()" onpointerleave="stop()"><span class="arrow-right"></span></button>
    <div></div>
    <button onpointerdown="start(-1, -1)" onpointerup="stop()" onpointercancel="stop()" onpointerleave="stop()"><span class="arrow-down"></span></button>
    <div></div>
</div>
<div class="speed">
    <label>Speed: <span id="speedValue">120</span></label><br>
    <input id="speed" type="range" min="0" max="255" value="120" oninput="updateSpeed()">
</div>
<script>
let socket = null;
let timer = null;
function connect() {
    socket = new WebSocket("ws://" + location.hostname + ":81/");
    socket.onopen = function() { document.getElementById("status").textContent = "Connected"; };
    socket.onclose = function() {
        document.getElementById("status").textContent = "Disconnected";
        clearInterval(timer); timer = null;
        setTimeout(connect, 1000);
    };
    socket.onerror = function() { document.getElementById("status").textContent = "Connection error"; };
}
function updateSpeed() { document.getElementById("speedValue").textContent = document.getElementById("speed").value; }
function send(left, right) {
    if (socket === null || socket.readyState !== WebSocket.OPEN) return;
    const speed = Number(document.getElementById("speed").value);
    socket.send(JSON.stringify({left: left * speed, right: right * speed}));
}
function start(left, right) {
    send(left, right);
    clearInterval(timer);
    timer = setInterval(function() { send(left, right); }, 200);
}
function stop() { clearInterval(timer); timer = null; send(0, 0); }
connect();
</script>
</body>
</html>
)rawliteral";

// -----------------------------------------------------------------------------
// HTTP server
// -----------------------------------------------------------------------------
void handle_root()
{
    server.send(200, "text/html", HTML);
}

// -----------------------------------------------------------------------------
// WebSocket Event Handler
// -----------------------------------------------------------------------------
void web_socket_event(uint8_t client, WStype_t type, uint8_t *payload, size_t length)
{
    if (type == WStype_CONNECTED)
    {
        Serial.printf("WebSocket client %u connected\n", client);
        last_activity_ms = millis();
        return;
    }

    if (type == WStype_DISCONNECTED)
    {
        Serial.printf("WebSocket client %u disconnected\n", client);
        stop_motors();
        return;
    }

    if (type == WStype_TEXT)
    {
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, payload, length);

        if (error) {
            Serial.print("JSON Parse Failed: ");
            Serial.println(error.c_str());
            return;
        }

        int left = doc["left"] | 0;
        int right = doc["right"] | 0;

        set_motors(left, right);

        // Reset sleep timer when non-zero driving command is sent
        if (left != 0 || right != 0) {
            last_activity_ms = millis();
        }

        Serial.printf("MOTOR L=%4d R=%4d\n", left_speed, right_speed);
    }
}

// -----------------------------------------------------------------------------
// Setup
// -----------------------------------------------------------------------------
void setup()
{
    Serial.begin(115200);
    delay(500);

    // Motor configurations
    pinMode(STBY, OUTPUT);
    pinMode(AIN1, OUTPUT);
    pinMode(AIN2, OUTPUT);
    pinMode(BIN1, OUTPUT);
    pinMode(BIN2, OUTPUT);
    
    // Core 3.3.8 explicit PWM Attachment wrappers
    ledcAttach(PWMA, 5000, 8);
    ledcAttach(PWMB, 5000, 8);

    digitalWrite(STBY, HIGH);
    stop_motors();

    // Reset inactivity timer on boot
    last_activity_ms = millis();

    // 1. Initialize Wi-Fi Access Point 
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);

    // 2. Lock the Wi-Fi hardware Tx Power to 8.5dBm for power stabilization
    WiFi.setTxPower(WIFI_POWER_8_5dBm);

    Serial.println("\nRoboCar Wi-Fi remote control ready.");
    Serial.printf("[POWER] Wi-Fi TX Power throttled to 8.5dBm for stability.\n");
    Serial.print("SSID: "); Serial.println(AP_SSID);
    Serial.print("IP:   "); Serial.println(WiFi.softAPIP());

    // Link Web Server Routes
    server.on("/", handle_root);
    server.begin();

    // Start WebSocket listener
    web_socket.begin();
    web_socket.onEvent(web_socket_event);
}

// -----------------------------------------------------------------------------
// Loop
// -----------------------------------------------------------------------------
void loop()
{
    server.handleClient();
    web_socket.loop();

    uint32_t current_ms = millis();

    // Safety timeout check: halts vehicle if device disconnects unexpectedly
    if ((current_ms - last_command_ms > MOTOR_TIMEOUT_MS) && (left_speed != 0 || right_speed != 0)) 
    {
        Serial.println("[SAFETY] Watchdog active: Packet frame delay. Stopping motors.");
        stop_motors();
    }
    
    // Deep sleep check: trigger after 60 seconds of inactivity
    if (current_ms - last_activity_ms > DEEP_SLEEP_TIMEOUT_MS)
    {
        enter_deep_sleep();
    }

    delay(2); // Yield brief execution slice to network background tasks
}