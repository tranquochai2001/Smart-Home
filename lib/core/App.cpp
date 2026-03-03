// App.cpp
#include "App.h"
#include "../config/Config.h"

App::App() {
    // Initialize network layer
    _wifiManager = new WiFiManager(WIFI_SSID, WIFI_PASSWORD, WIFI_RECONNECT_INTERVAL_MS);
    
    // Initialize MQTT layer
    _mqttClient = new MqttClient(MQTT_BROKER, MQTT_PORT, MQTT_USER, 
                                 MQTT_PASSWORD, MQTT_CLIENT_ID, 
                                 MQTT_RECONNECT_INTERVAL_MS);
    
    // Initialize device registry
    _registry = new DeviceRegistry();
    _registry->setMqttClient(_mqttClient);
}

App::~App() {
    delete _registry;
    delete _mqttClient;
    delete _wifiManager;
}

void App::begin() {
    Serial.begin(115200);
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    
    Serial.println("\n\n========================================");
    Serial.println("    ESP32 Smart Home System");
    Serial.println("========================================\n");
    
    // Connect to WiFi
    _wifiManager->begin();
    
    // Wait for WiFi connection
    while (!_wifiManager->isConnected()) {
        Serial.println("[App] Waiting for WiFi...");
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    
    // Initialize MQTT
    _mqttClient->begin();
    
    // Wait for MQTT connection
    unsigned long mqttWaitStart = millis();
    while (!_mqttClient->isConnected() && (millis() - mqttWaitStart < 10000)) {
        _mqttClient->loop();
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
    
    // Setup all devices and sensors
    _registry->setupAll();
    
    Serial.println("\n[App] System ready!");
    Serial.println("========================================\n");
}

void App::loop() {
    // Network layer
    _wifiManager->loop();
    
    // MQTT layer
    _mqttClient->loop();
    
    // Device updates (for auto-lock, etc.)
    _registry->updateDevices();
    
    // Sensor updates
    _registry->updateSensors();
    
    // Small yield to prevent watchdog issues
    vTaskDelay(10 / portTICK_PERIOD_MS);
}