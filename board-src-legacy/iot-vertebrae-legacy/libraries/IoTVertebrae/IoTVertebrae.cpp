// IoTVertebrae.cpp  —  API pública (capa alta)
// Mètodes públics: dsetup, dout, doutbit, doutpwm, din, ain, ainv,
//                  aout, aoutv, dversion, getdsetup, aversion, getasetup,
//                  idin, idinbit, iainv, setAinFreq, onDinChange,
//                  addr (estàtic), _dispatcherTask (intern)
//
// La capa baixa (begin, end, _powerOn, _sendMsg, _recvMsg, constructors
// de missatge) està a IoTVertebrae_can_lowlevel.cpp.

#include "IoTVertebrae.h"

// Instància global predefinida (com Serial a Arduino)
IoTVertebrae iotv;

// ---------------------------------------------------------------------------
// dsetup()  —  configura els modes dels dos costats d'una vèrtebra digital
//
// Protocol (secció 4.2.1 del document d'arquitectura):
//   Missatge principal: ID=800+addr, DLC=3, [0, d1, d2]
//     d1: 0 si A=dout/pwm/none, 255 si A=din
//     d2: 0 si B=dout/pwm/none, 255 si B=din
//   Si A=pwm: missatge addicional [4, 0]
//   Si B=pwm: missatge addicional [4, 1]
//   Si B=touch: missatge addicional [7, 1]
//   Si els dos costats són NONE: no s'envia res
// ---------------------------------------------------------------------------

void IoTVertebrae::dsetup(uint8_t addr, IotvDigMode modeA, IotvDigMode modeB) {
    if (modeA == NONE && modeB == NONE) return;

    twai_message_t m;
    memset(&m, 0, sizeof(m));
    m.identifier       = 800 + addr;
    m.extd             = 0;
    m.rtr              = 0;
    m.data_length_code = 3;
    m.data[0] = 0;
    // NONE s'envia com a 0 (equivalent a DOUT); no hi ha costella adjunta
    m.data[1] = (modeA == DIN) ? 255 : 0;
    m.data[2] = (modeB == DIN) ? 255 : 0;
    _sendMsg(m);

    // Missatge secundari per a modes especials
    if (modeA == PWM) {
        memset(&m, 0, sizeof(m));
        m.identifier       = 800 + addr;
        m.extd             = 0;
        m.rtr              = 0;
        m.data_length_code = 2;
        m.data[0] = 4;
        m.data[1] = 0;   // costat A
        _sendMsg(m);
    } else if (modeB == PWM) {
        memset(&m, 0, sizeof(m));
        m.identifier       = 800 + addr;
        m.extd             = 0;
        m.rtr              = 0;
        m.data_length_code = 2;
        m.data[0] = 4;
        m.data[1] = 1;   // costat B
        _sendMsg(m);
    } else if (modeB == TOUCH) {
        memset(&m, 0, sizeof(m));
        m.identifier       = 800 + addr;
        m.extd             = 0;
        m.rtr              = 0;
        m.data_length_code = 2;
        m.data[0] = 7;
        m.data[1] = 1;
        _sendMsg(m);
    }
}

// ---------------------------------------------------------------------------
// dout()  —  escriu un byte complet a un costat digital
// ---------------------------------------------------------------------------

void IoTVertebrae::dout(uint8_t addr, IotvSide side, uint8_t value) {
    twai_message_t m = _doutMsg(addr, side, value);
    _sendMsg(m);
}

// ---------------------------------------------------------------------------
// doutbit()  —  escriu un bit individual a un costat digital
// ---------------------------------------------------------------------------

void IoTVertebrae::doutbit(uint8_t addr, IotvSide side, uint8_t bit, uint8_t val) {
    twai_message_t m = _doutbitMsg(addr, side, bit, val);
    _sendMsg(m);
}

// ---------------------------------------------------------------------------
// doutpwm()  —  escriu valor PWM (0-255) a un bit del costat configurat
// ---------------------------------------------------------------------------

void IoTVertebrae::doutpwm(uint8_t addr, IotvSide side, uint8_t bit, uint8_t val) {
    twai_message_t m = _doutpwmMsg(addr, side, bit, val);
    _sendMsg(m);
}

// ---------------------------------------------------------------------------
// din()  —  llegeix el byte d'entrades digitals d'un costat (síncrona)
//
// Protocol: enviar RTR (dinMsg), esperar resposta DLC=5:
//   [byRibCfg, verMajor, verMinor, valA, valB]
// El valor arriba invertit (actiu baix); es nega per retornar actiu alt.
// Retorna 0 en cas de timeout.
// ---------------------------------------------------------------------------

uint8_t IoTVertebrae::din(uint8_t addr, IotvSide side) {
    return din(addr, side, nullptr);
}

// din() overload: reports through *ok whether a valid reply arrived.
// On timeout sets *ok=false and returns 0; on success sets *ok=true.
uint8_t IoTVertebrae::din(uint8_t addr, IotvSide side, bool* ok) {
    twai_message_t req = _dinMsg(addr);
    _sendMsg(req);

    twai_message_t resp;
    if (!_recvMsg(resp) || resp.data_length_code < 5) {
        if (ok) *ok = false;
        return 0;
    }

    if (ok) *ok = true;
    uint8_t raw = (side == SIDE_A) ? resp.data[3] : resp.data[4];
    return ~raw;
}

// ---------------------------------------------------------------------------
// dversion()  —  retorna la versió del firmware de la vèrtebra digital
//
// Resposta DLC=5: [byRibCfg, verMajor, verMinor, valA, valB]
// Retorna "major.minor" (ex: "1.2"). Retorna "" en timeout.
// ---------------------------------------------------------------------------

String IoTVertebrae::dversion(uint8_t addr) {
    twai_message_t req = _dversionMsg(addr);
    _sendMsg(req);

    twai_message_t resp;
    if (!_recvMsg(resp)) return "";
    if (resp.data_length_code < 3) return "";

    return String(resp.data[1]) + "." + String(resp.data[2]);
}

// ---------------------------------------------------------------------------
// getdsetup()  —  retorna la configuració actual de la vèrtebra digital
//
// Llegeix byRibCfg (byte 0 de la resposta) i el descodifica
// segons la taula de la secció 4.4 del document.
// Retorna string tipus "A:dout, B:din".
// ---------------------------------------------------------------------------

String IoTVertebrae::getdsetup(uint8_t addr) {
    twai_message_t req = _dversionMsg(addr);
    _sendMsg(req);

    twai_message_t resp;
    if (!_recvMsg(resp)) return "";
    if (resp.data_length_code < 1) return "";

    uint8_t cfg = resp.data[0];
    switch (cfg) {
        case 17:  return "A:din, B:din";
        case 18:  return "A:dout, B:din";
        case 33:  return "A:din, B:dout";
        case 34:  return "A:dout, B:dout";
        case 20:  return "A:pwm, B:din";
        case 36:  return "A:pwm, B:dout";
        case 65:  return "A:din, B:pwm";
        case 66:  return "A:dout, B:pwm";
        case 129: return "A:din, B:touch";
        case 130: return "A:dout, B:touch";
        case 132: return "A:pwm, B:touch";
        case 0:   return "A:none, B:none";
        default:
            char buf[16];
            snprintf(buf, sizeof(buf), "cfg=0x%02X", cfg);
            return String(buf);
    }
}

// ---------------------------------------------------------------------------
// ain()  —  llegeix un canal analògic en valor cru (0-26624) (síncrona)
//
// Protocol (secció 4.2.6):
//   Request RTR: ID = 16 + addr + (0 si SIDE_A, 256 si SIDE_B)
//   Response DLC=8: [ch1_MSB, ch1_LSB, ch2_MSB, ch2_LSB, ...]
// channel: 1-4 → índex de byte 0/2/4/6
// Retorna 0 en timeout o canal invàlid.
// ---------------------------------------------------------------------------

// _ainRaw4()  —  reads the raw 8-byte analog reply of one side (single RTR).
// raw[0..3] receive channels 1..4 as 16-bit big-endian values (sync format).
// Returns false on timeout or short reply.
bool IoTVertebrae::_ainRaw4(uint8_t addr, IotvSide side, uint16_t raw[4]) {
    twai_message_t req = _ainMsg(addr, side);
    _sendMsg(req);

    twai_message_t resp;
    if (!_recvMsg(resp)) return false;
    if (resp.data_length_code < 8) return false;

    for (uint8_t ch = 0; ch < 4; ch++) {
        uint8_t idx = ch * 2;
        raw[ch] = ((uint16_t)resp.data[idx] << 8) | resp.data[idx + 1];
    }
    return true;
}

uint16_t IoTVertebrae::ain(uint8_t addr, IotvSide side, uint8_t channel) {
    if (channel < 1 || channel > 4) return 0;
    uint16_t raw[4];
    if (!_ainRaw4(addr, side, raw)) return 0;
    return raw[channel - 1];
}

// ---------------------------------------------------------------------------
// ainv()  —  llegeix un canal analògic en volts (float, rang aprox. -10..+10V)
// ---------------------------------------------------------------------------

float IoTVertebrae::ainv(uint8_t addr, IotvSide side, uint8_t channel) {
    return ain2v(ain(addr, side, channel));
}

// ---------------------------------------------------------------------------
// ainv4()  —  reads all four channels of one side in a single CAN request.
// Faster than four ainv() calls (one RTR + one reply). out[0..3] = ch1..4 in V.
// Returns true on success; false on timeout (out left untouched).
// ---------------------------------------------------------------------------

bool IoTVertebrae::ainv4(uint8_t addr, IotvSide side, float out[4]) {
    uint16_t raw[4];
    if (!_ainRaw4(addr, side, raw)) return false;
    // Actualitzar _aMem per mantenir coherencia amb iainv() i el bucle ain/change.
    // Sense aixo, una lectura sincrona (ain/req) no es reflecteix a la memoria
    // interna i el bucle ain/change del head publica un canvi espuri just despres.
    uint8_t sideIdx = (side == SIDE_B) ? 1 : 0;
    for (uint8_t ch = 0; ch < 4; ch++) {
        out[ch] = ain2v(raw[ch]);
        if (addr < 16) _aMem[addr][sideIdx][ch] = out[ch];
    }
    if (addr < 16) _aMemValid[addr][sideIdx] = true;
    return true;
}

// ---------------------------------------------------------------------------
// aout()  —  escriu valor cru (0-4095) a un canal DAC
// ---------------------------------------------------------------------------

void IoTVertebrae::aout(uint8_t addr, IotvSide side, uint8_t channel, uint16_t val) {
    twai_message_t m = _aoutMsg(addr, side, channel, val);
    _sendMsg(m);
}

// ---------------------------------------------------------------------------
// aoutv()  —  escriu en volts (0.0-10.0) a un canal DAC
// ---------------------------------------------------------------------------

void IoTVertebrae::aoutv(uint8_t addr, IotvSide side, uint8_t channel, float volts) {
    aout(addr, side, channel, v2aout(volts));
}

// ---------------------------------------------------------------------------
// aversion()  —  llegeix versió de la vèrtebra analògica
//
// Protocol: RTR a ID = 16 + addr + 512
// Retorna "major.minor". Retorna "" en timeout.
// ---------------------------------------------------------------------------

String IoTVertebrae::aversion(uint8_t addr) {
    twai_message_t req = _aversionMsg(addr);
    _sendMsg(req);

    twai_message_t resp;
    if (!_recvMsg(resp)) return "";
    if (resp.data_length_code < 3) return "";

    return String(resp.data[1]) + "." + String(resp.data[2]);
}

// ---------------------------------------------------------------------------
// getasetup()  —  retorna la configuració ain/aout de la vèrtebra analògica
//
// Byte 0 de la resposta = byRibCfg analògic.
// Bit 0: costat A (0=ain, 1=aout) — bit 1: costat B (0=ain, 1=aout)
// ---------------------------------------------------------------------------

String IoTVertebrae::getasetup(uint8_t addr) {
    twai_message_t req = _aversionMsg(addr);
    _sendMsg(req);

    twai_message_t resp;
    if (!_recvMsg(resp)) return "";
    if (resp.data_length_code < 1) return "";

    uint8_t cfg = resp.data[0];
    const char* modeA = (cfg & 0x01) ? "aout" : "ain";
    const char* modeB = (cfg & 0x02) ? "aout" : "ain";

    String result = "A:";
    result += modeA;
    result += ", B:";
    result += modeB;
    return result;
}

// ---------------------------------------------------------------------------
// addr()  —  converteix adreça binària en string a byte (0-15)
// Ex: addr("0101") → 5
// ---------------------------------------------------------------------------

uint8_t IoTVertebrae::addr(const char* binStr) {
    uint8_t val = 0;
    for (uint8_t i = 0; i < 4 && binStr[i] != '\0'; i++) {
        val = (val << 1) | (binStr[i] == '1' ? 1 : 0);
    }
    return val;
}

// ---------------------------------------------------------------------------
// onDinChange()  —  registra callback per a canvis async digitals
// ---------------------------------------------------------------------------

void IoTVertebrae::onDinChange(void (*cb)(uint8_t addr, uint8_t valA, uint8_t valB)) {
    _asyncCallback = cb;
}

// ---------------------------------------------------------------------------
// _dispatcherTask()  —  task FreeRTOS intern
//
// Llegeix tots els missatges TWAI i els classifica:
//   rang 0x310–0x31F        → analògic async → desa a _aMem
//   rang 0x420–0x42F (addr) → digital espontani → _iMem + _asyncCallback
//                              format ID: 0x420 + addr (verificat amb sniffer:
//                              vèrtebra addr 2 envia ID 0x422)
//   resta                    → cua síncrona (_qSync) per a respostes bloquejants
//
// Les entrades digitals arriben actiu baix; es nega per retornar actiu alt.
// ---------------------------------------------------------------------------

void IoTVertebrae::_dispatcherTask(void* pv) {
    IoTVertebrae* self = static_cast<IoTVertebrae*>(pv);

    for (;;) {
        twai_message_t msg;
        esp_err_t ret = twai_receive(&msg, pdMS_TO_TICKS(100));
        if (ret != ESP_OK) continue;

        uint32_t id = msg.identifier;

        // --- Missatges analògics asíncrons: rang 0x310-0x31F ---
        // Format ID (verificat amb sniffer CAN i codi Node-RED ain-async.js):
        //   ID = 0x310 + addr*2 + side  (bit0=0 -> SIDE_A, bit0=1 -> SIDE_B)
        //   ex: addr=0 A->0x310, addr=0 B->0x311, addr=1 A->0x312, addr=1 B->0x313
        // Format dades: little-endian (LSB primer, MSB segon) - diferent del sincron
        if (id >= 0x310 && id <= 0x31F) {
            uint8_t sideIdx = (uint8_t)(id & 0x01);          // 0=SIDE_A, 1=SIDE_B
            uint8_t a       = (uint8_t)((id - 0x310) >> 1);  // adreca vertebra
            if (a < 16 && msg.data_length_code >= 8) {
                for (uint8_t ch = 0; ch < 4; ch++) {
                    // Little-endian: LSB al byte parell, MSB al byte senar
                    uint16_t raw = (uint16_t)msg.data[ch * 2]
                                 | ((uint16_t)msg.data[ch * 2 + 1] << 8);
                    self->_aMem[a][sideIdx][ch] = IoTVertebrae::ain2v(raw);
                }
                self->_aMemValid[a][sideIdx] = true;
            }
            continue;
        }

        // --- Notificacions digitals espontànies: ID = 0x420 + addr ---
        // Format verificat: vèrtebra a addr=2 envia ID=0x422 (no 0x402).
        // L'offset 0x20 dins els 10 bits baixos distingeix l'async del sync (BASE_DIG=0x320).
        if ((id & 0x7E0) == 0x420) {
            uint8_t a = (uint8_t)(id - 0x420);
            if (a < 16 && msg.data_length_code >= 5) {
                uint8_t valA = ~msg.data[3];
                uint8_t valB = ~msg.data[4];
                self->_iMem[a][SIDE_A] = valA;
                self->_iMem[a][SIDE_B] = valB;
                self->_iMemValid[a]    = true;

                if (self->_qAsync) xQueueSendToBack(self->_qAsync, &msg, 0);
                if (self->_asyncCallback) self->_asyncCallback(a, valA, valB);
            }
            continue;
        }

        // --- Resposta síncrona → _qSync ---
        // Si és resposta din/dversion (DLC=5), actualitzar també la memòria
        if (msg.data_length_code >= 5) {
            uint8_t a = (uint8_t)(id - 800);
            if (a < 16) {
                self->_iMem[a][SIDE_A] = ~msg.data[3];
                self->_iMem[a][SIDE_B] = ~msg.data[4];
                self->_iMemValid[a]    = true;
            }
        }
        if (self->_qSync) xQueueSendToBack(self->_qSync, &msg, 0);
    }
}

// ---------------------------------------------------------------------------
// Lectura de memòria interna — idin(), idinbit(), iainv()
// ---------------------------------------------------------------------------

// idin()  —  retorna l'últim valor digital llegit (no bloquejant)
// Retorna 0 si encara no hi ha dades vàlides per a aquesta adreça.
uint8_t IoTVertebrae::idin(uint8_t addr, IotvSide side) {
    if (addr >= 16 || !_iMemValid[addr]) return 0;
    return _iMem[addr][side];
}

// idinbit()  —  retorna un bit individual de la memòria digital (no bloquejant)
uint8_t IoTVertebrae::idinbit(uint8_t addr, IotvSide side, uint8_t bit) {
    return (idin(addr, side) >> bit) & 0x01;
}

// iainv()  —  retorna l'últim valor analogic en volts (no bloquejant)
// Retorna 0.0 si encara no hi ha dades valides.
float IoTVertebrae::iainv(uint8_t addr, IotvSide side, uint8_t channel) {
    if (addr >= 16 || channel < 1 || channel > 4) return 0.0f;
    if (!_aMemValid[addr][(uint8_t)side]) return 0.0f;
    return _aMem[addr][side][channel - 1];
}

// aMemValid()  —  retorna true si l'adreca analogica ha rebut almenys una dada
// (via ain/req sincron o tramesa periodica async). Permet al codi exterior
// distingir "mai rebut cap dada" de "valor real 0.0V" i evitar publicacions
// espuries a ain/change a l'arrencada.
bool IoTVertebrae::aMemValid(uint8_t addr, IotvSide side) {
    if (addr >= 16) return false;
    return _aMemValid[addr][(uint8_t)side];
}

// ---------------------------------------------------------------------------
// setAinFreq()  —  configura la tramesa periòdica analògica
//
// Missatge CAN:
//   ID:      0x200 + (0x10 + addr)
//   Data[0]: 0x08  (ASYNC_CFG register)
//   Data[1]: 0x03  (ambdós costats A i B)
//   Data[2]: 1 si periodMs > 0 (enable), 0 per desactivar
//   Data[3]: periodMs & 0xFF  (LSB)
//   Data[4]: (periodMs >> 8) & 0xFF  (MSB)
//   Data[5..7]: 0
// ---------------------------------------------------------------------------

void IoTVertebrae::setAinFreq(uint8_t addr, uint32_t periodMs) {
    twai_message_t m;
    memset(&m, 0, sizeof(m));
    m.identifier       = 0x200 + 0x10 + addr;
    m.extd             = 0;
    m.rtr              = 0;
    m.data_length_code = 8;
    m.data[0] = 0x08;
    m.data[1] = 0x03;
    m.data[2] = (periodMs > 0) ? 1 : 0;
    m.data[3] = periodMs & 0xFF;
    m.data[4] = (periodMs >> 8) & 0xFF;
    m.data[5] = 0;
    m.data[6] = 0;
    m.data[7] = 0;
    _sendMsg(m);
}
