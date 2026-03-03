// BME280Sensor.cpp
#include "../sensor/Sensor.h"
#include "../mqtt/MqttClient.h"
#include <Adafruit_BME280.h>

class BME280Sensor : public Sensor {
private:
    Adafruit_BME280 _bme;
    float _temperature;
    float _humidity;
    float _pressure;
    String _tempTopic;
    String _humiTopic;
    String _pressTopic;
    uint8_t _address;

public:
    BME280Sensor(const String& name, uint8_t address,
                 const String& tempTopic, const String& humiTopic, 
                 const String& pressTopic, unsigned long updateInterval = 5000)
        : Sensor(name, updateInterval), _temperature(0), _humidity(0), 
          _pressure(0), _tempTopic(tempTopic), _humiTopic(humiTopic),
          _pressTopic(pressTopic), _address(address) {}

    void setup() override {
        if (!_bme.begin(_address)) {
            Serial.println("[BME280] " + _name + " initialization failed!");
            return;
        }
        Serial.println("[BME280] " + _name + " initialized at address 0x" + String(_address, HEX));
    }

    void read() override {
        _temperature = _bme.readTemperature();
        _humidity = _bme.readHumidity();
        _pressure = _bme.readPressure() / 100.0F; // Convert to hPa
        
        Serial.print("[BME280] " + _name + " T=");
        Serial.print(_temperature);
        Serial.print("°C H=");
        Serial.print(_humidity);
        Serial.print("% P=");
        Serial.print(_pressure);
        Serial.println("hPa");
    }

    void publish() override {
        if (!_mqttClient || !_mqttClient->isConnected()) {
            return;
        }
        
        _mqttClient->publish(_tempTopic, String(_temperature, 2), false);
        _mqttClient->publish(_humiTopic, String(_humidity, 2), false);
        _mqttClient->publish(_pressTopic, String(_pressure, 2), false);
    }
};