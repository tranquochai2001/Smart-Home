// RFIDAuthenticator.cpp
#include "RFIDAuthenticator.h"

RFIDAuthenticator::RFIDAuthenticator(uint8_t ssPin, uint8_t rstPin, uint8_t buzzerPin,
                                     const String& scanTopic, const String& resultTopic,
                                     unsigned long scanInterval)
    : _rfid(ssPin, rstPin), _ssPin(ssPin), _rstPin(rstPin), _buzzerPin(buzzerPin),
      _scanTopic(scanTopic), _resultTopic(resultTopic), _scanInterval(scanInterval),
      _mqttClient(nullptr), _tagCount(0), _waitingForAuth(false),
      _lastScanTime(0), _pendingAuthTime(0),
      _buzzerActive(false), _buzzerStartTime(0), _buzzerDuration(0),
      _buzzerFrequency(0), _buzzerBeepCount(0), _buzzerCurrentBeep(0),
      _buzzerBeepInterval(0), _buzzerLastBeep(0),
      _onAuthSuccess(nullptr), _onAuthFailed(nullptr) {
    
    for (uint8_t i = 0; i < 50; i++) {
        _authorizedTags[i].isValid = false;
    }
}

void RFIDAuthenticator::begin() {
    // Initialize SPI
    SPI.begin();
    
    // Initialize RFID reader
    _rfid.PCD_Init();
    
    // Initialize buzzer
    pinMode(_buzzerPin, OUTPUT);
    digitalWrite(_buzzerPin, LOW);
    
    // Load stored tags from NVM
    _prefs.begin("rfid-auth", false);
    loadTagsFromNVM();
    
    Serial.println("[RFID] Initialized");
    Serial.print("[RFID] Loaded ");
    Serial.print(_tagCount);
    Serial.println(" authorized tags from NVM");
    
    // Test buzzer (single short beep)
    startBuzzer(1000, 100);
}

void RFIDAuthenticator::setMqttClient(MqttClient* client) {
    _mqttClient = client;
    
    // Subscribe to result topic
    if (_mqttClient) {
        _mqttClient->subscribe(_resultTopic, [this](const String& topic, const String& payload) {
            this->handleAuthResult(payload);
        });
    }
}

void RFIDAuthenticator::loop() {
    unsigned long now = millis();
    
    // Update buzzer state
    updateBuzzer();
    
    // Check for authentication timeout
    if (_waitingForAuth && (now - _pendingAuthTime > 5000)) { // RFID_AUTH_TIMEOUT_MS
        Serial.println("[RFID] Authentication timeout for UID: " + _pendingUID);
        playFailureTone();
        if (_onAuthFailed) _onAuthFailed(_pendingUID);
        _waitingForAuth = false;
        _pendingUID = "";
    }
    
    // Scan for cards
    if (now - _lastScanTime >= _scanInterval) {
        _lastScanTime = now;
        
        String uid = readCard();
        if (uid.length() > 0) {
            Serial.println("[RFID] Card detected: " + uid);
            
            // Always try server authorization first if connected
            if (_mqttClient && _mqttClient->isConnected()) {
                Serial.println("[RFID] Requesting server authorization for: " + uid);
                requestServerAuth(uid);
                _pendingUID = uid;
                _waitingForAuth = true;
                _pendingAuthTime = now;
            } else {
                // Fallback to local authorization when offline
                Serial.println("[RFID] Server offline, checking local database...");
                String role;
                if (checkLocalAuth(uid, role)) {
                    Serial.println("[RFID] Local authorization SUCCESS: " + uid + " (" + role + ")");
                    playSuccessTone();
                    if (_onAuthSuccess) _onAuthSuccess(uid, role);
                } else {
                    Serial.println("[RFID] Not found in local database - access DENIED");
                    playFailureTone();
                    if (_onAuthFailed) _onAuthFailed(uid);
                }
            }
        }
    }
}

String RFIDAuthenticator::readCard() {
    // Check for new card
    if (!_rfid.PICC_IsNewCardPresent()) {
        return "";
    }
    
    // Read card serial
    if (!_rfid.PICC_ReadCardSerial()) {
        return "";
    }
    
    // Build UID string
    String uid = "";
    for (byte i = 0; i < _rfid.uid.size; i++) {
        if (_rfid.uid.uidByte[i] < 0x10) uid += "0";
        uid += String(_rfid.uid.uidByte[i], HEX);
    }
    uid.toUpperCase();
    
    // Halt PICC
    _rfid.PICC_HaltA();
    _rfid.PCD_StopCrypto1();
    
    return uid;
}

void RFIDAuthenticator::requestServerAuth(const String& uid) {
    if (!_mqttClient || !_mqttClient->isConnected()) {
        Serial.println("[RFID] MQTT not connected, cannot request server auth");
        playFailureTone();
        if (_onAuthFailed) _onAuthFailed(uid);
        _waitingForAuth = false;
        return;
    }
    
    // Create JSON payload
    StaticJsonDocument<128> doc;
    doc["uid"] = uid;
    
    String payload;
    serializeJson(doc, payload);
    
    // Publish scan event
    _mqttClient->publish(_scanTopic, payload, false);
    Serial.println("[RFID] Published scan: " + payload);
}

void RFIDAuthenticator::handleAuthResult(const String& payload) {
    Serial.println("[RFID] Received auth result: " + payload);
    
    // Parse JSON
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, payload);
    
    if (error) {
        Serial.println("[RFID] JSON parse error: " + String(error.c_str()));
        return;
    }
    
    bool access = doc["access"] | false;
    String role = doc["role"] | "guest";
    
    if (_waitingForAuth && _pendingUID.length() > 0) {
        if (access) {
            Serial.println("[RFID] Server authorization SUCCESS for: " + _pendingUID);
            
            // Add/update in authorized tags
            addAuthorizedTag(_pendingUID, role);
            
            // Play success tone
            playSuccessTone();
            
            // Callback
            if (_onAuthSuccess) _onAuthSuccess(_pendingUID, role);
        } else {
            Serial.println("[RFID] Server authorization FAILED for: " + _pendingUID);
            
            // Remove from local storage if access denied by server
            if (isTagAuthorized(_pendingUID)) {
                Serial.println("[RFID] Removing revoked tag from local storage: " + _pendingUID);
                removeAuthorizedTag(_pendingUID);
            }
            
            playFailureTone();
            if (_onAuthFailed) _onAuthFailed(_pendingUID);
        }
        
        _waitingForAuth = false;
        _pendingUID = "";
    }
}

bool RFIDAuthenticator::checkLocalAuth(const String& uid, String& role) {
    for (uint8_t i = 0; i < _tagCount; i++) {
        if (_authorizedTags[i].isValid && _authorizedTags[i].uid == uid) {
            role = _authorizedTags[i].role;
            return true;
        }
    }
    return false;
}

bool RFIDAuthenticator::isTagAuthorized(const String& uid) {
    String role;
    return checkLocalAuth(uid, role);
}

void RFIDAuthenticator::addAuthorizedTag(const String& uid, const String& role) {
    // Check if already exists
    for (uint8_t i = 0; i < _tagCount; i++) {
        if (_authorizedTags[i].isValid && _authorizedTags[i].uid == uid) {
            // Update role
            _authorizedTags[i].role = role;
            _authorizedTags[i].timestamp = millis();
            Serial.println("[RFID] Updated tag: " + uid);
            saveTagsToNVM();
            return;
        }
    }
    
    // Add new tag
    if (_tagCount < 50) {
        _authorizedTags[_tagCount].uid = uid;
        _authorizedTags[_tagCount].role = role;
        _authorizedTags[_tagCount].timestamp = millis();
        _authorizedTags[_tagCount].isValid = true;
        _tagCount++;
        
        Serial.println("[RFID] Added new tag: " + uid + " (" + role + ")");
        saveTagsToNVM();
    } else {
        Serial.println("[RFID] Tag storage full!");
    }
}

void RFIDAuthenticator::removeAuthorizedTag(const String& uid) {
    for (uint8_t i = 0; i < _tagCount; i++) {
        if (_authorizedTags[i].isValid && _authorizedTags[i].uid == uid) {
            _authorizedTags[i].isValid = false;
            Serial.println("[RFID] Removed tag: " + uid);
            saveTagsToNVM();
            return;
        }
    }
}

void RFIDAuthenticator::clearAllTags() {
    for (uint8_t i = 0; i < 50; i++) {
        _authorizedTags[i].isValid = false;
    }
    _tagCount = 0;
    _prefs.clear();
    Serial.println("[RFID] All tags cleared");
}

uint8_t RFIDAuthenticator::getStoredTagCount() {
    return _tagCount;
}

void RFIDAuthenticator::saveTagsToNVM() {
    _prefs.putUChar("count", _tagCount);
    
    for (uint8_t i = 0; i < _tagCount; i++) {
        if (_authorizedTags[i].isValid) {
            String keyUID = "uid" + String(i);
            String keyRole = "role" + String(i);
            _prefs.putString(keyUID.c_str(), _authorizedTags[i].uid);
            _prefs.putString(keyRole.c_str(), _authorizedTags[i].role);
        }
    }
    
    Serial.println("[RFID] Saved " + String(_tagCount) + " tags to NVM");
}

void RFIDAuthenticator::loadTagsFromNVM() {
    _tagCount = _prefs.getUChar("count", 0);
    
    for (uint8_t i = 0; i < _tagCount; i++) {
        String keyUID = "uid" + String(i);
        String keyRole = "role" + String(i);
        
        _authorizedTags[i].uid = _prefs.getString(keyUID.c_str(), "");
        _authorizedTags[i].role = _prefs.getString(keyRole.c_str(), "guest");
        _authorizedTags[i].isValid = (_authorizedTags[i].uid.length() > 0);
    }
}

void RFIDAuthenticator::onAuthSuccess(void (*callback)(const String&, const String&)) {
    _onAuthSuccess = callback;
}

void RFIDAuthenticator::onAuthFailed(void (*callback)(const String&)) {
    _onAuthFailed = callback;
}

void RFIDAuthenticator::startBuzzer(int frequency, int duration, uint8_t beepCount, unsigned long beepInterval) {
    _buzzerFrequency = frequency;
    _buzzerDuration = duration;
    _buzzerBeepCount = beepCount;
    _buzzerCurrentBeep = 0;
    _buzzerBeepInterval = beepInterval;
    _buzzerActive = true;
    _buzzerStartTime = millis();
    _buzzerLastBeep = millis();
    
    // Start first beep
    tone(_buzzerPin, frequency);
}

void RFIDAuthenticator::updateBuzzer() {
    if (!_buzzerActive) return;
    
    unsigned long now = millis();
    
    // Single beep mode
    if (_buzzerBeepCount == 1) {
        if (now - _buzzerStartTime >= _buzzerDuration) {
            noTone(_buzzerPin);
            _buzzerActive = false;
        }
        return;
    }
    
    // Multiple beeps mode
    // Check if current beep duration is over
    if (now - _buzzerLastBeep >= _buzzerDuration) {
        noTone(_buzzerPin);
        
        // Wait for interval before next beep
        if (now - _buzzerLastBeep >= _buzzerDuration + _buzzerBeepInterval) {
            _buzzerCurrentBeep++;
            
            if (_buzzerCurrentBeep < _buzzerBeepCount) {
                // Start next beep
                tone(_buzzerPin, _buzzerFrequency);
                _buzzerLastBeep = now;
            } else {
                // All beeps done
                _buzzerActive = false;
            }
        }
    }
}

void RFIDAuthenticator::playSuccessTone() {
    // Two short beeps: 1000Hz, 100ms each, 100ms gap
    startBuzzer(500, 500, 1, 0);
}

void RFIDAuthenticator::playFailureTone() {
    // Long low beep: 500Hz, 500ms
    startBuzzer(500, 100, 2, 100);
}