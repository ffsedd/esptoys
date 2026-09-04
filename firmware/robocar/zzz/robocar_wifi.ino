#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>

// -----------------------------------------------------------------------------
// Wi-Fi access point
// -----------------------------------------------------------------------------

constexpr char AP_SSID[] = "RoboCar";
constexpr char AP_PASSWORD[] = "robocar123";

WebServer server(80);
WebSocketsServer web_socket(81);

// -----------------------------------------------------------------------------
// TB6612FNG
// -----------------------------------------------------------------------------

constexpr int STBY = 3;

// Motor A
constexpr int AIN1 = 4;
constexpr int AIN2 = 5;
constexpr int PWMA = 6;

// Motor B
constexpr int BIN1 = 7;
constexpr int BIN2 = 8;
constexpr int PWMB = 10;

// -----------------------------------------------------------------------------
// Motor state
// -----------------------------------------------------------------------------

constexpr int MAX_SPEED = 255;
constexpr uint32_t MOTOR_TIMEOUT_MS = 500;

int left_speed = 0;
int right_speed = 0;
uint32_t last_command_ms = 0;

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

    analogWrite(pwm, abs(speed));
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
// Web page
// -----------------------------------------------------------------------------

constexpr char HTML[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>RoboCar</title>

<style>
body {
    font-family: sans-serif;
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
    font-size: 30px;
    border-radius: 15px;
    border: none;
    touch-action: none;
}

.stop {
    background: #d33;
    color: white;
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
        ▲
    </button>

    <div></div>

    <button
        onpointerdown="start(-1, 1)"
        onpointerup="stop()"
        onpointercancel="stop()"
        onpointerleave="stop()">
        ◀
    </button>

    <button
        class="stop"
        onclick="stop()">
        ■
    </button>

    <button
        onpointerdown="start(1, -1)"
        onpointerup="stop()"
        onpointercancel="stop()"
        onpointerleave="stop()">
        ▶
    </button>

    <div></div>

    <button
        onpointerdown="start(-1, -1)"
        onpointerup="stop()"
        onpointercancel="stop()"
        onpointerleave="stop()">
        ▼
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
    {
        return;
    }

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
        200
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

// -----------------------------------------------------------------------------
// HTTP server
// -----------------------------------------------------------------------------

void handle_root()
{
    server.send(
        200,
        "text/html",
        HTML);
}

// -----------------------------------------------------------------------------
// WebSocket
// -----------------------------------------------------------------------------

void web_socket_event(
    uint8_t client,
    WStype_t type,
    uint8_t *payload,
    size_t length)
{
    if (type == WStype_CONNECTED)
    {
        Serial.printf(
            "WebSocket client %u connected\n",
            client);

        return;
    }

    if (type == WStype_DISCONNECTED)
    {
        Serial.printf(
            "WebSocket client %u disconnected\n",
            client);

        stop_motors();

        return;
    }

    if (type != WStype_TEXT)
    {
        return;
    }

    // Expected:
    // {"left":120,"right":120}

    String message =
        String(reinterpret_cast<char *>(payload))
        .substring(0, length);

    const int left_start =
        message.indexOf("\"left\":");

    const int right_start =
        message.indexOf("\"right\":");

    if (left_start < 0 || right_start < 0)
    {
        return;
    }

    const int left_begin =
        left_start + 7;

    const int right_begin =
        right_start + 8;

    const int left =
        message.substring(left_begin).toInt();

    const int right =
        message.substring(right_begin).toInt();

    set_motors(left, right);

    Serial.printf(
        "MOTOR L=%4d R=%4d\n",
        left_speed,
        right_speed);
}

// -----------------------------------------------------------------------------
// Setup
// -----------------------------------------------------------------------------

void setup()
{
    Serial.begin(115200);

    // Motor pins
    pinMode(STBY, OUTPUT);

    pinMode(AIN1, OUTPUT);
    pinMode(AIN2, OUTPUT);
    pinMode(PWMA, OUTPUT);

    pinMode(BIN1, OUTPUT);
    pinMode(BIN2, OUTPUT);
    pinMode(PWMB, OUTPUT);

    digitalWrite(STBY, HIGH);

    stop_motors();

    // Wi-Fi AP
    WiFi.mode(WIFI_AP);

    WiFi.softAP(
        AP_SSID,
        AP_PASSWORD);

    Serial.println();
    Serial.println("RoboCar Wi-Fi remote control");
    Serial.print("SSID: ");
    Serial.println(AP_SSID);
    Serial.print("IP:   ");
    Serial.println(WiFi.softAPIP());

    // HTTP server
    server.on(
        "/",
        HTTP_GET,
        handle_root);

    server.begin();

    // WebSocket server
    web_socket.begin();

    web_socket.onEvent(web_socket_event);

    Serial.println("HTTP server started");
    Serial.println("WebSocket server started");
}

// -----------------------------------------------------------------------------
// Main loop
// -----------------------------------------------------------------------------

void loop()
{
    server.handleClient();

    web_socket.loop();

    // Failsafe.
    if (
        (left_speed != 0 || right_speed != 0) &&
        millis() - last_command_ms > MOTOR_TIMEOUT_MS)
    {
        Serial.println("MOTOR TIMEOUT");
        stop_motors();
    }
}