#include <Arduino.h>
#include "../core/App.h"
#include "../config/Config.h"

// Device implementations
#include "../device/LedDevice.cpp"
#include "../device/FanDevice.cpp"
#include "../device/LockDevice.cpp"

// Sensor implementations
#include "../sensor/DHTSensor.cpp"
#include "../sensor/MQ2Sensor.cpp"
#include "../sensor/IRSensor.cpp"
// RFID and UART
#include "../rfid/RFIDAuthenticator.cpp"
#include "../uart/UARTProtocol.cpp"

// Global app instance
App* app = nullptr;
RFIDAuthenticator* rfidAuth = nullptr;
UARTProtocol* uartComm = nullptr;
IRSensor* irLiving = nullptr;
Device* ledLiving = nullptr;
DHTSensor* dhtLiving = nullptr;
DHTSensor* dhtBedroom = nullptr;
MQ2Sensor* mq2Living = nullptr;

void setup() {
    // Create application
    app = new App();
    
    // Get registry for device/sensor registration
    DeviceRegistry* registry = app->getRegistry();
    
    // ========================================
    // Register Actuator Devices
    // ========================================
    // Living Room LED
    ledLiving = new LedDevice(
        "Living Room LED",
        TOPIC_LED_LIVING_SET,
        TOPIC_LED_LIVING_STATE,
        PIN_LED_LIVING
    );
    registry->addDevice(ledLiving);
    
    // Bedroom LED
    registry->addDevice(new LedDevice(
        "Bedroom LED",
        TOPIC_LED_BEDROOM_SET,
        TOPIC_LED_BEDROOM_STATE,
        PIN_LED_BEDROOM
    ));
    
    // Kitchen LED
    registry->addDevice(new LedDevice(
        "Kitchen LED",
        TOPIC_LED_KITCHEN_SET,
        TOPIC_LED_KITCHEN_STATE,
        PIN_LED_KITCHEN
    ));
    
    // Kitchen Fan
    registry->addDevice(new FanDevice(
        "Kitchen Fan",
        TOPIC_FAN_KITCHEN_SET,
        TOPIC_FAN_KITCHEN_STATE,
        PIN_FAN_KITCHEN
    ));
    
    // Front Door Lock
    registry->addDevice(new LockDevice(
        "Front Door Lock",
        TOPIC_LOCK_SET,
        TOPIC_LOCK_STATE,
        PIN_LOCK
    ));
    
    // ========================================
    // Register Sensors
    // ========================================
    // Living Room DHT22
    dhtLiving = new DHTSensor(
        "Living Room DHT",
        PIN_DHT_LIVING,
        DHT_TYPE,
        TOPIC_DHT_LR_TEMP,
        TOPIC_DHT_LR_HUMI,
        SENSOR_UPDATE_INTERVAL_MS
    );
    registry->addSensor(dhtLiving);
    
    // Bedroom DHT22
    dhtBedroom = new DHTSensor(
        "Bedroom DHT",
        PIN_DHT_BEDROOM,
        DHT_TYPE,
        TOPIC_DHT_BR_TEMP,
        TOPIC_DHT_BR_HUMI,
        SENSOR_UPDATE_INTERVAL_MS
    );
    registry->addSensor(dhtBedroom);
    
    // Living Room MQ2 Gas Sensor
    mq2Living = new MQ2Sensor(
        "Living Room Gas Sensor",
        PIN_MQ2_ADC,
        MQ2_THRESHOLD,
        TOPIC_MQ2_LR_PPM,
        TOPIC_MQ2_LR_ALARM,
        SENSOR_UPDATE_INTERVAL_MS
    );
    registry->addSensor(mq2Living);
    
    // Living Room IR Sensor
    irLiving = new IRSensor(
        "Living Room IR",
        PIN_IR_LIVING,
        "",
        200
    );
    registry->addSensor(irLiving);
    
    // Setup IR callbacks for automatic LED control
    irLiving->onMotionDetected([]() {
        Serial.println("[APP] Motion detected - turning on living room LED");
        if (ledLiving) {
            ledLiving->handleCommand("ON");
        }
    });
    
    // Initialize application
    app->begin();
    
    // ========================================
    // Initialize RFID Authenticator
    // ========================================
    rfidAuth = new RFIDAuthenticator(
        PIN_RFID_SS,
        PIN_RFID_RST,
        PIN_BUZZER,
        TOPIC_RFID_SCAN,
        TOPIC_RFID_RESULT,
        RFID_SCAN_INTERVAL_MS
    );
    rfidAuth->begin();
    rfidAuth->setMqttClient(app->getMqttClient());
    
    // Setup RFID callbacks
    rfidAuth->onAuthSuccess([](const String& uid, const String& role) {
        Serial.println("[APP] RFID Auth SUCCESS - Unlocking door");
        // Publish unlock command
        app->getMqttClient()->publish(TOPIC_LOCK_SET, "UNLOCK", false);
    });
    
    rfidAuth->onAuthFailed([](const String& uid) {
        Serial.println("[APP] RFID Auth FAILED for: " + uid);
    });
    
    // ========================================
    // Initialize UART Communication
    // ========================================
    uartComm = new UARTProtocol(&Serial2, 5000);
    uartComm->begin(UART_BAUD_RATE);
    
    // Register UART command handler
    uartComm->onCommand([](UARTCommand cmd, uint8_t* data, uint8_t len) {
        switch (cmd) {
            case CMD_LED_CONTROL:
                if (len >= 2) {
                    DeviceID dev = (DeviceID)data[0];
                    bool state = data[1] != 0;
                    String topic;
                    
                    if (dev == DEV_LED_LIVING) topic = TOPIC_LED_LIVING_SET;
                    else if (dev == DEV_LED_BEDROOM) topic = TOPIC_LED_BEDROOM_SET;
                    else if (dev == DEV_LED_KITCHEN) topic = TOPIC_LED_KITCHEN_SET;
                    
                    if (topic.length() > 0 && app->getMqttClient()) {
                        app->getMqttClient()->publish(topic, state ? "ON" : "OFF", false);
                    }
                }
                break;
                
            case CMD_FAN_CONTROL:
                if (len >= 2 && app->getMqttClient()) {
                    bool state = data[1] != 0;
                    app->getMqttClient()->publish(TOPIC_FAN_KITCHEN_SET, state ? "ON" : "OFF", false);
                }
                break;
                
            case CMD_HEARTBEAT:
                uartComm->sendAck();
                break;
        }
    });
    
    Serial.println("\n[APP] All systems initialized!");
}

void loop() {
    app->loop();
    
    // RFID authentication loop
    if (rfidAuth) {
        rfidAuth->loop();
    }
    
    // UART communication loop
    if (uartComm) {
        uartComm->loop();
        
        // Periodically send system status
        static unsigned long lastStatusUpdate = 0;
        if (millis() - lastStatusUpdate >= 10000) {
            lastStatusUpdate = millis();
            
            // Send WiFi status
            WiFiManager* wifi = app->getWiFiManager();
            if (wifi) {
                uartComm->sendWiFiState(wifi->isConnected(), wifi->getIpAddress());
            }
            
            // Send MQTT status
            MqttClient* mqtt = app->getMqttClient();
            if (mqtt) {
                uartComm->sendMQTTState(mqtt->isConnected());
            }
            
            // Send sensor data
            if (dhtLiving) {
                uartComm->sendDHTData(dhtLiving->getTemperature(), 
                                     dhtLiving->getHumidity(), 0x01);
            }
            
            if (dhtBedroom) {
                uartComm->sendDHTData(dhtBedroom->getTemperature(), 
                                     dhtBedroom->getHumidity(), 0x02);
            }
            
            if (mq2Living) {
                uartComm->sendMQ2Data(mq2Living->getPPM(), mq2Living->isAlarm());
            }
            
            // Send system status
            uint32_t freeHeap = ESP.getFreeHeap();
            uint32_t uptime = millis() / 1000;
            uartComm->sendSystemStatus(0, freeHeap, uptime);
        }
    }
}