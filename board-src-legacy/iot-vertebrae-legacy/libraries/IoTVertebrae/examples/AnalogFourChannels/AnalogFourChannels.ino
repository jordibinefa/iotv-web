// AnalogFourChannels.ino  —  Reading all four analog channels of one side
// IoT-Vertebrae library
// Jordi Binefa - Formacio Professional
//
// WIRING (IoT-Vertebrae ESP32-S3, head02):
//   CAN TX: GPIO 17  |  CAN RX: GPIO 18
//   Power control: CTRL_ESP_3 (GPIO 4) + CTRL_ESP_24 (GPIO 2)
//
// WIRING (IoT-Vertebrae ESP32 legacy, head01):
//   CAN TX: GPIO 27  |  CAN RX: GPIO 26
//   Power control: CTRL_ESP (GPIO 2)  <- single pin
//
// Hardware setup:
//   Analog vertebra at address "0000": side A = ain, side B = aout
//
// This example contrasts the two ways of reading the four analog inputs of
// a side and highlights that reading them together is faster:
//
//   (1) Four separate ainv() calls  -> 4 RTR requests + 4 replies on the bus.
//   (2) A single ainv4() call        -> 1 RTR request + 1 reply on the bus.
//
// Both return the same values; ainv4() is roughly four times cheaper in bus
// traffic and latency because the vertebra answers with all four channels in
// one 8-byte frame anyway. ainv4() also reports a global ok: false on timeout,
// which lets you tell a real 0 V reading apart from "no reply".

#include <IoTVertebrae.h>

// Vertebra address (binary "0000" -> 0)
const uint8_t ADDR = iotv.addr("0000");

// Reference voltages written to the DAC (side B) so side A has known inputs.
const float REF[4] = {2.0f, 4.0f, 6.0f, 8.0f};

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("AnalogFourChannels - IoT-Vertebrae");
    Serial.println("==================================");

    // Power-on + CAN init in a single call
    if (!iotv.begin()) {
        Serial.println("ERROR: begin() failed");
        while (true) delay(1000);
    }
    Serial.println("begin() OK");

    Serial.print("Firmware: ");
    Serial.println(iotv.aversion(ADDR));
    Serial.print("Setup:    ");
    Serial.println(iotv.getasetup(ADDR));

    // Drive known reference voltages on side B (DAC outputs)
    Serial.println("Writing reference voltages to DAC (side B):");
    for (uint8_t ch = 1; ch <= 4; ch++) {
        iotv.aoutv(ADDR, SIDE_B, ch, REF[ch - 1]);
        Serial.printf("  B ch%u = %.1f V\n", ch, REF[ch - 1]);
    }

    // Let the ADC settle (~330 ms measured on the analog vertebra)
    delay(500);
    Serial.println("Setup done. Comparing both reading methods in loop().");
    Serial.println("---");
}

void loop() {
    Serial.println("\n--- cycle ---");

    // ----------------------------------------------------------
    // METHOD 1: four separate ainv() calls (4 RTR requests)
    // ----------------------------------------------------------
    uint32_t t0 = micros();
    float v1[4];
    for (uint8_t ch = 1; ch <= 4; ch++) {
        v1[ch - 1] = iotv.ainv(ADDR, SIDE_A, ch);
    }
    uint32_t dt1 = micros() - t0;

    Serial.println("[1] Four ainv() calls (4 requests):");
    for (uint8_t ch = 0; ch < 4; ch++) {
        Serial.printf("      ch%u: %.2f V\n", ch + 1, v1[ch]);
    }
    Serial.printf("      elapsed: %lu us\n", (unsigned long)dt1);

    // ----------------------------------------------------------
    // METHOD 2: single ainv4() call (1 RTR request) — faster
    // ----------------------------------------------------------
    float v4[4];
    t0 = micros();
    bool ok = iotv.ainv4(ADDR, SIDE_A, v4);
    uint32_t dt2 = micros() - t0;

    Serial.println("[2] Single ainv4() call (1 request) — faster:");
    if (ok) {
        for (uint8_t ch = 0; ch < 4; ch++) {
            Serial.printf("      ch%u: %.2f V\n", ch + 1, v4[ch]);
        }
    } else {
        Serial.println("      timeout: no reply from vertebra");
    }
    Serial.printf("      elapsed: %lu us  (ok=%s)\n",
                  (unsigned long)dt2, ok ? "true" : "false");

    Serial.printf("[=] ainv4 vs 4x ainv: %lu us vs %lu us\n",
                  (unsigned long)dt2, (unsigned long)dt1);

    delay(2000);
}
