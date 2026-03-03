// LedDevice.cpp
#include "../device/Device.h"
#include "../mqtt/MqttClient.h"

class LedDevice : public Device {
private:
    uint8_t _pin;

public:
    LedDevice(const String& name, const String& commandTopic, 
              const String& stateTopic, uint8_t pin)
        : Device(name, commandTopic, stateTopic), _pin(pin) {}

    void setup() override {
        pinMode(_pin, OUTPUT);
        digitalWrite(_pin, HIGH);
        _state = false;
        Serial.println("[LED] " + _name + " initialized on pin " + String(_pin));
    }

    void handleCommand(const String& payload) override {
        String cmd = payload;
        cmd.toUpperCase();
        
        if (cmd == "ON") {
            _state = true;
            digitalWrite(_pin, LOW);
            Serial.println("[LED] " + _name + "-Pin:"+ _pin + " turned ON");
        } else if (cmd == "OFF") {
            _state = false;
            digitalWrite(_pin, HIGH);
            Serial.println("[LED] " + _name + "-Pin:"+ _pin + " turned OFF");
        } else {
            Serial.println("[LED] " + _name + " received invalid command: " + payload);
            return;
        }
        
        publishState();
    }

    void publishState() override {
        if (_mqttClient && _mqttClient->isConnected()) {
            String state = _state ? "ON" : "OFF";
            _mqttClient->publish(_stateTopic, state, true);
        }
    }
};