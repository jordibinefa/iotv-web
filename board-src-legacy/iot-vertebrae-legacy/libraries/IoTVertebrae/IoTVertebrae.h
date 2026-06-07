// IoTVertebrae.h  —  API pública de la biblioteca IoT-Vertebrae
// Versió 0.2 — Jordi Binefa — Formació Professional
// Compatibilitat: ESP32-S3 (head02) i ESP32-WROOM-32D legacy (head01)
//
// Les diferències de pins entre variants es defineixen a pins_arduino.h
// de cada variant del board package. Aquí es defineixen els valors
// per defecte (inactius) per garantir compilació si no estan definits.

#pragma once

#include <Arduino.h>
#include "driver/twai.h"

// ---------------------------------------------------------------------------
// Enums públics
// ---------------------------------------------------------------------------

enum IotvSide {
    SIDE_A = 0,
    SIDE_B = 1
};

enum IotvDigMode {
    DIN   = 0,   // Entrada digital
    DOUT  = 1,   // Sortida digital
    PWM   = 2,   // Sortida PWM (màxim un costat)
    TOUCH = 3,   // Entrada tàctil (només costat B)
    NONE  = 4    // Costat sense costella adjunta (no s'envia configuració)
};

// ---------------------------------------------------------------------------
// Pins CAN per defecte (sobreescrits per pins_arduino.h de cada variant)
// ---------------------------------------------------------------------------

#ifndef IOTV_CAN_TX
#define IOTV_CAN_TX  17
#endif

#ifndef IOTV_CAN_RX
#define IOTV_CAN_RX  18
#endif

// ---------------------------------------------------------------------------
// Pins de control d'alimentació per defecte
//   -1 = pin no present en aquest hardware → s'omiteix el pas de power-on
//   Sobreescrits per pins_arduino.h de cada variant:
//     S3  (head02): IOTV_CTRL_3V3=4, IOTV_CTRL_24V=2
//     legacy (head01): IOTV_CTRL_24V=2  (no té 3.3V separat)
// ---------------------------------------------------------------------------

#ifndef IOTV_CTRL_3V3
#define IOTV_CTRL_3V3  -1
#endif

#ifndef IOTV_CTRL_24V
#define IOTV_CTRL_24V  -1
#endif

// ---------------------------------------------------------------------------
// Temps de la seqüència de power-on (modificables per l'usuari)
//   IOTV_DELAY_3V3_MS : espera després d'activar el 3.3V (arrencada vèrtebres)
//   IOTV_DELAY_24V_MS : espera després d'activar el 24V  (arrencada vèrtebres)
//   IOTV_DELAY_BUS_MS : espera addicional d'estabilització del bus CAN
// ---------------------------------------------------------------------------

#ifndef IOTV_DELAY_3V3_MS
#define IOTV_DELAY_3V3_MS  1000
#endif

#ifndef IOTV_DELAY_24V_MS
#define IOTV_DELAY_24V_MS  1000
#endif

#ifndef IOTV_DELAY_BUS_MS
#define IOTV_DELAY_BUS_MS   200
#endif

// ---------------------------------------------------------------------------
// Classe principal
// ---------------------------------------------------------------------------

class IoTVertebrae {
public:
    // --- Inicialització ---
    // begin() sense arguments: usa els pins i bitrate per defecte del hardware;
    //   fa la seqüència de power-on automàticament.
    bool begin();

    // begin() amb pins i bitrate explícits; fa power-on automàticament.
    bool begin(int txPin, int rxPin, uint32_t bitrate = 100000);

    // begin() amb control explícit del power-on.
    //   doPowerOn=false: útil si l'alimentació ja és activa (reinici del µC
    //   sense tall de corrent, test bench amb font externa, etc.)
    bool begin(int txPin, int rxPin, uint32_t bitrate, bool doPowerOn);

    void end();

    // --- Vèrtebra digital: configuració ---
    void dsetup(uint8_t addr, IotvDigMode modeA, IotvDigMode modeB);

    // --- Vèrtebra digital: escriptura ---
    void dout(uint8_t addr, IotvSide side, uint8_t value);
    void doutbit(uint8_t addr, IotvSide side, uint8_t bit, uint8_t val);
    void doutpwm(uint8_t addr, IotvSide side, uint8_t bit, uint8_t val);

    // --- Vèrtebra digital: lectura (síncrona) ---
    uint8_t din(uint8_t addr, IotvSide side);

    // din() overload reporting whether a valid reply was received.
    //   ok = true  -> a frame arrived and the value is valid
    //   ok = false -> timeout (returned value is 0 and meaningless)
    // The plain din(addr, side) keeps its old behaviour (calls this with ok=nullptr).
    uint8_t din(uint8_t addr, IotvSide side, bool* ok);

    // --- Vèrtebra digital: lectura de memòria interna (no bloquejant) ---
    uint8_t idin(uint8_t addr, IotvSide side);
    uint8_t idinbit(uint8_t addr, IotvSide side, uint8_t bit);

    // --- Vèrtebra digital: informació ---
    String dversion(uint8_t addr);
    String getdsetup(uint8_t addr);

    // --- Vèrtebra analògica: lectura (síncrona) ---
    uint16_t ain(uint8_t addr, IotvSide side, uint8_t channel);
    float    ainv(uint8_t addr, IotvSide side, uint8_t channel);

    // Read all four analog channels of one side in a SINGLE CAN request.
    // Faster than calling ainv() four times (one RTR + one reply instead of four).
    // out[0..3] receive channels 1..4 in volts.
    // Returns true if a valid reply arrived; false on timeout (out left untouched).
    bool ainv4(uint8_t addr, IotvSide side, float out[4]);

    // --- Vèrtebra analògica: lectura de memòria interna (no bloquejant) ---
    float iainv(uint8_t addr, IotvSide side, uint8_t channel);
    bool  aMemValid(uint8_t addr, IotvSide side);  // true si addr/costat ha rebut almenys una dada analogica

    // --- Vèrtebra analògica: escriptura ---
    void aout(uint8_t addr, IotvSide side, uint8_t channel, uint16_t val);
    void aoutv(uint8_t addr, IotvSide side, uint8_t channel, float volts);

    // --- Vèrtebra analògica: configuració tramesa periòdica ---
    void setAinFreq(uint8_t addr, uint32_t periodMs);

    // --- Vèrtebra analògica: informació ---
    String aversion(uint8_t addr);
    String getasetup(uint8_t addr);

    // --- Callback async entrades digitals ---
    void onDinChange(void (*cb)(uint8_t addr, uint8_t valA, uint8_t valB));

    // --- Utilitats estàtiques ---
    static uint8_t addr(const char* binStr);
    static float   ain2v(uint16_t raw);
    static uint16_t v2aout(float volts);

private:
    bool _initialized = false;

    // --- Dispatcher FreeRTOS ---
    QueueHandle_t _qSync       = nullptr;
    QueueHandle_t _qAsync      = nullptr;
    TaskHandle_t  _hDispatcher = nullptr;
    void (*_asyncCallback)(uint8_t addr, uint8_t valA, uint8_t valB) = nullptr;
    static void _dispatcherTask(void* pv);

    // --- Memòria interna (no bloquejant) ---
    uint8_t _iMem[16][2];        // [addr][side] entrades digitals
    float   _aMem[16][2][4];     // [addr][side][canal-1] entrades analògiques
    bool    _iMemValid[16];      // cert si l'adreça digital té dades
    bool    _aMemValid[16][2];   // cert si l'adreça/costat analògic té dades

    // Seqüència interna de power-on (cridada des de begin())
    void _powerOn();

    // Primitives de transport (implementades a IoTVertebrae_can_lowlevel.cpp)
    bool _sendMsg(const twai_message_t &msg);
    bool _recvMsg(twai_message_t &msg);

    // Read the raw 8-byte analog reply of one side with a single RTR request.
    // raw[0..3] receive the 4 channels (16-bit each). Returns true on success,
    // false on timeout or short reply. Shared by ain(), ainv() and ainv4().
    bool _ainRaw4(uint8_t addr, IotvSide side, uint16_t raw[4]);

    // Constructors de missatge CAN (implementats a IoTVertebrae_can_lowlevel.cpp)
    twai_message_t _ainMsg(uint8_t addr, IotvSide side);
    twai_message_t _aoutMsg(uint8_t addr, IotvSide side, uint8_t ndac, uint16_t value);
    twai_message_t _doutMsg(uint8_t addr, IotvSide side, uint8_t value);
    twai_message_t _doutbitMsg(uint8_t addr, IotvSide side, uint8_t posbyte, uint8_t value);
    twai_message_t _doutpwmMsg(uint8_t addr, IotvSide side, uint8_t bit, uint8_t value);
    twai_message_t _dinMsg(uint8_t addr);
    twai_message_t _dversionMsg(uint8_t addr);
    twai_message_t _aversionMsg(uint8_t addr);
};

// Instància global predefinida (com Serial a Arduino)
extern IoTVertebrae iotv;
