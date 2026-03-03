// DeviceRegistry.h
#ifndef DEVICEREGISTRY_H
#define DEVICEREGISTRY_H

#include <vector>
#include "../device/Device.h"
#include "../sensor/Sensor.h"
#include "../mqtt/MqttClient.h"

class DeviceRegistry {
private:
    std::vector<Device*> _devices;
    std::vector<Sensor*> _sensors;
    MqttClient* _mqttClient;

public:
    DeviceRegistry();
    ~DeviceRegistry();
    
    void setMqttClient(MqttClient* client);
    void addDevice(Device* device);
    void addSensor(Sensor* sensor);
    
    void setupAll();
    void updateSensors();
    void updateDevices();
    
    Device* getDeviceByTopic(const String& topic);
};

#endif // DEVICEREGISTRY_H