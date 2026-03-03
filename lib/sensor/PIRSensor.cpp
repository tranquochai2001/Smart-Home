// PIRSensor.cpp
#include "../sensor/Sensor.h"
#include "../mqtt/MqttClient.h"

class PIRSensor : public Sensor {
private:
    uint8_t _pin;
    bool _motionDetected;
    bool _lastState;
    String _motionTopic;

public:
    PIRSensor(const String& name, uint8_t pin, const String& motionTopic,
              unsigned long updateInterval = 500) // Fast polling for motion
        : Sensor(name, updateInterval), _pin(pin), _motionDetected(false),
          _lastState(false), _motionTopic(motionTopic) {}

    void setup() override {
        pinMode(_pin, INPUT);
        Serial.println("[PIR] " + _name + " initialized on pin " + String(_pin));
    }

    void read() override {
        _motionDetected = digitalRead(_pin) == HIGH;
        
        // Only log and publish on state change
        if (_motionDetected != _lastState) {
            _lastState = _motionDetected;
            Serial.print("[PIR] " + _name + " Motion ");
            Serial.println(_motionDetected ? "DETECTED" : "CLEARED");
            publish();
        }
    }

    void publish() override {
        if (!_mqttClient || !_mqttClient->isConnected()) {
            return;
        }
        
        _mqttClient->publish(_motionTopic, _motionDetected ? "ON" : "OFF", false);
    }
};