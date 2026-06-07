// pins_arduino.h  —  IoT-Vertebrae (ESP32 legacy) — ESP32-WROOM-32D
// Jordi Binefa - Formació Professional

#pragma once

// Pins CAN/TWAI
#define IOTV_CAN_TX  27
#define IOTV_CAN_RX  26

// Control d'alimentació (un sol pin, a diferència de l'S3 que en té dos)
#define CTRL_ESP      2   // nom original (mantenir per compatibilitat)
#define IOTV_CTRL_24V 2   // àlies per a la biblioteca IoTVertebrae
// IOTV_CTRL_3V3 no es defineix → la biblioteca usa el valor per defecte -1

// LED de diagnosi
#define MQTT_LED     32
