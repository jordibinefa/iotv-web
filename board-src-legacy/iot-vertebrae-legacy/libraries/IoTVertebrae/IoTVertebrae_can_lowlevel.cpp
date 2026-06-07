// IoTVertebrae_can_lowlevel.cpp  —  capa baixa CAN/TWAI
// Port de can_iotv.py a C++ amb el driver TWAI natiu de l'ESP32.
// Cobreix: _powerOn(), begin(), end() (apagat), _sendMsg(), _recvMsg(),
//          constructors de missatges i helpers de conversió.

#include "IoTVertebrae.h"
#include "driver/twai.h"

// ---------------------------------------------------------------------------
// Constants internes de protocol (secció 4 del document d'arquitectura)
// ---------------------------------------------------------------------------
static constexpr uint32_t BASE_DIG      = 800;  // base ID vèrtebra digital
static constexpr uint32_t BASE_AIN      = 16;   // base ID ain request
static constexpr uint32_t BASE_AOUT     = 784;  // base ID aout
static constexpr uint32_t BASE_AVER     = 512;  // offset per aversion
static constexpr uint32_t SIDE_B_OFFSET = 256;  // offset ain request costat B

static constexpr uint32_t TIMEOUT_RCV_MS = 500; // equivalent a TIMEOUT_RCV=0.5s

// ---------------------------------------------------------------------------
// _powerOn()  —  seqüència d'encesa de l'alimentació del bus
//
// Ordre: primer 3.3V (alimenta els µC de les vèrtebres), després 24V
// (alimenta actuadors i la part de potència). Si un pin val -1, el pas
// corresponent s'omet (el hardware no té aquell rail controlat per software).
//
// Els temps per defecte (IOTV_DELAY_3V3_MS, IOTV_DELAY_24V_MS,
// IOTV_DELAY_BUS_MS) es defineixen a IoTVertebrae.h i es poden redefinir
// per l'usuari abans d'incloure la capçalera.
// ---------------------------------------------------------------------------

void IoTVertebrae::_powerOn() {
    if (IOTV_CTRL_3V3 >= 0) {
        pinMode(IOTV_CTRL_3V3, OUTPUT);
        digitalWrite(IOTV_CTRL_3V3, HIGH);
        delay(IOTV_DELAY_3V3_MS);
    }
    if (IOTV_CTRL_24V >= 0) {
        pinMode(IOTV_CTRL_24V, OUTPUT);
        digitalWrite(IOTV_CTRL_24V, HIGH);
        delay(IOTV_DELAY_24V_MS);
    }
    // Estabilització del bus CAN (només si s'ha activat algun rail)
    if (IOTV_CTRL_3V3 >= 0 || IOTV_CTRL_24V >= 0) {
        delay(IOTV_DELAY_BUS_MS);
    }
}

// ---------------------------------------------------------------------------
// begin()  —  sobrecàrregues
// ---------------------------------------------------------------------------

// begin() sense arguments: pins i bitrate per defecte, power-on automàtic.
bool IoTVertebrae::begin() {
    return begin(IOTV_CAN_TX, IOTV_CAN_RX, 100000, true);
}

// begin() amb pins i bitrate explícits, power-on automàtic.
bool IoTVertebrae::begin(int txPin, int rxPin, uint32_t bitrate) {
    return begin(txPin, rxPin, bitrate, true);
}

// begin() amb control explícit del power-on.
//   doPowerOn=false: l'alimentació ja és activa (reinici sense tall de
//   corrent, font externa de laboratori, etc.)
bool IoTVertebrae::begin(int txPin, int rxPin, uint32_t bitrate, bool doPowerOn) {
    if (doPowerOn) _powerOn();

    twai_general_config_t g_config =
        TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)txPin, (gpio_num_t)rxPin,
                                    TWAI_MODE_NORMAL);
    // Accepta tots els IDs (equivalent a no filtrar)
    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    twai_timing_config_t t_config;
    if (bitrate == 100000) {
        t_config = TWAI_TIMING_CONFIG_100KBITS();
    } else if (bitrate == 250000) {
        t_config = TWAI_TIMING_CONFIG_250KBITS();
    } else if (bitrate == 500000) {
        t_config = TWAI_TIMING_CONFIG_500KBITS();
    } else {
        // Per defecte 100 kbps si el valor no és reconegut
        t_config = TWAI_TIMING_CONFIG_100KBITS();
    }

    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK)
        return false;
    if (twai_start() != ESP_OK)
        return false;

    // Inicialitzar memòria interna a zero
    memset(_iMem,      0, sizeof(_iMem));
    memset(_aMem,      0, sizeof(_aMem));
    memset(_iMemValid, 0, sizeof(_iMemValid));
    memset(_aMemValid, 0, sizeof(_aMemValid));

    // Crear cues del dispatcher (profunditat 16 missatges cadascuna)
    _qSync  = xQueueCreate(16, sizeof(twai_message_t));
    _qAsync = xQueueCreate(16, sizeof(twai_message_t));

    // Arrencar el task dispatcher (core 0, prioritat 5, stack 4KB)
    xTaskCreatePinnedToCore(_dispatcherTask, "iotv_disp", 4096, this,
                            5, &_hDispatcher, 0);

    _initialized = true;
    return true;
}

// ---------------------------------------------------------------------------
// end()  —  atura el driver TWAI i apaga l'alimentació
//
// Ordre d'apagat invers al d'encesa: primer s'atura el driver (allibera
// el perifèric), després es talla 24V i finalment 3.3V.
// ---------------------------------------------------------------------------

void IoTVertebrae::end() {
    if (!_initialized) return;

    // Aturar el dispatcher primer per evitar accessos al driver mentre s'elimina
    if (_hDispatcher) {
        vTaskDelete(_hDispatcher);
        _hDispatcher = nullptr;
    }
    if (_qSync) {
        vQueueDelete(_qSync);
        _qSync = nullptr;
    }
    if (_qAsync) {
        vQueueDelete(_qAsync);
        _qAsync = nullptr;
    }
    twai_stop();
    twai_driver_uninstall();
    _initialized = false;

    // Apagar alimentació (ordre invers a _powerOn)
    if (IOTV_CTRL_24V >= 0) {
        digitalWrite(IOTV_CTRL_24V, LOW);
        delay(50);  // petit marge per a descàrrega de condensadors
    }
    if (IOTV_CTRL_3V3 >= 0) {
        digitalWrite(IOTV_CTRL_3V3, LOW);
    }
}

// ---------------------------------------------------------------------------
// _sendMsg() i _recvMsg()  —  equivalent a send_can() / recv_can()
// ---------------------------------------------------------------------------

// Envia un missatge TWAI. Retorna true si OK.
// vTaskDelay(1ms) post-send per evitar que el propi emissor llegeixi
// el seu missatge (equivalent a sleep(0.001) del Python original).
bool IoTVertebrae::_sendMsg(const twai_message_t &msg) {
    esp_err_t ret = twai_transmit(&msg, pdMS_TO_TICKS(100));
    vTaskDelay(pdMS_TO_TICKS(1));
    return (ret == ESP_OK);
}

// Rep un missatge de la cua síncrona (_qSync) amb timeout TIMEOUT_RCV_MS.
// El dispatcher és qui consumeix twai_receive i classifica els missatges.
// Retorna true si s'ha rebut un missatge vàlid; false en timeout.
bool IoTVertebrae::_recvMsg(twai_message_t &msg) {
    if (_qSync) {
        return xQueueReceive(_qSync, &msg, pdMS_TO_TICKS(TIMEOUT_RCV_MS)) == pdTRUE;
    }
    // Fallback sense dispatcher (no hauria de passar mai si begin() s'ha cridat)
    esp_err_t ret = twai_receive(&msg, pdMS_TO_TICKS(TIMEOUT_RCV_MS));
    return (ret == ESP_OK);
}

// ---------------------------------------------------------------------------
// Helpers de conversió  —  ain2v() i v2aout()
// ---------------------------------------------------------------------------

// Converteix el valor cru de 16 bits de l'ADC (0–26624) a volts (-10V..+10V).
// Equivalent Python: round((((20*float(ainValue))/26624)-10)*100)/100
float IoTVertebrae::ain2v(uint16_t raw) {
    float v = ((20.0f * (float)raw) / 26624.0f) - 10.0f;
    return roundf(v * 100.0f) / 100.0f;
}

// Converteix volts (0.0–10.0) al valor cru de 12 bits (0–4095) per al DAC.
// Clamp als límits per evitar escriptura accidental a l'EEPROM del DAC
// (valors > 4095 tenen efecte lateral al firmware de la vèrtebra analògica).
uint16_t IoTVertebrae::v2aout(float voltage) {
    int32_t val = (int32_t)roundf(voltage * 4095.0f / 10.0f);
    if (val < 0)    val = 0;
    if (val > 4095) val = 4095;
    return (uint16_t)val;
}

// ---------------------------------------------------------------------------
// Constructors de missatge  —  un per operació
// ---------------------------------------------------------------------------

// Helper intern: omple els camps comuns de twai_message_t.
static void _initMsg(twai_message_t &m, uint32_t id, bool rtr, uint8_t dlc) {
    memset(&m, 0, sizeof(m));
    m.identifier       = id;
    m.extd             = 0;        // frame estàndard (11 bits), no extès
    m.rtr              = rtr ? 1 : 0;
    m.data_length_code = dlc;
}

// --- ainMsg ---
// Request RTR per llegir entrades analògiques d'un costat.
// Python: arbitration_id = 16 + i2cAddr + (0 si A, 256 si B), RTR, DLC=0
twai_message_t IoTVertebrae::_ainMsg(uint8_t addr, IotvSide side) {
    twai_message_t m;
    uint32_t id = BASE_AIN + addr + (side == SIDE_B ? SIDE_B_OFFSET : 0);
    _initMsg(m, id, /*rtr=*/true, 0);
    return m;
}

// --- aoutMsg ---
// Escriptura analògica d'un canal DAC.
// Python: arbitration_id = 784 + i2cAddr, DLC=3
// cmd = (2 si A, 18 si B) + (0/32/64/96 per canal 1/2/3/4)
twai_message_t IoTVertebrae::_aoutMsg(uint8_t addr, IotvSide side,
                                       uint8_t ndac, uint16_t value) {
    twai_message_t m;
    _initMsg(m, BASE_AOUT + addr, /*rtr=*/false, 3);

    uint8_t sideOffset = (side == SIDE_A) ? 2 : 18;
    uint8_t chOffset;
    switch (ndac) {
        case 1:  chOffset =  0; break;
        case 2:  chOffset = 32; break;
        case 3:  chOffset = 64; break;
        case 4:  chOffset = 96; break;
        default: chOffset =  0; break;
    }
    m.data[0] = sideOffset + chOffset;
    m.data[1] = value / 256;
    m.data[2] = value % 256;
    return m;
}

// --- doutMsg ---
// Escriptura del byte complet a un costat digital.
// Python: arbitration_id = 800 + i2cAddr, DLC=2
// cmd: 2 si side=A, 18 si side=B
twai_message_t IoTVertebrae::_doutMsg(uint8_t addr, IotvSide side, uint8_t value) {
    twai_message_t m;
    _initMsg(m, BASE_DIG + addr, /*rtr=*/false, 2);
    m.data[0] = (side == SIDE_A) ? 2 : 18;
    m.data[1] = value;
    return m;
}

// --- doutbitMsg ---
// Escriptura d'un bit individual al costat digital.
// Python: cmd = (10 si A, 26 si B) + 32*posbyte
twai_message_t IoTVertebrae::_doutbitMsg(uint8_t addr, IotvSide side,
                                          uint8_t posbyte, uint8_t value) {
    twai_message_t m;
    _initMsg(m, BASE_DIG + addr, /*rtr=*/false, 2);
    uint8_t base = (side == SIDE_A) ? 10 : 26;
    m.data[0] = base + 32 * posbyte;
    m.data[1] = value;
    return m;
}

// --- doutpwmMsg ---
// Escriptura PWM a un bit (secció 4.2.4).
// cmd = 32*bit + (11 si A, 27 si B)
twai_message_t IoTVertebrae::_doutpwmMsg(uint8_t addr, IotvSide side,
                                          uint8_t bit, uint8_t value) {
    twai_message_t m;
    _initMsg(m, BASE_DIG + addr, /*rtr=*/false, 2);
    uint8_t base = (side == SIDE_A) ? 11 : 27;
    m.data[0] = 32 * bit + base;
    m.data[1] = value;
    return m;
}

// --- dinMsg ---
// Request RTR per llegir entrades digitals.
// Python: arbitration_id = 800 + i2cAddr, RTR, DLC=0
twai_message_t IoTVertebrae::_dinMsg(uint8_t addr) {
    twai_message_t m;
    _initMsg(m, BASE_DIG + addr, /*rtr=*/true, 0);
    return m;
}

// --- dversionMsg ---
// Request RTR per llegir versió/configuració de la vèrtebra digital.
// Idèntic a dinMsg: mateixa ID i RTR; la vèrtebra retorna cfg+versió+valors.
twai_message_t IoTVertebrae::_dversionMsg(uint8_t addr) {
    twai_message_t m;
    _initMsg(m, BASE_DIG + addr, /*rtr=*/true, 0);
    return m;
}

// --- aversionMsg ---
// Request RTR per llegir versió/configuració de la vèrtebra analògica.
// Python: arbitration_id = 16 + i2cAddr + 512, RTR, DLC=0
twai_message_t IoTVertebrae::_aversionMsg(uint8_t addr) {
    twai_message_t m;
    _initMsg(m, BASE_AIN + addr + BASE_AVER, /*rtr=*/true, 0);
    return m;
}
