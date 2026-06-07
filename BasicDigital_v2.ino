// BasicDigital_v2.ino  —  Exemple bàsic d'entrades/sortides digitals
// Biblioteca IoT-Vertebrae
// Jordi Binefa - Formació Professional
//
// CONNEXIONS (IoT-Vertebrae ESP32-S3):
//   CAN TX: GPIO 17  |  CAN RX: GPIO 18
//   Control alimentació: CTRL_ESP_3 (GPIO 4) + CTRL_ESP_24 (GPIO 2)
//
// CONNEXIONS (IoT-Vertebrae ESP32 legacy):
//   CAN TX: GPIO 27  |  CAN RX: GPIO 26
//   Control alimentació: CTRL_ESP (GPIO 2)  ← UN SOL PIN
//
// Configuració: vèrtebra digital a adreça 0
//   Costat A: entrada digital (DIN)
//   Costat B: sortida digital (DOUT)

#include <IoTVertebrae.h>

// Adreça de la vèrtebra (en binari: "0001" = 1)
const uint8_t ADDR = iotv.addr("0000");

void setup() {
    Serial.begin(115200);

    if (!iotv.begin()) {
        Serial.println("Error: no s'ha pogut inicialitzar el bus CAN");
        while (true) delay(1000);
    }
    Serial.println("Bus CAN inicialitzat correctament");

    // Configurar la vèrtebra: A=entrada, B=sortida
    iotv.dsetup(ADDR, DIN, DOUT);
    delay(50);

    // Mostrar configuració llegida de la vèrtebra
    Serial.print("Configuracio vertebra ");
    Serial.print(ADDR);
    Serial.print(": ");
    Serial.println(iotv.getdsetup(ADDR));

    Serial.print("Firmware: ");
    Serial.println(iotv.dversion(ADDR));
}

void loop() {
    // Escriure un byte sencer al costat B (sortida): desplaçament de bit
    static uint8_t pattern = 0x01;
    iotv.dout(ADDR, SIDE_B, pattern);
    pattern = (pattern == 0x80) ? 0x01 : pattern << 1;

    // Llegir el byte d'entrades del costat A
    uint8_t entrades = iotv.din(ADDR, SIDE_A);
    Serial.print("DIN A: 0b");
    Serial.println(entrades, BIN);

    delay(500);
}
