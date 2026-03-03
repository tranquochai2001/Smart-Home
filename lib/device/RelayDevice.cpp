// RelayDevice.cpp
#include "../device/Device.h"
#include "../mqtt/MqttClient.h"

class RelayDevice : public Device {
private:
    uint8_t _pin;

public:
    RelayDevice(const String& name, const String& commandTopic, 
                const String& stateTopic, uint8_t pin)
        : Device(name, commandTopic, stateTopic), _pin(pin) {}

    void setup() override {
        pinMode(_pin, OUTPUT);
        digitalWrite(_pin, LOW);
        _state = false;
        Serial.println("[RELAY] " + _name + " initialized on pin " + String(_pin));
    }

    void handleCommand(const String& payload) override {
        String cmd = payload;
        cmd.toUpperCase();
        
        if (cmd == "ON") {
            _state = true;
            digitalWrite(_pin, HIGH);
            Serial.println("[RELAY] " + _name + " turned ON");
        } else if (cmd == "OFF") {
            _state = false;
            digitalWrite(_pin, LOW);
            Serial.println("[RELAY] " + _name + " turned OFF");
        } else {
            Serial.println("[RELAY] " + _name + " received invalid command: " + payload);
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