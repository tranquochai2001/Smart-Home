// DeviceRegistry.cpp
#include "DeviceRegistry.h"

DeviceRegistry::DeviceRegistry() : _mqttClient(nullptr) {}

DeviceRegistry::~DeviceRegistry() {
    for (auto device : _devices) {
        delete device;
    }
    for (auto sensor : _sensors) {
        delete sensor;
    }
}

void DeviceRegistry::setMqttClient(MqttClient* client) {
    _mqttClient = client;
}

void DeviceRegistry::addDevice(Device* device) {
    _devices.push_back(device);
    device->setMqttClient(_mqttClient);
    
    // Subscribe to device command topic
    if (_mqttClient) {
        _mqttClient->subscribe(device->getCommandTopic(), 
            [device](const String& topic, const String& payload) {
                device->handleCommand(payload);
            });
    }
}

void DeviceRegistry::addSensor(Sensor* sensor) {
    _sensors.push_back(sensor);
    sensor->setMqttClient(_mqttClient);
}

void DeviceRegistry::setupAll() {
    Serial.println("[Registry] Setting up devices...");
    for (auto device : _devices) {
        device->setup();
        device->publishState(); // Publish initial state
    }
    
    Serial.println("[Registry] Setting up sensors...");
    for (auto sensor : _sensors) {
        sensor->setup();
    }
    
    Serial.print("[Registry] Initialized ");
    Serial.print(_devices.size());
    Serial.print(" devices and ");
    Serial.print(_sensors.size());
    Serial.println(" sensors");
}

void DeviceRegistry::updateSensors() {
    for (auto sensor : _sensors) {
        sensor->update();
    }
}

void DeviceRegistry::updateDevices() {
    for (auto device : _devices) {
        device->loop();
    }
}

Device* DeviceRegistry::getDeviceByTopic(const String& topic) {
    for (auto device : _devices) {
        if (device->getCommandTopic() == topic) {
            return device;
        }
    }
    return nullptr;
}