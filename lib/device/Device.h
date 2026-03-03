#ifndef DEVICE_H
#define DEVICE_H

#include <Arduino.h>

class MqttClient; // Forward declaration

/**
 * Base class for all actuator devices (LED, Fan, Lock, Relay, etc.)
 * Defines the interface that all actuators must implement
 */
class Device {
protected:
    String _name;
    String _commandTopic;
    String _stateTopic;
    MqttClient* _mqttClient;
    bool _state;

public:
    Device(const String& name, const String& commandTopic, const String& stateTopic)
        : _name(name), _commandTopic(commandTopic), _stateTopic(stateTopic), 
          _mqttClient(nullptr), _state(false) {}

    virtual ~Device() {}

    /**
     * Initialize the device hardware
     */
    virtual void setup() = 0;

    /**
     * Handle incoming MQTT command
     * @param payload The command payload (typically "ON" or "OFF")
     */
    virtual void handleCommand(const String& payload) = 0;

    /**
     * Publish current device state to MQTT
     */
    virtual void publishState() = 0;

    /**
     * Loop function for devices that need periodic updates (e.g., auto-lock)
     * Override if needed, default does nothing
     */
    virtual void loop() {}

    /**
     * Set the MQTT client reference
     */
    void setMqttClient(MqttClient* client) {
        _mqttClient = client;
    }

    /**
     * Get the command topic for this device
     */
    const String& getCommandTopic() const {
        return _commandTopic;
    }

    /**
     * Get the device name
     */
    const String& getName() const {
        return _name;
    }

    /**
     * Get current state
     */
    bool getState() const {
        return _state;
    }
};

#endif // DEVICE_H