// BasicAnalog_v2.ino  —  Verificació async ain amb valors DAC coneguts
// Jordi Binefa - Formació Professional
//
// Seqüència:
//   1. Escriu 4 valors DAC coneguts (1V, 3V, 6V, 9V) als 4 canals del costat B
//   2. Llegeix síncron (ainv) per confirmar que els ADC han estabilitzat
//   3. Activa tramesa periòdica (setAinFreq) i espera 3 cicles
//   4. Llegeix memòria interna (iainv) i compara amb els valors esperats
//
// Requeix: vèrtebra analògica a adreça "0000", A=ain, B=aout

#include <IoTVertebrae.h>

const uint8_t ADDR = iotv.addr("0000");

// Valors de referència escrits al DAC
const float REF[4] = {1.0f, 3.0f, 6.0f, 9.0f};

// Tolerància acceptable entre síncron i asíncron (en volts)
const float TOL = 0.3f;

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== BasicAnalog_v2: verificació async ===");

    if (!iotv.begin()) {
        Serial.println("ERROR: begin() fallat");
        while (true) delay(1000);
    }
    Serial.println("begin() OK");

    // --- 1. Escriure valors coneguts als 4 canals DAC (costat B) ---
    Serial.println("\n[1] Escrivint valors de referencia al DAC...");
    for (uint8_t ch = 1; ch <= 4; ch++) {
        iotv.aoutv(ADDR, SIDE_B, ch, REF[ch - 1]);
        Serial.printf("  B ch%d → %.1f V\n", ch, REF[ch - 1]);
    }

    // --- 2. Esperar estabilització i llegir síncron ---
    // El BasicAnalogTiming va mostrar ~330ms d'estabilització.
    // Fem 5 lectures síncrones fins que ch1 s'assembli al valor esperat.
    Serial.println("\n[2] Esperant estabilitzacio ADC (max 2s)...");
    uint32_t t0 = millis();
    bool stable = false;
    while (millis() - t0 < 2000) {
        float v = iotv.ainv(ADDR, SIDE_A, 1);
        if (fabsf(v - REF[0]) < TOL) { stable = true; break; }
        delay(100);
    }

    if (!stable) {
        Serial.println("  AVIS: ch1 no ha estabilitzat en 2s, continua igualment");
    }

    Serial.println("  Lectura sincrona definitiva:");
    float syncVals[4];
    for (uint8_t ch = 1; ch <= 4; ch++) {
        syncVals[ch - 1] = iotv.ainv(ADDR, SIDE_A, ch);
        Serial.printf("  A ch%d (ainv):  %.2f V  (esperat ~%.1f V)  %s\n",
            ch, syncVals[ch - 1], REF[ch - 1],
            fabsf(syncVals[ch - 1] - REF[ch - 1]) < TOL ? "OK" : "DIFERENCIA");
    }

    // --- 3. Activar tramesa periòdica ---
    Serial.println("\n[3] Activant setAinFreq (200ms)...");
    iotv.setAinFreq(ADDR, 200);

    // Esperar 3 cicles = 600ms + marge
    delay(800);
    Serial.println("  Espera 800ms completada");

    // --- 4. Llegir memòria interna i comparar ---
    Serial.println("\n[4] Lectura memoria interna (iainv):");
    bool allOk = true;
    for (uint8_t ch = 1; ch <= 4; ch++) {
        float asyncV = iotv.iainv(ADDR, SIDE_A, ch);
        bool ok = fabsf(asyncV - REF[ch - 1]) < TOL;
        if (!ok) allOk = false;
        Serial.printf("  A ch%d (iainv): %.2f V  (esperat ~%.1f V)  %s\n",
            ch, asyncV, REF[ch - 1], ok ? "OK" : "*** ERROR ***");
    }

    Serial.println("\n=== RESULTAT ===");
    if (allOk) {
        Serial.println("PASS: iainv() funciona correctament");
    } else {
        Serial.println("FAIL: iainv() retorna valors incorrectes");
        Serial.println("  → Revisar el dispatcher al IoTVertebrae.cpp");
    }
    Serial.println("(el loop() continua mostrant valors cada 2s)");
    Serial.println("---");
}

void loop() {
    delay(2000);
    Serial.println("-- sinc vs async --");
    for (uint8_t ch = 1; ch <= 4; ch++) {
        float vs = iotv.ainv(ADDR, SIDE_A, ch);
        float va = iotv.iainv(ADDR, SIDE_A, ch);
        Serial.printf("  ch%d  ainv:%.2f  iainv:%.2f  diff:%.2f\n",
            ch, vs, va, fabsf(vs - va));
    }
}
