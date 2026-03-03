#ifndef CONFIG_H
#define CONFIG_H

// ========================================
// WiFi Configuration
// ========================================
#define WIFI_SSID        "Noru_Wifi"
#define WIFI_PASSWORD    "244466666"

// ========================================
// MQTT Configuration
// ========================================
#define MQTT_BROKER      "192.168.0.116"
#define MQTT_PORT        1883
#define MQTT_USER        "mqtt_esp32"
#define MQTT_PASSWORD    "123"
#define MQTT_CLIENT_ID   "esp32_1"
#define MQTT_BASE_TOPIC  "home/esp32_1"

// ========================================
// MQTT Topics - Actuators
// ========================================
// LED Topics
#define TOPIC_LED_LIVING_SET     "home/esp32_1/led/living_room/set"
#define TOPIC_LED_LIVING_STATE   "home/esp32_1/led/living_room/state"

#define TOPIC_LED_BEDROOM_SET    "home/esp32_1/led/bedroom/set"
#define TOPIC_LED_BEDROOM_STATE  "home/esp32_1/led/bedroom/state"

#define TOPIC_LED_KITCHEN_SET    "home/esp32_1/led/kitchen/set"
#define TOPIC_LED_KITCHEN_STATE  "home/esp32_1/led/kitchen/state"

// Fan Topics
#define TOPIC_FAN_KITCHEN_SET    "home/esp32_1/fan/kitchen/set"
#define TOPIC_FAN_KITCHEN_STATE  "home/esp32_1/fan/kitchen/state"

// Lock Topics
#define TOPIC_LOCK_SET           "home/esp32_1/lock/front_door/set"
#define TOPIC_LOCK_STATE         "home/esp32_1/lock/front_door/state"

// ========================================
// MQTT Topics - Sensors
// ========================================
// DHT Sensors - Living Room
#define TOPIC_DHT_LR_TEMP        "home/esp32_1/dht/living_room/temperature/state"
#define TOPIC_DHT_LR_HUMI        "home/esp32_1/dht/living_room/humidity/state"

// DHT Sensors - Bedroom
#define TOPIC_DHT_BR_TEMP        "home/esp32_1/dht/bedroom/temperature/state"
#define TOPIC_DHT_BR_HUMI        "home/esp32_1/dht/bedroom/humidity/state"

// MQ2 Sensor - Living Room
#define TOPIC_MQ2_LR_PPM         "home/esp32_1/mq2/kitchen/ppm/state"
#define TOPIC_MQ2_LR_ALARM       "home/esp32_1/mq2/kitchen/alarm/state"

// RFID Topics
#define TOPIC_RFID_SCAN          "home/esp32_1/rfid/scan"
#define TOPIC_RFID_RESULT        "home/esp32_1/rfid/result"

// IR Sensor Topics
#define TOPIC_IR_LIVING          "home/esp32_1/ir/living_room/state"

// ========================================
// GPIO Pin Mapping
// ========================================
// LED Pins
#define PIN_LED_LIVING   25
#define PIN_LED_BEDROOM  26
#define PIN_LED_KITCHEN  27

// Fan Pins
#define PIN_FAN_KITCHEN  14

// Lock Pins
#define PIN_LOCK         12

// Sensor Pins
#define PIN_DHT_LIVING   4
#define PIN_DHT_BEDROOM  5
#define PIN_MQ2_ADC      34
#define PIN_IR_LIVING    27

// RFID RC522 Pins (SPI)
#define PIN_RFID_SS      21
#define PIN_RFID_RST     22
#define PIN_RFID_MOSI    23
#define PIN_RFID_MISO    19
#define PIN_RFID_SCK     18

// Buzzer Pin
#define PIN_BUZZER       33

// UART Communication Pins
#define PIN_UART_TX      17
#define PIN_UART_RX      16

// ========================================
// Timing Configuration
// ========================================
#define SENSOR_UPDATE_INTERVAL_MS   5000
#define MQTT_RECONNECT_INTERVAL_MS  3000
#define WIFI_RECONNECT_INTERVAL_MS  5000
#define LOCK_AUTO_LOCK_DELAY_MS     5000  // Auto-lock after 5 seconds

// ========================================
// Sensor Specific Configuration
// ========================================
#define DHT_TYPE         DHT22
#define MQ2_THRESHOLD    400

// ========================================
// RFID Configuration
// ========================================
#define RFID_SCAN_INTERVAL_MS    1000
#define RFID_AUTH_TIMEOUT_MS     5000
#define MAX_STORED_TAGS          50

// ========================================
// UART Protocol Configuration
// ========================================
#define UART_BAUD_RATE           115200
#define UART_BUFFER_SIZE         256
#define UART_PACKET_START        0xAA
#define UART_PACKET_END          0x55

#endif // CONFIG_H