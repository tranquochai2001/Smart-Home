// DHTSensor.cpp
#include "../sensor/Sensor.h"
#include "../mqtt/MqttClient.h"
#include <DHT.h>

class DHTSensor : public Sensor {
private:
    DHT _dht;
    uint8_t _pin;
    uint8_t _type;
    float _temperature;
    float _humidity;
    String _tempTopic;
    String _humiTopic;
    
    // Filter configuration
    static const uint8_t BUFFER_SIZE = 5;
    float _tempBuffer[BUFFER_SIZE];
    float _humiBuffer[BUFFER_SIZE];
    uint8_t _bufferIndex;
    uint8_t _validReadings;
    
    // Valid range thresholds
    float _minTemp;
    float _maxTemp;
    float _minHumi;
    float _maxHumi;
    float _maxTempChange;
    float _maxHumiChange;

public:
    DHTSensor(const String& name, uint8_t pin, uint8_t type,
              const String& tempTopic, const String& humiTopic,
              unsigned long updateInterval = 5000,
              float minTemp = -40.0, float maxTemp = 80.0,
              float minHumi = 0.0, float maxHumi = 100.0,
              float maxTempChange = 5.0, float maxHumiChange = 10.0)
        : Sensor(name, updateInterval), _dht(pin, type), _pin(pin), _type(type),
          _temperature(0), _humidity(0), _tempTopic(tempTopic), _humiTopic(humiTopic),
          _bufferIndex(0), _validReadings(0),
          _minTemp(minTemp), _maxTemp(maxTemp),
          _minHumi(minHumi), _maxHumi(maxHumi),
          _maxTempChange(maxTempChange), _maxHumiChange(maxHumiChange) {
        for (uint8_t i = 0; i < BUFFER_SIZE; i++) {
            _tempBuffer[i] = NAN;
            _humiBuffer[i] = NAN;
        }
    }

    void setup() override {
        _dht.begin();
        Serial.println("[DHT] " + _name + " initialized on pin " + String(_pin));
    }

    bool isValidRange(float value, float minVal, float maxVal) {
        return !isnan(value) && value >= minVal && value <= maxVal;
    }

    bool isValidChange(float newValue, float oldValue, float maxChange) {
        if (isnan(oldValue)) return true;
        return abs(newValue - oldValue) <= maxChange;
    }

    bool filterGarbageData(float temp, float humi) {
        if (isnan(temp) || isnan(humi)) {
            Serial.println("[DHT] " + _name + " NaN detected");
            return false;
        }
        
        if (!isValidRange(temp, _minTemp, _maxTemp)) {
            Serial.println("[DHT] " + _name + " Temperature out of range: " + String(temp));
            return false;
        }
        
        if (!isValidRange(humi, _minHumi, _maxHumi)) {
            Serial.println("[DHT] " + _name + " Humidity out of range: " + String(humi));
            return false;
        }
        
        if (_validReadings > 0) {
            if (!isValidChange(temp, _temperature, _maxTempChange)) {
                Serial.println("[DHT] " + _name + " Temperature change too large: " + String(abs(temp - _temperature)));
                return false;
            }
            
            if (!isValidChange(humi, _humidity, _maxHumiChange)) {
                Serial.println("[DHT] " + _name + " Humidity change too large: " + String(abs(humi - _humidity)));
                return false;
            }
        }
        
        return true;
    }

    float calculateMean(float buffer[], uint8_t size) {
        float sum = 0;
        uint8_t count = 0;
        
        for (uint8_t i = 0; i < size; i++) {
            if (!isnan(buffer[i])) {
                sum += buffer[i];
                count++;
            }
        }
        
        return (count > 0) ? (sum / count) : NAN;
    }

    void read() override {
        float rawTemp = _dht.readTemperature();
        float rawHumi = _dht.readHumidity();
        
        if (!filterGarbageData(rawTemp, rawHumi)) {
            Serial.println("[DHT] " + _name + " garbage data filtered");
            return;
        }
        
        _tempBuffer[_bufferIndex] = rawTemp;
        _humiBuffer[_bufferIndex] = rawHumi;
        _bufferIndex = (_bufferIndex + 1) % BUFFER_SIZE;
        
        if (_validReadings < BUFFER_SIZE) {
            _validReadings++;
        }
        
        _temperature = calculateMean(_tempBuffer, BUFFER_SIZE);
        _humidity = calculateMean(_humiBuffer, BUFFER_SIZE);
        
        Serial.print("[DHT] " + _name + " Raw: T=");
        Serial.print(rawTemp);
        Serial.print("°C H=");
        Serial.print(rawHumi);
        Serial.print("% | Filtered: T=");
        Serial.print(_temperature);
        Serial.print("°C H=");
        Serial.print(_humidity);
        Serial.println("%");
    }

    void publish() override {
        if (!_mqttClient || !_mqttClient->isConnected()) {
            return;
        }
        
        if (_validReadings < 3) {
            Serial.println("[DHT] " + _name + " waiting for more readings");
            return;
        }
        
        if (!isnan(_temperature)) {
            _mqttClient->publish(_tempTopic, String(_temperature, 2), false);
        }
        
        if (!isnan(_humidity)) {
            _mqttClient->publish(_humiTopic, String(_humidity, 2), false);
        }
    }
    
    float getTemperature() const { return _temperature; }
    float getHumidity() const { return _humidity; }
};