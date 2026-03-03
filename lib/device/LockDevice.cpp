// LockDevice.cpp
#include "../device/Device.h"
#include "../mqtt/MqttClient.h"
#include "../config/Config.h"

class LockDevice : public Device {
private:
    uint8_t _pin;
    unsigned long _unlockTime;
    unsigned long _autoLockDelay;
    bool _autoLockEnabled;

public:
    LockDevice(const String& name, const String& commandTopic, 
               const String& stateTopic, uint8_t pin,
               unsigned long autoLockDelay = LOCK_AUTO_LOCK_DELAY_MS)
        : Device(name, commandTopic, stateTopic), _pin(pin),
          _unlockTime(0), _autoLockDelay(autoLockDelay), _autoLockEnabled(true) {}

    void setup() override {
        pinMode(_pin, OUTPUT);
        digitalWrite(_pin, LOW);
        _state = false; // false = locked, true = unlocked
        Serial.println("[LOCK] " + _name + " initialized on pin " + String(_pin));
        Serial.println("[LOCK] Auto-lock delay: " + String(_autoLockDelay / 1000) + " seconds");
    }

    void handleCommand(const String& payload) override {
        String cmd = payload;
        cmd.toUpperCase();
        
        if (cmd == "UNLOCK" || cmd == "ON") {
            unlock();
        } else if (cmd == "LOCK" || cmd == "OFF") {
            lock();
        } else {
            Serial.println("[LOCK] " + _name + " received invalid command: " + payload);
            return;
        }
    }

    void unlock() {
        _state = true;
        digitalWrite(_pin, HIGH);
        _unlockTime = millis();
        Serial.println("[LOCK] " + _name + " UNLOCKED (auto-lock in " + 
                      String(_autoLockDelay / 1000) + "s)");
        publishState();
    }

    void lock() {
        _state = false;
        digitalWrite(_pin, LOW);
        _unlockTime = 0;
        Serial.println("[LOCK] " + _name + " LOCKED");
        publishState();
    }

    void loop() {
        // Check for auto-lock
        if (_state && _autoLockEnabled && _unlockTime > 0) {
            if (millis() - _unlockTime >= _autoLockDelay) {
                Serial.println("[LOCK] " + _name + " Auto-locking...");
                lock();
            }
        }
    }

    void publishState() override {
        if (_mqttClient && _mqttClient->isConnected()) {
            String state = _state ? "UNLOCKED" : "LOCKED";
            _mqttClient->publish(_stateTopic, state, true);
        }
    }

    void setAutoLockDelay(unsigned long delayMs) {
        _autoLockDelay = delayMs;
        Serial.println("[LOCK] Auto-lock delay set to " + String(delayMs / 1000) + " seconds");
    }

    void enableAutoLock(bool enable) {
        _autoLockEnabled = enable;
        Serial.println("[LOCK] Auto-lock " + String(enable ? "ENABLED" : "DISABLED"));
    }
};