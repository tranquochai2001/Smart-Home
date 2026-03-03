#ifndef SENSOR_H
#define SENSOR_H

#include <Arduino.h>

class MqttClient; // Forward declaration

/**
 * Base class for all sensors (DHT, MQ2, BME280, PIR, etc.)
 * Defines the interface that all sensors must implement
 */
class Sensor {
protected:
    String _name;
    MqttClient* _mqttClient;
    unsigned long _lastUpdate;
    unsigned long _updateInterval;

public:
    Sensor(const String& name, unsigned long updateInterval = 5000)
        : _name(name), _mqttClient(nullptr), _lastUpdate(0), _updateInterval(updateInterval) {}

    virtual ~Sensor() {}

    /**
     * Initialize the sensor hardware
     */
    virtual void setup() = 0;

    /**
     * Read sensor data (non-blocking)
     */
    virtual void read() = 0;

    /**
     * Publish sensor data to MQTT
     */
    virtual void publish() = 0;

    /**
     * Update sensor - checks if it's time to read and publish
     * Call this in the main loop
     */
    void update() {
        unsigned long now = millis();
        if (now - _lastUpdate >= _updateInterval) {
            _lastUpdate = now;
            read();
            publish();
        }
    }

    /**
     * Set the MQTT client reference
     */
    void setMqttClient(MqttClient* client) {
        _mqttClient = client;
    }

    /**
     * Get the sensor name
     */
    const String& getName() const {
        return _name;
    }

    /**
     * Set update interval
     */
    void setUpdateInterval(unsigned long interval) {
        _updateInterval = interval;
    }
};

#endif // SENSOR_H