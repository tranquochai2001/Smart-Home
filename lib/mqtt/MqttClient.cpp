// MqttClient.cpp
#include "MqttClient.h"

MqttClient* MqttClient::_instance = nullptr;

MqttClient::MqttClient(const String& broker, uint16_t port, const String& user, 
                       const String& password, const String& clientId,
                       unsigned long reconnectInterval)
    : _broker(broker), _port(port), _user(user), _password(password),
      _clientId(clientId), _reconnectInterval(reconnectInterval),
      _lastReconnectAttempt(0) {
    _client.setClient(_wifiClient);
    _client.setServer(_broker.c_str(), _port);
    _client.setCallback(staticCallback);
    _instance = this;
}

void MqttClient::begin() {
    Serial.println("[MQTT] Initializing...");
    _lastReconnectAttempt = millis(); // Initialize timestamp
    reconnect();
}

void MqttClient::loop() {
    if (_client.connected()) {
        _client.loop();
        return;
    }
    
    // Only try to reconnect at intervals
    unsigned long now = millis();
    if (now - _lastReconnectAttempt >= _reconnectInterval) {
        _lastReconnectAttempt = now;
        Serial.println("[MQTT] Connection lost, attempting reconnect...");
        reconnect();
    }
}

bool MqttClient::reconnect() {
    Serial.print("[MQTT] Connecting to broker ");
    Serial.print(_broker);
    Serial.print(":");
    Serial.print(_port);
    Serial.print(" as ");
    Serial.println(_clientId);
    
    bool connected = false;
    if (_user.length() > 0) {
        connected = _client.connect(_clientId.c_str(), _user.c_str(), _password.c_str());
    } else {
        connected = _client.connect(_clientId.c_str());
    }
    connected = isConnected();
    if (connected) {
        Serial.println("[MQTT] Connected!");
        
        // Resubscribe to all topics
        for (auto& pair : _callbacks) {
            _client.subscribe(pair.first.c_str());
            Serial.println("[MQTT] Subscribed to: " + pair.first);
        }
        return true;
    } else {
        Serial.print("[MQTT] Connection failed, rc=");
        Serial.println(_client.state());
        return false;
    }
}

bool MqttClient::isConnected() {
    return _client.connected();
}

bool MqttClient::publish(const String& topic, const String& payload, bool retained) {
    if (!_client.connected()) {
        Serial.println("[MQTT] Not connected, cannot publish");
        return false;
    }
    
    bool success = _client.publish(topic.c_str(), payload.c_str(), retained);
    if (success) {
        Serial.println("[MQTT] Published: " + topic + " = " + payload);
    } else {
        Serial.println("[MQTT] Publish failed: " + topic);
    }
    return success;
}

bool MqttClient::subscribe(const String& topic, MqttCallback callback) {
    _callbacks[topic] = callback;
    
    if (_client.connected()) {
        bool success = _client.subscribe(topic.c_str());
        if (success) {
            Serial.println("[MQTT] Subscribed to: " + topic);
        } else {
            Serial.println("[MQTT] Subscribe failed: " + topic);
        }
        return success;
    }
    return false;
}

void MqttClient::staticCallback(char* topic, byte* payload, unsigned int length) {
    if (_instance) {
        String topicStr = String(topic);
        String payloadStr;
        for (unsigned int i = 0; i < length; i++) {
            payloadStr += (char)payload[i];
        }
        _instance->handleMessage(topicStr, payloadStr);
    }
}

void MqttClient::handleMessage(const String& topic, const String& payload) {
    Serial.println("[MQTT] Message received: " + topic + " = " + payload);
    
    auto it = _callbacks.find(topic);
    if (it != _callbacks.end()) {
        it->second(topic, payload);
    }
}