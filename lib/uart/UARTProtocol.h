// UARTProtocol.h
#ifndef UARTPROTOCOL_H
#define UARTPROTOCOL_H

#include <HardwareSerial.h>
#include <Arduino.h>

/**
 * UART Protocol Definition
 * Packet Format: [START][LEN][CMD][DATA...][CHECKSUM][END]
 * 
 * START:    0xAA (1 byte)
 * LEN:      Payload length (1 byte, max 250)
 * CMD:      Command type (1 byte)
 * DATA:     Command data (0-250 bytes)
 * CHECKSUM: XOR of LEN+CMD+DATA (1 byte)
 * END:      0x55 (1 byte)
 */

// Command Types
enum UARTCommand : uint8_t {
    CMD_HEARTBEAT       = 0x01,  // Heartbeat/ping
    CMD_LED_STATE       = 0x10,  // LED state update
    CMD_LED_CONTROL     = 0x11,  // LED control command
    CMD_FAN_STATE       = 0x12,  // Fan state update
    CMD_FAN_CONTROL     = 0x13,  // Fan control command
    CMD_LOCK_STATE      = 0x14,  // Lock state update
    CMD_DHT_DATA        = 0x20,  // DHT sensor data
    CMD_MQ2_DATA        = 0x21,  // MQ2 sensor data
    CMD_WIFI_STATE      = 0x30,  // WiFi status
    CMD_MQTT_STATE      = 0x31,  // MQTT status
    CMD_SYSTEM_STATUS   = 0x40,  // System status
    CMD_ACK             = 0xF0,  // Acknowledgment
    CMD_NACK            = 0xF1   // Not acknowledged
};

// Device identifiers
enum DeviceID : uint8_t {
    DEV_LED_LIVING   = 0x01,
    DEV_LED_BEDROOM  = 0x02,
    DEV_LED_KITCHEN  = 0x03,
    DEV_FAN_KITCHEN  = 0x04,
    DEV_LOCK_DOOR    = 0x05
};

class UARTProtocol {
private:
    HardwareSerial* _serial;
    uint8_t _rxBuffer[256];
    uint8_t _rxIndex;
    bool _receiving;
    unsigned long _lastHeartbeat;
    unsigned long _heartbeatInterval;
    
    void (*_onCommand)(UARTCommand cmd, uint8_t* data, uint8_t len);

public:
    UARTProtocol(HardwareSerial* serial, unsigned long heartbeatInterval = 5000);
    
    void begin(unsigned long baudRate = 115200);
    void loop();
    
    // Send commands
    bool sendLEDState(DeviceID device, bool state);
    bool sendLEDControl(DeviceID device, bool state);
    bool sendFanState(DeviceID device, bool state);
    bool sendFanControl(DeviceID device, bool state);
    bool sendLockState(bool locked);
    bool sendDHTData(float temperature, float humidity, uint8_t location);
    bool sendMQ2Data(int ppm, bool alarm);
    bool sendWiFiState(bool connected, const String& ip);
    bool sendMQTTState(bool connected);
    bool sendSystemStatus(uint8_t cpuLoad, uint32_t freeHeap, uint32_t uptime);
    bool sendHeartbeat();
    bool sendAck();
    bool sendNack();
    
    // Register callback for received commands
    void onCommand(void (*callback)(UARTCommand cmd, uint8_t* data, uint8_t len));

private:
    bool sendPacket(UARTCommand cmd, uint8_t* data, uint8_t len);
    uint8_t calculateChecksum(uint8_t* data, uint8_t len);
    void processPacket();
    void resetRxBuffer();
};

#endif