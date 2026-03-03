// WiFiManager.h
#ifndef WIFIMANAGER_H
#define WIFIMANAGER_H

#include <WiFi.h>
#include <Arduino.h>

class WiFiManager {
private:
    String _ssid;
    String _password;
    unsigned long _lastReconnectAttempt;
    unsigned long _reconnectInterval;
    bool _connected;

public:
    WiFiManager(const String& ssid, const String& password, unsigned long reconnectInterval = 5000);
    void begin();
    void loop();
    bool isConnected() const;
    String getIpAddress() const;
};

#endif // WIFIMANAGER_H