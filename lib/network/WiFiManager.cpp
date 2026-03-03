// WiFiManager.cpp
#include "WiFiManager.h"

WiFiManager::WiFiManager(const String& ssid, const String& password, unsigned long reconnectInterval)
    : _ssid(ssid), _password(password), _reconnectInterval(reconnectInterval),
      _lastReconnectAttempt(0), _connected(false) {}

void WiFiManager::begin() {
    Serial.println("[WiFi] Connecting to " + _ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(_ssid.c_str(), _password.c_str());
    
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 20000) {
        Serial.print(".");
        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        _connected = true;
        Serial.println("\n[WiFi] Connected! IP: " + WiFi.localIP().toString());
    } else {
        Serial.println("\n[WiFi] Connection failed");
        _connected = false;
    }
}

void WiFiManager::loop() {
    if (WiFi.status() == WL_CONNECTED) {
        if (!_connected) {
            _connected = true;
            Serial.println("[WiFi] Reconnected! IP: " + WiFi.localIP().toString());
        }
        return;
    }
    
    // Connection lost
    if (_connected) {
        _connected = false;
        Serial.println("[WiFi] Connection lost");
    }
    
    // Try to reconnect
    unsigned long now = millis();
    if (now - _lastReconnectAttempt >= _reconnectInterval) {
        _lastReconnectAttempt = now;
        Serial.println("[WiFi] Attempting reconnection...");
        WiFi.disconnect();
        WiFi.begin(_ssid.c_str(), _password.c_str());
    }
}

bool WiFiManager::isConnected() const {
    return _connected && (WiFi.status() == WL_CONNECTED);
}

String WiFiManager::getIpAddress() const {
    return WiFi.localIP().toString();
}