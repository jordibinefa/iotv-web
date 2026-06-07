/*
 * Head01LegacyMin.ino
 * --------------------------------------------------------------------------
 * Mode mínim per a ESP32-WROOM-32D (head01): alimenta les vèrtebres amb la
 * seqüència correcta i no fa res més.
 *
 * Ús: la Raspberry Pi controla el bus CAN directament. L'ESP32 només
 * activa l'alimentació (CTRL_24V=GPIO2) i manté el pin en HIGH.
 * No s'inicialitza el driver TWAI ni cap tasca FreeRTOS addicional.
 *
 * El legacy no té CTRL_3V3 (pin -1 a la biblioteca) — un sol pin contro-
 * la tota l'alimentació, a diferència del head02 que n'usa dos.
 *
 * Jordi Binefa - Formació Professional
 */

#include "IoTVertebrae.h"   // per als #define IOTV_CTRL_24V, IOTV_DELAY_*

void setup() {
    Serial.begin(115200);
    Serial.println("Head01LegacyMin: power-on vertebres");

    // Replica exactament la seqüència de IoTVertebrae::_powerOn()
    // sense inicialitzar el driver TWAI ni el dispatcher.
    // IOTV_CTRL_3V3 = -1 al legacy: pas omès (igual que fa _powerOn()).
    pinMode(IOTV_CTRL_24V, OUTPUT);
    digitalWrite(IOTV_CTRL_24V, HIGH);
    delay(IOTV_DELAY_24V_MS);   // 1000 ms per defecte

    delay(IOTV_DELAY_BUS_MS);   // 200 ms estabilització bus

    Serial.println("Vertebres alimentades.");
}

void loop() {
    delay(10000);
}
