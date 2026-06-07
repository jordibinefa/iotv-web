// FullDemo_v2.ino  —  Demo completa IoT-Vertebrae
// Biblioteca IoT-Vertebrae
// Jordi Binefa - Formació Professional
//
// CONNEXIONS (IoT-Vertebrae ESP32-S3, head02):
//   CAN TX: GPIO 17  |  CAN RX: GPIO 18
//   Control alimentació: CTRL_ESP_3 (GPIO 4) + CTRL_ESP_24 (GPIO 2)
//
// CONNEXIONS (IoT-Vertebrae ESP32 legacy, head01):
//   CAN TX: GPIO 27  |  CAN RX: GPIO 26
//   Control alimentació: CTRL_ESP (GPIO 2)  <- UN SOL PIN
//
// Configuració hardware:
//   Vèrtebra digital  a adreça "0000": costat A = DIN, costat B = DOUT
//   Vèrtebra analògica a adreça "0000": costat A = ain, costat B = aout
//
// IMPORTANT: Les dues vèrtebres comparteixen adreça "0000" però tipus diferent
//   (digital i analògica). Això és possible perquè usen rangs d'ID CAN
//   disjunts: digital usa IDs 800-815, analògica usa IDs 16-31 i 784-799.
//
// Demostra:
//   [D] din()      — lectura digital síncrona
//   [D] din(.,&ok) — lectura digital síncrona amb detecció de timeout
//   [D] idin()     — lectura digital memòria interna (no bloquejant)
//   [D] idinbit()  — lectura bit individual de memòria
//   [D] dout()     — escriptura digital byte sencer
//   [D] doutbit()  — escriptura bit individual
//   [D] dversion() — versió firmware digital
//   [D] getdsetup()— configuració actual digital
//   [A] ainv()     — lectura analògica síncrona en volts
//   [A] ainv4()    — lectura dels 4 canals d'un costat en una sola petició
//   [A] iainv()    — lectura analògica memòria interna (no bloquejant)
//   [A] aoutv()    — escriptura analògica en volts
//   [A] setAinFreq()— tramesa periòdica analògica
//   [A] aversion() — versió firmware analògic
//   [A] getasetup()— configuració actual analògica
//   [CB] onDinChange() — callback async canvis digitals
//
// NOTA callback async:
//   S'executa des del dispatcher (core 0). No usar Serial directament.
//   Usar flag volatile i processar al loop() (core 1).

#include <IoTVertebrae.h>

// Les dues vèrtebres a la mateixa adreça física "0000"
const uint8_t ADDR = iotv.addr("0000");

// --- Callback async entrades digitals ---
volatile bool     cbFired = false;
volatile uint8_t  cbValA  = 0;
volatile uint8_t  cbValB  = 0;
volatile uint8_t  cbAddr  = 0;

void onDigitalChange(uint8_t addr, uint8_t valA, uint8_t valB) {
    cbAddr  = addr;
    cbValA  = valA;
    cbValB  = valB;
    cbFired = true;
}

// --- Helpers d'impressió ---
void printBin8(uint8_t v) {
    for (int i = 7; i >= 0; i--)
        Serial.print((v >> i) & 1);
}

void printSection(const char* title) {
    Serial.println();
    Serial.print("=== ");
    Serial.print(title);
    Serial.println(" ===");
}

// ============================================================
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("FullDemo_v2 — IoT-Vertebrae");
    Serial.println("============================");

    // Power-on i inici CAN en una sola crida
    if (!iotv.begin()) {
        Serial.println("ERROR: begin() fallat");
        while (true) delay(1000);
    }
    Serial.println("begin() OK (power-on + CAN inicialitzat)");

    // ----------------------------------------------------------
    // VÈRTEBRA DIGITAL
    // ----------------------------------------------------------
    printSection("Vèrtebra digital");

    Serial.print("Firmware:     ");
    Serial.println(iotv.dversion(ADDR));

    iotv.dsetup(ADDR, DIN, DOUT);
    delay(50);

    Serial.print("Configuració: ");
    Serial.println(iotv.getdsetup(ADDR));

    // Registrar callback async
    iotv.onDinChange(onDigitalChange);
    Serial.println("Callback onDinChange registrat");

    // ----------------------------------------------------------
    // VÈRTEBRA ANALÒGICA
    // ----------------------------------------------------------
    printSection("Vèrtebra analògica");

    Serial.print("Firmware:     ");
    Serial.println(iotv.aversion(ADDR));

    Serial.print("Configuració: ");
    Serial.println(iotv.getasetup(ADDR));

    // Escriure valors de referència als 4 canals DAC (costat B)
    // per tenir senyals conegudes a les entrades analògiques (costat A)
    Serial.println("Escrivint valors referencia al DAC (B):");
    const float refV[4] = {2.0f, 4.0f, 6.0f, 8.0f};
    for (uint8_t ch = 1; ch <= 4; ch++) {
        iotv.aoutv(ADDR, SIDE_B, ch, refV[ch - 1]);
        Serial.printf("  B ch%d = %.1f V\n", ch, refV[ch - 1]);
    }

    // Esperar estabilització ADC (~330ms mesurat al BasicAnalogTiming)
    delay(500);

    // Activar tramesa periòdica analògica cada 200 ms
    iotv.setAinFreq(ADDR, 200);
    Serial.println("setAinFreq(200ms) activat");

    // Esperar primer cicle async
    delay(300);

    // ----------------------------------------------------------
    // VERIFICACIÓ SETUP
    // ----------------------------------------------------------
    printSection("Verificació setup");

    Serial.println("Lectura sincrona inicial (ainv):");
    for (uint8_t ch = 1; ch <= 4; ch++) {
        float v = iotv.ainv(ADDR, SIDE_A, ch);
        Serial.printf("  A ch%d: %.2f V  (ref %.1f V)  %s\n",
            ch, v, refV[ch - 1],
            fabsf(v - refV[ch - 1]) < 0.3f ? "OK" : "DIFERENCIA");
    }

    Serial.println("Lectura memoria interna inicial (iainv):");
    for (uint8_t ch = 1; ch <= 4; ch++) {
        float v = iotv.iainv(ADDR, SIDE_A, ch);
        Serial.printf("  A ch%d: %.2f V  (ref %.1f V)  %s\n",
            ch, v, refV[ch - 1],
            fabsf(v - refV[ch - 1]) < 0.3f ? "OK" : "DIFERENCIA");
    }

    Serial.println("\nInicialitzacio completada. Entrant al loop()...");
    Serial.println("(Canvia les entrades digitals per veure el callback async)");
    Serial.println("---");
}

// ============================================================
void loop() {
    static uint32_t lastPrint = 0;
    static uint8_t  pattern   = 0x01;   // patró de desplaçament DOUT
    static float    vOut      = 0.0f;   // tensió sortida analògica
    static float    vDir      = 1.0f;   // direcció ona triangular
    static uint8_t  togBit    = 0;      // bit alternat per doutbit

    // ----------------------------------------------------------
    // Processar callback async (segur des del core 1)
    // ----------------------------------------------------------
    if (cbFired) {
        cbFired = false;
        Serial.print("[ASYNC DIN] addr=");
        Serial.print(cbAddr);
        Serial.print("  A=0b");
        printBin8(cbValA);
        Serial.print("  B=0b");
        printBin8(cbValB);
        Serial.println();
    }

    // ----------------------------------------------------------
    // Cada 2 segons: exercici complet de totes les funcions
    // ----------------------------------------------------------
    if (millis() - lastPrint < 2000) return;
    lastPrint = millis();

    Serial.println("\n--- cicle ---");

    // ---- DIGITAL: lectura ----
    uint8_t dinA = iotv.din(ADDR, SIDE_A);
    Serial.print("[D] din  A (sinc): 0b"); printBin8(dinA); Serial.println();

    // din() amb deteccio de timeout: distingeix un 0 real d'una manca de resposta
    bool dinOk = false;
    uint8_t dinAok = iotv.din(ADDR, SIDE_A, &dinOk);
    Serial.print("[D] din  A (&ok):  0b"); printBin8(dinAok);
    Serial.print("  ok="); Serial.println(dinOk ? "true" : "false");

    uint8_t idinA = iotv.idin(ADDR, SIDE_A);
    Serial.print("[D] idin A (mem):  0b"); printBin8(idinA); Serial.println();

    Serial.print("[D] idinbit A bit0: ");
    Serial.println(iotv.idinbit(ADDR, SIDE_A, 0));

    // ---- DIGITAL: escriptura ----
    iotv.dout(ADDR, SIDE_B, pattern);
    Serial.print("[D] dout B: 0b"); printBin8(pattern); Serial.println();
    pattern = (pattern == 0x80) ? 0x01 : (pattern << 1);

    togBit ^= 1;
    iotv.doutbit(ADDR, SIDE_B, 0, togBit);
    Serial.print("[D] doutbit B bit0: ");
    Serial.println(togBit);

    // ---- ANALÒGIC: lectura síncrona ----
    Serial.println("[A] ainv (sinc):");
    for (uint8_t ch = 1; ch <= 4; ch++) {
        Serial.printf("      ch%d: %.2f V\n", ch, iotv.ainv(ADDR, SIDE_A, ch));
    }

    // ---- ANALÒGIC: lectura dels 4 canals en una sola peticio (mes rapid) ----
    // ainv4() fa una unica peticio RTR i retorna ok global (false si timeout).
    float v4[4];
    bool ain4Ok = iotv.ainv4(ADDR, SIDE_A, v4);
    Serial.print("[A] ainv4 (1 peticio): ");
    if (ain4Ok) {
        Serial.println();
        for (uint8_t ch = 0; ch < 4; ch++) {
            Serial.printf("      ch%d: %.2f V\n", ch + 1, v4[ch]);
        }
    } else {
        Serial.println("timeout (ok=false)");
    }

    // ---- ANALÒGIC: lectura memòria interna ----
    Serial.println("[A] iainv (mem):");
    for (uint8_t ch = 1; ch <= 4; ch++) {
        Serial.printf("      ch%d: %.2f V\n", ch, iotv.iainv(ADDR, SIDE_A, ch));
    }

    // ---- ANALÒGIC: escriptura (ona triangular 0-10V al ch1) ----
    iotv.aoutv(ADDR, SIDE_B, 1, vOut);
    Serial.printf("[A] aoutv B ch1: %.1f V\n", vOut);
    vOut += vDir;
    if (vOut >= 10.0f || vOut <= 0.0f) vDir = -vDir;
}
