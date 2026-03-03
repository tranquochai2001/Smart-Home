// MQ2Sensor.cpp
#include "../sensor/Sensor.h"
#include "../mqtt/MqttClient.h"

class MQ2Sensor : public Sensor {
private:
    uint8_t _pin;
    int _ppm;
    bool _alarm;
    int _threshold;
    String _ppmTopic;
    String _alarmTopic;
    
    static const uint8_t BUFFER_SIZE = 10;
    int _ppmBuffer[BUFFER_SIZE];
    uint8_t _bufferIndex;
    uint8_t _validReadings;
    
    int _minPPM;
    int _maxPPM;
    int _maxPPMChange;
    
    uint8_t _alarmCounter;
    static const uint8_t ALARM_THRESHOLD_COUNT = 3;
    
    bool _isWarmedUp;
    unsigned long _warmupStartTime;
    static const unsigned long WARMUP_TIME = 60000;

public:
    MQ2Sensor(const String& name, uint8_t pin, int threshold,
              const String& ppmTopic, const String& alarmTopic,
              unsigned long updateInterval = 5000,
              int minPPM = 0, int maxPPM = 1000, int maxPPMChange = 200)
        : Sensor(name, updateInterval), _pin(pin), _ppm(0), _alarm(false),
          _threshold(threshold), _ppmTopic(ppmTopic), _alarmTopic(alarmTopic),
          _bufferIndex(0), _validReadings(0),
          _minPPM(minPPM), _maxPPM(maxPPM), _maxPPMChange(maxPPMChange),
          _alarmCounter(0), _isWarmedUp(false), _warmupStartTime(0) {
        for (uint8_t i = 0; i < BUFFER_SIZE; i++) {
            _ppmBuffer[i] = 0;
        }
    }

    void setup() override {
        pinMode(_pin, INPUT);
        _warmupStartTime = millis();
        Serial.println("[MQ2] " + _name + " initialized on pin " + String(_pin));
        Serial.println("[MQ2] " + _name + " warming up (60s)...");
    }

    bool isWarmedUp() {
        if (!_isWarmedUp) {
            if (millis() - _warmupStartTime >= WARMUP_TIME) {
                _isWarmedUp = true;
                Serial.println("[MQ2] " + _name + " warmup complete");
            }
        }
        return _isWarmedUp;
    }

    bool isValidRange(int value, int minVal, int maxVal) {
        return value >= minVal && value <= maxVal;
    }

    bool isValidChange(int newValue, int oldValue, int maxChange) {
        if (_validReadings == 0) return true;
        return abs(newValue - oldValue) <= maxChange;
    }

    bool filterGarbageData(int rawValue, int ppm) {
        if (rawValue < 0 || rawValue > 4095) {
            Serial.println("[MQ2] " + _name + " ADC value out of range: " + String(rawValue));
            return false;
        }
        
        if (!isValidRange(ppm, _minPPM, _maxPPM)) {
            Serial.println("[MQ2] " + _name + " PPM out of range: " + String(ppm));
            return false;
        }
        
        if (_validReadings > 0) {
            if (!isValidChange(ppm, _ppm, _maxPPMChange)) {
                Serial.println("[MQ2] " + _name + " PPM change too large: " + String(abs(ppm - _ppm)));
                return false;
            }
        }
        
        return true;
    }

    int calculateMean(int buffer[], uint8_t size) {
        long sum = 0;
        uint8_t count = 0;
        
        for (uint8_t i = 0; i < size; i++) {
            sum += buffer[i];
            count++;
        }
        
        return (count > 0) ? (sum / count) : 0;
    }

    bool checkAlarmDebounced(int ppm) {
        if (ppm > _threshold) {
            _alarmCounter++;
            if (_alarmCounter >= ALARM_THRESHOLD_COUNT) {
                _alarmCounter = ALARM_THRESHOLD_COUNT;
                return true;
            }
        } else {
            if (_alarmCounter > 0) {
                _alarmCounter--;
            }
        }
        return _alarm;
    }

    void read() override {
        if (!isWarmedUp()) {
            Serial.println("[MQ2] " + _name + " still warming up...");
            return;
        }
        
        int rawValue = analogRead(_pin);
        int rawPPM = map(rawValue, 0, 4095, 0, 1000);
        
        if (!filterGarbageData(rawValue, rawPPM)) {
            Serial.println("[MQ2] " + _name + " garbage data filtered");
            return;
        }
        
        _ppmBuffer[_bufferIndex] = rawPPM;
        _bufferIndex = (_bufferIndex + 1) % BUFFER_SIZE;
        
        if (_validReadings < BUFFER_SIZE) {
            _validReadings++;
        }
        
        int filteredPPM = calculateMean(_ppmBuffer, _validReadings);
        _ppm = filteredPPM;
        
        bool previousAlarm = _alarm;
        _alarm = checkAlarmDebounced(_ppm);
        
        if (_alarm != previousAlarm) {
            Serial.print("[MQ2] " + _name + " ALARM ");
            Serial.println(_alarm ? "TRIGGERED" : "CLEARED");
        }
        
        Serial.print("[MQ2] " + _name + " Raw=");
        Serial.print(rawValue);
        Serial.print(" (");
        Serial.print(rawPPM);
        Serial.print("ppm) | Filtered=");
        Serial.print(_ppm);
        Serial.print("ppm | Alarm=");
        Serial.println(_alarm ? "ON" : "OFF");
    }

    void publish() override {
        if (!_mqttClient || !_mqttClient->isConnected()) {
            return;
        }
        
        if (!_isWarmedUp) {
            Serial.println("[MQ2] " + _name + " not ready to publish");
            return;
        }
        
        if (_validReadings < 5) {
            Serial.println("[MQ2] " + _name + " waiting for more readings");
            return;
        }
        
        _mqttClient->publish(_ppmTopic, String(_ppm), false);
        _mqttClient->publish(_alarmTopic, _alarm ? "ON" : "OFF", false);
    }
    
    int getPPM() const { return _ppm; }
    bool isAlarm() const { return _alarm; }
};