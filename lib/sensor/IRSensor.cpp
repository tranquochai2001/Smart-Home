// IRSensor.cpp
#include "../sensor/Sensor.h"
#include "../mqtt/MqttClient.h"

class IRSensor : public Sensor {
private:
    uint8_t _pin;
    bool _motionDetected;
    bool _lastState;
    String _motionTopic;
    
    void (*_onMotionDetected)();
    void (*_onMotionCleared)();

public:
    IRSensor(const String& name, uint8_t pin, const String& motionTopic,
             unsigned long updateInterval = 200)
        : Sensor(name, updateInterval), _pin(pin), _motionDetected(false),
          _lastState(false), _motionTopic(motionTopic),
          _onMotionDetected(nullptr), _onMotionCleared(nullptr) {}

    void setup() override {
        pinMode(_pin, INPUT);
        Serial.println("[IR] " + _name + " initialized on pin " + String(_pin));
    }

    void read() override {
        _motionDetected = digitalRead(_pin) == HIGH;
        
        // Detect state change
        if (_motionDetected != _lastState) {
            _lastState = _motionDetected;
            
            Serial.print("[IR] " + _name + " Motion ");
            Serial.println(_motionDetected ? "DETECTED" : "CLEARED");
            
            // Trigger callbacks
            if (_motionDetected && _onMotionDetected) {
                _onMotionDetected();
            } else if (!_motionDetected && _onMotionCleared) {
                _onMotionCleared();
            }
            
            // Publish immediately on state change
            // publish();
        }
    }

    void publish() override {
        if (!_mqttClient || !_mqttClient->isConnected()) {
            return;
        }
        
        // _mqttClient->publish(_motionTopic, _motionDetected ? "ON" : "OFF", false);
    }
    
    // Callback setters
    void onMotionDetected(void (*callback)()) {
        _onMotionDetected = callback;
    }
    
    void onMotionCleared(void (*callback)()) {
        _onMotionCleared = callback;
    }
    
    // Getters
    bool isMotionDetected() const {
        return _motionDetected;
    }
};