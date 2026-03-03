// MqttClient.h
#ifndef MQTTCLIENT_H
#define MQTTCLIENT_H

#include <PubSubClient.h>
#include <WiFiClient.h>
#include <Arduino.h>
#include <functional>
#include <map>

typedef std::function<void(const String&, const String&)> MqttCallback;

class MqttClient {
private:
    WiFiClient _wifiClient;
    PubSubClient _client;
    String _broker;
    uint16_t _port;
    String _user;
    String _password;
    String _clientId;
    unsigned long _lastReconnectAttempt;
    unsigned long _reconnectInterval;
    std::map<String, MqttCallback> _callbacks;

    static MqttClient* _instance;
    static void staticCallback(char* topic, byte* payload, unsigned int length);

public:
    MqttClient(const String& broker, uint16_t port, const String& user, 
               const String& password, const String& clientId, 
               unsigned long reconnectInterval = 3000);
    
    void begin();
    void loop();
    bool isConnected();
    
    bool publish(const String& topic, const String& payload, bool retained = false);
    bool subscribe(const String& topic, MqttCallback callback);
    
private:
    bool reconnect();
    void handleMessage(const String& topic, const String& payload);
};

#endif // MQTTCLIENT_H
