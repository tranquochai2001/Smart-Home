// App.h
#ifndef APP_H
#define APP_H

#include "../network/WiFiManager.h"
#include "../mqtt/MqttClient.h"
#include "../registry/DeviceRegistry.h"

class App {
private:
    WiFiManager* _wifiManager;
    MqttClient* _mqttClient;
    DeviceRegistry* _registry;

public:
    App();
    ~App();
    
    void begin();
    void loop();
    
    WiFiManager* getWiFiManager() { return _wifiManager; }
    MqttClient* getMqttClient() { return _mqttClient; }
    DeviceRegistry* getRegistry() { return _registry; }
};

#endif // APP_H