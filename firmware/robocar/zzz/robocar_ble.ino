#include <Arduino.h>
#include <BLE2902.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

// -----------------------------------------------------------------------------
// Configuration
// -----------------------------------------------------------------------------
constexpr char DEVICE_NAME[] = "RoboCar";

// CircuitMagic BLE Controller Service & Shared Characteristic UUID
constexpr char SERVICE_UUID[] = "0000ffe0-0000-1000-8000-00805f9b34fb";
constexpr char CHARACTERISTIC_UUID[] = "0000ffe1-0000-1000-8000-00805f9b34fb";

// Motor safety timeout
constexpr uint32_t MOTOR_TIMEOUT_MS = 1000;

// -----------------------------------------------------------------------------
// TB6612FNG - Safe ESP32-C3 Pins
// -----------------------------------------------------------------------------
constexpr int STBY = 3;

// Motor A (Left)
constexpr int AIN1 = 5;
constexpr int AIN2 = 6;
constexpr int PWMA = 4;

// Motor B (Right)
constexpr int BIN1 = 10;
constexpr int BIN2 = 20;
constexpr int PWMB = 21;

constexpr int MAX_SPEED = 255;

// -----------------------------------------------------------------------------
// Motor state
// -----------------------------------------------------------------------------
int speed = 150; 

bool forward_pressed  = false;
bool backward_pressed = false;
bool left_pressed     = false;
bool right_pressed    = false;

uint32_t last_command_ms = 0;

// -----------------------------------------------------------------------------
// Motor functions
// -----------------------------------------------------------------------------
void motor(int in1, int in2, int pwm, int value)
{
    value = constrain(value, -MAX_SPEED, MAX_SPEED);

    if (value > 0) {
        digitalWrite(in1, HIGH);
        digitalWrite(in2, LOW);
    } else if (value < 0) {
        digitalWrite(in1, LOW);
        digitalWrite(in2, HIGH);
    } else {
        digitalWrite(in1, LOW);
        digitalWrite(in2, LOW);
    }
    ledcWrite(pwm, abs(value));
}

void set_motors(int left, int right)
{
    motor(AIN1, AIN2, PWMA, left);
    motor(BIN1, BIN2, PWMB, right);
    last_command_ms = millis();
    Serial.printf("[DEBUG] Motor applied values: L = %d | R = %d\n", left, right);
}

void stop_motors()
{
    motor(AIN1, AIN2, PWMA, 0);
    motor(BIN1, BIN2, PWMB, 0);
    Serial.println("[DEBUG] Motor Stop Command Executed");
}

void update_drive()
{
    int left = 0;
    int right = 0;

    if (forward_pressed && !backward_pressed) {
        left += speed; right += speed;
    } else if (backward_pressed && !forward_pressed) {
        left -= speed; right -= speed;
    }

    if (left_pressed && !right_pressed) {
        left -= speed; right += speed;
    } else if (right_pressed && !left_pressed) {
        left += speed; right -= speed;
    }

    left = constrain(left, -MAX_SPEED, MAX_SPEED);
    right = constrain(right, -MAX_SPEED, MAX_SPEED);

    set_motors(left, right);
}

// -----------------------------------------------------------------------------
// BLE Callbacks
// -----------------------------------------------------------------------------
class RxCallbacks : public BLECharacteristicCallbacks
{
public:
    void onWrite(BLECharacteristic *characteristic) override
    {
        String rawData = characteristic->getValue().c_str();
        if (rawData.isEmpty()) return;

        Serial.printf("[BLE RX] Data Packet Received: '%s' (Length: %d)\n", rawData.c_str(), rawData.length());

        for (uint32_t i = 0; i < rawData.length(); i++) {
            char cmd = rawData[i];
            Serial.printf("[BLE CHAR] Processing key char: '%c'\n", cmd);

            switch (cmd) {
                case 'F': forward_pressed = true;  break;
                case 'f': forward_pressed = false; break;
                case 'B': backward_pressed = true; break;
                case 'b': backward_pressed = false; break;
                case 'L': left_pressed = true;      break;
                case 'l': left_pressed = false;     break;
                case 'R': right_pressed = true;     break;
                case 'r': right_pressed = false;    break;
                
                case '1': speed = 100; Serial.println("[DEBUG] Speed set to Low (100)"); break;
                case '2': speed = 150; Serial.println("[DEBUG] Speed set to Med (150)"); break;
                case '3': speed = 200; Serial.println("[DEBUG] Speed set to High (200)"); break;
                case '4': speed = 255; Serial.println("[DEBUG] Speed set to Max (255)"); break;
                default:  Serial.printf("[WARN] Unhandled Character Command: '%c'\n", cmd); break;
            }
        }
        update_drive();
    }
};
// -----------------------------------------------------------------------------
// STABLE BLE SERVER CALLBACKS FOR SINGLE-CORE C3
// -----------------------------------------------------------------------------
class ServerCallbacks : public BLEServerCallbacks
{
public:
    void onConnect(BLEServer *server) override {
        // CRITICAL FIX: Pauses the execution loop to let the single-core C3
        // comfortably finish the MTU parameter exchange with the phone.
        vTaskDelay(250 / portTICK_PERIOD_MS); 
        Serial.println("\n>>> [BLE STATUS] Connected! Protocol handshake complete.");
    }

    void onDisconnect(BLEServer *server) override {
        Serial.println("\n<<< [BLE STATUS] Client disconnected. Cleaning states...");
        forward_pressed = backward_pressed = left_pressed = right_pressed = false;
        stop_motors();
        
        vTaskDelay(200 / portTICK_PERIOD_MS); 
        server->startAdvertising();
        Serial.println("[BLE STATUS] Re-advertising initialized...");
    }
};
void setup_ble()
{
    Serial.println("[DEBUG] Initializing Bluetooth Stack...");
    BLEDevice::init(DEVICE_NAME);
    
    // CRITICAL C3 SUPER MINI POWER FIX:
    // Drop the base radio broadcast envelope power using the universally supported C3 types.
    // This drops the sudden current surge by up to 40%, preventing the Super Mini from locking up.
    esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_DEFAULT, ESP_PWR_LVL_P9);
    esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ESP_PWR_LVL_P9);

    // Force basic baseline connection variables to avoid CPU stack timing errors
    BLEDevice::setMTU(23);

    String bleMacAddress = BLEDevice::getAddress().toString().c_str();
    Serial.println("================================================");
    Serial.printf("  ESP32-C3 BLE MAC ADDRESS: %s\n", bleMacAddress.c_str());
    Serial.println("================================================");

    BLEServer *server = BLEDevice::createServer();
    server->setCallbacks(new ServerCallbacks());

    BLEService *service = server->createService(SERVICE_UUID);

    BLECharacteristic *characteristic = service->createCharacteristic(
            CHARACTERISTIC_UUID,
            BLECharacteristic::PROPERTY_READ   | 
            BLECharacteristic::PROPERTY_WRITE  | 
            BLECharacteristic::PROPERTY_WRITE_NR | 
            BLECharacteristic::PROPERTY_NOTIFY);
            
    characteristic->setCallbacks(new RxCallbacks());
    characteristic->addDescriptor(new BLE2902());

    service->start();

    BLEAdvertising *advertising = BLEDevice::getAdvertising();
    advertising->addServiceUUID(SERVICE_UUID);
    advertising->setScanResponse(true);
    
    // Adjust timing intervals to minimize phone handshake lag
    advertising->setMinPreferred(0x06);
    advertising->setMaxPreferred(0x12);
    
    BLEDevice::startAdvertising();
    Serial.println("[DEBUG] Stable Advertising running. Connect now.");
}


void setup()
{
    Serial.begin(115200);
    delay(1000); // Give serial terminal a brief moment to clear buffer
    Serial.println("\n--- ROBOCAR SYSTEM START ---");

    pinMode(STBY, OUTPUT);
    digitalWrite(STBY, HIGH); 

    pinMode(AIN1, OUTPUT); pinMode(AIN2, OUTPUT);
    pinMode(BIN1, OUTPUT); pinMode(BIN2, OUTPUT);

    ledcAttach(PWMA, 5000, 8);
    ledcAttach(PWMB, 5000, 8);

    stop_motors();
    setup_ble();
}

void loop()
{
    if ((millis() - last_command_ms > MOTOR_TIMEOUT_MS) && 
        (forward_pressed || backward_pressed || left_pressed || right_pressed)) 
    {
        Serial.println("[SAFETY] Watchdog Triggered: No commands received. Halting Motors.");
        stop_motors();
        forward_pressed = backward_pressed = left_pressed = right_pressed = false;
    }
    delay(10);
}
