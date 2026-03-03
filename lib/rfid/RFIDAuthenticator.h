// RFIDAuthenticator.h
#ifndef RFIDAUTHENTICATOR_H
#define RFIDAUTHENTICATOR_H

#include <MFRC522.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "../mqtt/MqttClient.h"

struct AuthorizedTag {
    String uid;
    String role;
    unsigned long timestamp;
    bool isValid;
};

class RFIDAuthenticator {
private:
    MFRC522 _rfid;
    Preferences _prefs;
    MqttClient* _mqttClient;
    
    uint8_t _ssPin;
    uint8_t _rstPin;
    uint8_t _buzzerPin;
    
    String _scanTopic;
    String _resultTopic;
    
    AuthorizedTag _authorizedTags[50]; // MAX_STORED_TAGS
    uint8_t _tagCount;
    
    String _pendingUID;
    unsigned long _pendingAuthTime;
    bool _waitingForAuth;
    
    unsigned long _lastScanTime;
    unsigned long _scanInterval;
    
    // Buzzer control
    bool _buzzerActive;
    unsigned long _buzzerStartTime;
    unsigned long _buzzerDuration;
    int _buzzerFrequency;
    uint8_t _buzzerBeepCount;
    uint8_t _buzzerCurrentBeep;
    unsigned long _buzzerBeepInterval;
    unsigned long _buzzerLastBeep;
    
    void (*_onAuthSuccess)(const String& uid, const String& role);
    void (*_onAuthFailed)(const String& uid);

public:
    RFIDAuthenticator(uint8_t ssPin, uint8_t rstPin, uint8_t buzzerPin,
                      const String& scanTopic, const String& resultTopic,
                      unsigned long scanInterval = 1000);
    
    void begin();
    void setMqttClient(MqttClient* client);
    void loop();
    
    // Callback setters
    void onAuthSuccess(void (*callback)(const String&, const String&));
    void onAuthFailed(void (*callback)(const String&));
    
    // Tag management
    bool isTagAuthorized(const String& uid);
    void addAuthorizedTag(const String& uid, const String& role);
    void removeAuthorizedTag(const String& uid);
    void clearAllTags();
    uint8_t getStoredTagCount();
    
    // Buzzer control
    void playSuccessTone();
    void playFailureTone();
    void startBuzzer(int frequency, int duration, uint8_t beepCount = 1, unsigned long beepInterval = 0);
    void updateBuzzer();

private:
    String readCard();
    void handleAuthResult(const String& payload);
    void saveTagsToNVM();
    void loadTagsFromNVM();
    void requestServerAuth(const String& uid);
    bool checkLocalAuth(const String& uid, String& role);
};

#endif