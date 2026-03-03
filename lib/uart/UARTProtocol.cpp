#include "UARTProtocol.h"

#define min(a,b) a>b?b:a

UARTProtocol::UARTProtocol(HardwareSerial* serial, unsigned long heartbeatInterval)
    : _serial(serial), _rxIndex(0), _receiving(false), 
      _lastHeartbeat(0), _heartbeatInterval(heartbeatInterval),
      _onCommand(nullptr) {}

void UARTProtocol::begin(unsigned long baudRate) {
    _serial->begin(baudRate);
    Serial.println("[UART] Protocol initialized at " + String(baudRate) + " baud");
}

void UARTProtocol::loop() {
    // Process incoming data
    while (_serial->available()) {
        uint8_t byte = _serial->read();
        
        if (!_receiving) {
            // Wait for start byte
            if (byte == 0xAA) {
                _receiving = true;
                _rxIndex = 0;
                _rxBuffer[_rxIndex++] = byte;
            }
        } else {
            _rxBuffer[_rxIndex++] = byte;
            
            // Check if packet is complete
            if (_rxIndex >= 5) {  // Minimum packet: START+LEN+CMD+CHECKSUM+END
                uint8_t len = _rxBuffer[1];
                uint8_t expectedLen = 5 + len; // START+LEN+CMD+DATA+CHECKSUM+END
                
                if (_rxIndex >= expectedLen) {
                    if (_rxBuffer[_rxIndex - 1] == 0x55) {
                        // Valid end byte
                        processPacket();
                    }
                    resetRxBuffer();
                }
            }
            
            // Buffer overflow protection
            if (_rxIndex >= 256) {
                resetRxBuffer();
            }
        }
    }
    
    // Send periodic heartbeat
    unsigned long now = millis();
    if (now - _lastHeartbeat >= _heartbeatInterval) {
        _lastHeartbeat = now;
        sendHeartbeat();
    }
}

void UARTProtocol::processPacket() {
    uint8_t len = _rxBuffer[1];
    UARTCommand cmd = (UARTCommand)_rxBuffer[2];
    uint8_t* data = &_rxBuffer[3];
    uint8_t receivedChecksum = _rxBuffer[3 + len];
    
    // Verify checksum
    uint8_t calculatedChecksum = len ^ cmd;
    for (uint8_t i = 0; i < len; i++) {
        calculatedChecksum ^= data[i];
    }
    
    if (calculatedChecksum != receivedChecksum) {
        Serial.println("[UART] Checksum error");
        sendNack();
        return;
    }
    
    // Process command
    if (_onCommand) {
        _onCommand(cmd, data, len);
    }
}

void UARTProtocol::resetRxBuffer() {
    _rxIndex = 0;
    _receiving = false;
}

uint8_t UARTProtocol::calculateChecksum(uint8_t* data, uint8_t len) {
    uint8_t checksum = len;
    for (uint8_t i = 0; i < len; i++) {
        checksum ^= data[i];
    }
    return checksum;
}

bool UARTProtocol::sendPacket(UARTCommand cmd, uint8_t* data, uint8_t len) {
    if (len > 250) return false;
    
    uint8_t packet[256];
    uint8_t idx = 0;
    
    packet[idx++] = 0xAA;           // START
    packet[idx++] = len;            // LEN
    packet[idx++] = (uint8_t)cmd;   // CMD
    
    // Copy data
    for (uint8_t i = 0; i < len; i++) {
        packet[idx++] = data[i];
    }
    
    // Calculate checksum
    uint8_t checksum = len ^ (uint8_t)cmd;
    for (uint8_t i = 0; i < len; i++) {
        checksum ^= data[i];
    }
    packet[idx++] = checksum;       // CHECKSUM
    packet[idx++] = 0x55;           // END
    
    // Send packet
    _serial->write(packet, idx);
    return true;
}

void UARTProtocol::onCommand(void (*callback)(UARTCommand cmd, uint8_t* data, uint8_t len)) {
    _onCommand = callback;
}

bool UARTProtocol::sendLEDState(DeviceID device, bool state) {
    uint8_t data[2] = {(uint8_t)device, state ? 0x01 : 0x00};
    return sendPacket(CMD_LED_STATE, data, 2);
}

bool UARTProtocol::sendLEDControl(DeviceID device, bool state) {
    uint8_t data[2] = {(uint8_t)device, state ? 0x01 : 0x00};
    return sendPacket(CMD_LED_CONTROL, data, 2);
}

bool UARTProtocol::sendFanState(DeviceID device, bool state) {
    uint8_t data[2] = {(uint8_t)device, state ? 0x01 : 0x00};
    return sendPacket(CMD_FAN_STATE, data, 2);
}

bool UARTProtocol::sendFanControl(DeviceID device, bool state) {
    uint8_t data[2] = {(uint8_t)device, state ? 0x01 : 0x00};
    return sendPacket(CMD_FAN_CONTROL, data, 2);
}

bool UARTProtocol::sendLockState(bool locked) {
    uint8_t data[1] = {locked ? 0x00 : 0x01};  // 0=locked, 1=unlocked
    return sendPacket(CMD_LOCK_STATE, data, 1);
}

bool UARTProtocol::sendDHTData(float temperature, float humidity, uint8_t location) {
    uint8_t data[9];
    data[0] = location;
    memcpy(&data[1], &temperature, 4);
    memcpy(&data[5], &humidity, 4);
    return sendPacket(CMD_DHT_DATA, data, 9);
}

bool UARTProtocol::sendMQ2Data(int ppm, bool alarm) {
    uint8_t data[3];
    data[0] = (ppm >> 8) & 0xFF;
    data[1] = ppm & 0xFF;
    data[2] = alarm ? 0x01 : 0x00;
    return sendPacket(CMD_MQ2_DATA, data, 3);
}

bool UARTProtocol::sendWiFiState(bool connected, const String& ip) {
    uint8_t data[32];
    data[0] = connected ? 0x01 : 0x00;
    uint8_t ipLen = min(ip.length(), 31);
    memcpy(&data[1], ip.c_str(), ipLen);
    return sendPacket(CMD_WIFI_STATE, data, 1 + ipLen);
}

bool UARTProtocol::sendMQTTState(bool connected) {
    uint8_t data[1] = {connected ? 0x01 : 0x00};
    return sendPacket(CMD_MQTT_STATE, data, 1);
}

bool UARTProtocol::sendSystemStatus(uint8_t cpuLoad, uint32_t freeHeap, uint32_t uptime) {
    uint8_t data[9];
    data[0] = cpuLoad;
    memcpy(&data[1], &freeHeap, 4);
    memcpy(&data[5], &uptime, 4);
    return sendPacket(CMD_SYSTEM_STATUS, data, 9);
}

bool UARTProtocol::sendHeartbeat() {
    return sendPacket(CMD_HEARTBEAT, nullptr, 0);
}

bool UARTProtocol::sendAck() {
    return sendPacket(CMD_ACK, nullptr, 0);
}

bool UARTProtocol::sendNack() {
    return sendPacket(CMD_NACK, nullptr, 0);
}