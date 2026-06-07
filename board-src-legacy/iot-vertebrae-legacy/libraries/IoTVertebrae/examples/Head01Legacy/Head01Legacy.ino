/*
 * head01_legacy_00.ino
 * --------------------------------------------------------------------------
 * Pont MQTT <-> IoT-Vertebrae per a ESP32-WROOM-32D (head01).
 * Board package: iot-vertebrae-legacy
 *
 * Substitueix l'accés directe al driver TWAI del sketch original
 * (head01_20240722_00.ino) per la biblioteca IoTVertebrae del board package.
 *
 * Els pins CAN (TX=27, RX=26) i el control d'alimentacio (CTRL_24V=2) ja venen
 * definits a pins_arduino.h de la variant 'iot_vertebrae_legacy'. La crida
 * iotv.begin() sense arguments els usa i fa la seqüencia de power-on
 * automaticament. NO es gestiona CTRL_ESP manualment.
 *
 * Jordi Binefa - Formacio Professional
 */

// ===[ 1. CONFIGURACIO WIFI ]===
// Sistema multi-xarxa: l'ESP escaneja les xarxes disponibles i es connecta
// a la primera de la llista que estigui a l'abast.

#define N_WIFIS 9

struct stWifiList {
  const char* szSSID;
  const char* szPWD;
};

stWifiList stWiFi[N_WIFIS] = {
  {"MiFibra-213B" , "JdkZYbkx"},
  {"IoT-eCat_RPi" , "clotClot"},
  {"WIFI_SIARQ",    "GuestsWLAN@Siarq"},
  {"VodafoneMobileWiFi-6D9883", "7770797201"},
  {"IoT-eCat" ,     "clotClot"},
  {"biblioteca",    "biblioteca"},
  {"CASTELLA40_2G",    "1A2B3C4D5E"},
  {"JE_DAW_DAM_2" , "clotClot"},
  {"iotcat" ,       "1234567890a"}
};

#define N_TRIES_2_RST  24    // ~12 s a 500 ms per intent abans de reiniciar

// ===[ 2. CONFIGURACIO MQTT ]===

const char* mqtt_server   = "broker.emqx.io";   // broker MQTT
const int   mqtt_port     = 1883;
const char* mqtt_user     = "";
const char* mqtt_password = "";

// ===[ 3. TOPICS MQTT ]===
// Topics fixos (compatibilitat amb la infraestructura existent)
#define TOPIC_MAC_REQ     "/macReq"
#define TOPIC_MAC         "/mac"

// Topics relatius (es prefixen amb "/{mac}" en temps d'execucio)
#define TOPIC_DSETUP      "/iotv/dsetup"
#define TOPIC_DOUT        "/iotv/dout"
#define TOPIC_DOUTBIT     "/iotv/doutbit"
#define TOPIC_DIN_REQ     "/iotv/din/req"
#define TOPIC_DIN         "/iotv/din"
#define TOPIC_DIN_CHANGE  "/iotv/din/change"
#define TOPIC_AIN_REQ     "/iotv/ain/req"
#define TOPIC_AIN         "/iotv/ain"
#define TOPIC_AIN_FREQ    "/iotv/ain/freq"
#define TOPIC_AIN_CHANGE  "/iotv/ain/change"
#define TOPIC_AOUTV       "/iotv/aoutv"
#define TOPIC_SCAN_REQ    "/iotv/scan/req"
#define TOPIC_SCAN        "/iotv/scan"

#define NO_SCAN /* Treu el comentari per estalviar fins a 32 segons al no fer l'escaneig inicial de les vertebres connectades */
#define AIN_CHANGE_THRESHOLD 0.2f  // Publica ain/change si algun canal varia mes de 0.2V

// ===[ 4. INCLUDES I GLOBALS ]===

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "IoTVertebrae.h"   // biblioteca del board package (instancia global 'iotv')

#define MINIMUM_DELAY_ALLOWING_MULTITASKING 50
#define BT_IO0 0            // boto BOOT (actiu baix)

#define MAC_SIZE 15
char sMac[MAC_SIZE] = "";   // MAC en majuscules sense separadors

WiFiClient   espClient;
PubSubClient client(espClient);

TaskHandle_t TaskMqtt;

// Documents JSON: un per a entrades (deserialitzacio) i un per a sortides.
StaticJsonDocument<512>  docIn;
StaticJsonDocument<1024> docOut;

// --- Thread-safety dispatcher -> task MQTT (din/change async) ---
// El callback onDinChange s'executa al task intern del dispatcher (core 0).
// PubSubClient no es thread-safe: no es pot cridar client.publish() des d'alli.
// Solucio: buffer compartit protegit per mutex + flag.
static SemaphoreHandle_t xDinMutex = NULL;
static volatile bool     bDinReady = false;
static char              szDinPayload[200];
static char              szDinTopic[80];

// --- Memoria darrer valor analogic publicat (ain/change) ---
// NAN indica "mai publicat": garanteix publicacio en el primer cicle async.
// 16 adreces x 2 costats x 4 canals = 128 floats (512 bytes).
// Escrit i llegit des de vTaskMqtt (core 0); iainv() tambe corre al core 0
// via el dispatcher -> no cal mutex (acces des d'un sol core).
static float fAinLast[16][2][4];

// --- Helpers de conversio string -> enums de la biblioteca ---

IotvSide strToSide(const char* s) {
  return (s[0] == 'B' || s[0] == 'b') ? SIDE_B : SIDE_A;
}

IotvDigMode strToMode(const char* s) {
  if (strcmp(s, "din")   == 0) return DIN;
  if (strcmp(s, "pwm")   == 0) return PWM;
  if (strcmp(s, "touch") == 0) return TOUCH;
  if (strcmp(s, "none")  == 0) return NONE;
  return DOUT;  // per defecte
}

// ===[ 5. WIFI MANAGEMENT ]===

void vDelayESP(unsigned long ulMilliseconds) {
  unsigned long ulPreviousMillis = millis();
  do {
    yield();
  } while (millis() - ulPreviousMillis <= ulMilliseconds);
}

// Retorna la MAC en majuscules sense separadors (ex: "A4CF1234ABCD")
String szGetMac() {
  byte mac[6];
  String szMAC = "";
  char szByte[3];

  WiFi.macAddress(mac);
  for (int i = 0; i < 6; i++) {
    if (mac[i] > 0x0F) sprintf(szByte, "%2X", mac[i]);
    else               sprintf(szByte, "0%X", mac[i]);
    szMAC += szByte;
  }
  return szMAC;
}

void vConnectToWiFi(const char* szSsid, const char* szPwd) {
  int nCmpt = 0;

  Serial.println("Connectant a la xarxa WiFi: " + String(szSsid));
  WiFi.begin(szSsid, szPwd);

  Serial.println("Esperant connexio WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    if (nCmpt > N_TRIES_2_RST) {
      Serial.print("*");
      ESP.restart();
      nCmpt = 0;
    } else {
      Serial.print(".");
    }
    nCmpt++;
    vDelayESP(500);
  }
  Serial.println();
}

// Comprova si l'SSID escanejat esta a la llista; retorna l'index a *pNwO
boolean bIsListed(String szSSID, int* pNwO) {
  for (int i = 0; i < N_WIFIS; i++) {
    if (String(stWiFi[i].szSSID) == szSSID) {
      *pNwO = i;
      return true;
    }
  }
  return false;
}

boolean bTryWifiConnection() {
  int n = WiFi.scanNetworks(), nWhichOne;

  if (n == 0) {
    Serial.println("\nCap xarxa trobada");
    vDelayESP(1000);
  } else {
    for (int i = 0; i < n; ++i) {
      if (bIsListed(WiFi.SSID(i), &nWhichOne)) {
        vConnectToWiFi(stWiFi[nWhichOne].szSSID, stWiFi[nWhichOne].szPWD);
        return true;
      }
    }
  }
  return false;
}

void WiFiReset() {
  WiFi.persistent(false);
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
  WiFi.mode(WIFI_STA);
}

// Inicia la connexió WiFi sense bloquejar: escaneja xarxes i crida WiFi.begin()
// amb la primera disponible de la llista. Retorna true si ha trobat una xarxa
// coneguda i ha engegat la connexió; false si no n'ha trobat cap.
// La connexió es completa en segon pla; cal cridar vWaitWifi() posteriorment.
boolean bStartWifi() {
  WiFiReset();
  vDelayESP(100);

  int n = WiFi.scanNetworks(), nWhichOne;
  if (n == 0) {
    Serial.println("Cap xarxa trobada");
    return false;
  }
  for (int i = 0; i < n; ++i) {
    if (bIsListed(WiFi.SSID(i), &nWhichOne)) {
      Serial.println("Connectant a la xarxa WiFi: " + String(stWiFi[nWhichOne].szSSID));
      WiFi.begin(stWiFi[nWhichOne].szSSID, stWiFi[nWhichOne].szPWD);
      return true;
    }
  }
  Serial.println("Cap xarxa de la llista disponible");
  return false;
}

// Espera que la connexió WiFi iniciada per bStartWifi() es completi.
// Si triga massa (N_TRIES_2_RST intents) reinicia l'ESP.
void vWaitWifi() {
  int nCmpt = 0;
  Serial.println("Esperant connexio WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    if (nCmpt > N_TRIES_2_RST) {
      Serial.println("*");
      ESP.restart();
    }
    Serial.print(".");
    nCmpt++;
    vDelayESP(500);
  }
  Serial.println();
}

void vSetupWifi() {
  do {
    while (!bStartWifi()) vDelayESP(1000);
    vWaitWifi();
  } while (WiFi.status() != WL_CONNECTED);
}

// ===[ 6. MQTT ]===

// Construeix l'escaneig de vertebres (addr 0-15) i el retorna com a JSON array.
// Reutilitzat al setup() (log Serial) i a la publicacio MQTT.
// Atencio: bloquejant (dversion/aversion fan _recvMsg amb timeout).
void vScanVertebres(char* szBuffer, size_t bufSize) {
  docOut.clear();
  JsonArray arr = docOut.to<JsonArray>();

  for (uint8_t a = 0; a < 16; a++) {
    // Digital i analogica poden compartir adreca (bases I2C diferents: 0x20 vs 0x10).
    // S'escanegen sempre les dues independentment.
    String dv = iotv.dversion(a);
    if (dv != "") {
      JsonObject o = arr.createNestedObject();
      o["addr"]  = a;
      o["type"]  = "dig";
      o["ver"]   = dv;
      o["setup"] = iotv.getdsetup(a);
    }
    String av = iotv.aversion(a);
    if (av != "") {
      JsonObject o = arr.createNestedObject();
      o["addr"]  = a;
      o["type"]  = "ana";
      o["ver"]   = av;
      o["setup"] = iotv.getasetup(a);
    }
  }
  serializeJson(docOut, szBuffer, bufSize);
}

// Helper: publica MQTT i imprimeix per Serial (Topic Sent / Payload Sent).
void mqttPublish(const char* topic, const char* payload) {
  client.publish(topic, payload);
  Serial.print("Topic Sent: ");   Serial.println(topic);
  Serial.print("Payload Sent: "); Serial.println(payload);
}

void vPublicaScan() {
  char szScan[1024];
  vScanVertebres(szScan, sizeof(szScan));
  String topic = String("/") + sMac + TOPIC_SCAN;
  mqttPublish(topic.c_str(), szScan);
}

void mqttconnect() {
  const TickType_t xDelay = 5000 / portTICK_PERIOD_MS;  // 5 s

  while (!client.connected()) {
    Serial.print("Head MAC: ");      Serial.println(sMac);
    Serial.print("MQTT connectant...");
    String clientId = "IoT-Vertebrae_" + String(sMac);  // nom unic per dispositiu

    if (client.connect(clientId.c_str(), mqtt_user, mqtt_password)) {
      Serial.println(" connectat");

      // --- Subscripcions ---
      client.subscribe(TOPIC_MAC_REQ);
      client.subscribe((String("/") + sMac + TOPIC_DSETUP).c_str());
      client.subscribe((String("/") + sMac + TOPIC_DOUT).c_str());
      client.subscribe((String("/") + sMac + TOPIC_DOUTBIT).c_str());
      client.subscribe((String("/") + sMac + TOPIC_DIN_REQ).c_str());
      client.subscribe((String("/") + sMac + TOPIC_AIN_REQ).c_str());
      client.subscribe((String("/") + sMac + TOPIC_AIN_FREQ).c_str());
      client.subscribe((String("/") + sMac + TOPIC_AOUTV).c_str());
      client.subscribe((String("/") + sMac + TOPIC_SCAN_REQ).c_str());
#ifndef NO_SCAN
      // Publicar el scan inicial (ja tenim sMac valid)
      vPublicaScan();
#else
      Serial.println("Ready!");
#endif
      // Dos parpelleigs rapids al LED GPIO32: sistema preparat
      for (uint8_t i = 0; i < 2; i++) {
        digitalWrite(32, HIGH); vTaskDelay(pdMS_TO_TICKS(80));
        digitalWrite(32, LOW);  vTaskDelay(pdMS_TO_TICKS(80));
      }
    } else {
      Serial.print(" fallat, codi="); Serial.print(client.state());
      Serial.println(", reintent en 5 s");
      vTaskDelay(xDelay);
    }
  }
}

void receivedCallback(char* topic, byte* payload, unsigned int length) {
  String szTopic = String(topic);

  Serial.print("Topic Received: "); Serial.println(szTopic);
  Serial.print("Payload Received: ");
  for (unsigned int i = 0; i < length; i++) Serial.print((char)payload[i]);
  Serial.println();

  // --- /macReq (compatibilitat) ---
  if (szTopic == TOPIC_MAC_REQ) {
    mqttPublish(TOPIC_MAC, sMac);
    return;
  }

  // Topics prefixats amb la MAC
  String pre = String("/") + sMac;

  // --- dsetup ---
  if (szTopic == pre + TOPIC_DSETUP) {
    if (deserializeJson(docIn, payload, length)) return;
    uint8_t addr     = docIn["addr"] | 0;
    IotvDigMode mA   = strToMode(docIn["modeA"] | "dout");
    IotvDigMode mB   = strToMode(docIn["modeB"] | "dout");
    iotv.dsetup(addr, mA, mB);
    return;
  }

  // --- dout ---
  if (szTopic == pre + TOPIC_DOUT) {
    if (deserializeJson(docIn, payload, length)) return;
    uint8_t addr  = docIn["addr"]  | 0;
    IotvSide side = strToSide(docIn["side"] | "A");
    uint8_t value = docIn["value"] | 0;
    iotv.dout(addr, side, value);
    return;
  }

  // --- doutbit ---
  if (szTopic == pre + TOPIC_DOUTBIT) {
    if (deserializeJson(docIn, payload, length)) return;
    uint8_t addr  = docIn["addr"] | 0;
    IotvSide side = strToSide(docIn["side"] | "A");
    uint8_t bit   = docIn["bit"]  | 0;
    uint8_t val   = docIn["val"]  | 0;
    iotv.doutbit(addr, side, bit, val);
    return;
  }

  // --- din/req -> din ---
  if (szTopic == pre + TOPIC_DIN_REQ) {
    if (deserializeJson(docIn, payload, length)) return;
    uint8_t addr  = docIn["addr"] | 0;
    const char* sideStr = docIn["side"] | "A";
    IotvSide side = strToSide(sideStr);
    bool ok = false;
    uint8_t value = iotv.din(addr, side, &ok);  // ok=false en timeout

    docOut.clear();
    docOut["addr"]  = addr;
    docOut["side"]  = (side == SIDE_B) ? "B" : "A";
    docOut["value"] = value;
    docOut["ok"]    = ok;   // distingeix lectura valida de timeout
    char buf[128];
    serializeJson(docOut, buf, sizeof(buf));
    mqttPublish((pre + TOPIC_DIN).c_str(), buf);
    return;
  }

  // --- ain/req -> ain (4 canals, lectura conjunta) ---
  if (szTopic == pre + TOPIC_AIN_REQ) {
    if (deserializeJson(docIn, payload, length)) return;
    uint8_t addr  = docIn["addr"] | 0;
    const char* sideStr = docIn["side"] | "A";
    IotvSide side = strToSide(sideStr);

    // Lectura dels 4 canals amb una sola peticio CAN (mes rapid que 4x ainv).
    // ok global: false si la vertebra no respon (timeout).
    float v[4];
    bool ok = iotv.ainv4(addr, side, v);

    // Actualitzar fAinLast: la lectura sincrona refresca la memoria publicada.
    if (ok) {
      uint8_t sIdx = (side == SIDE_B) ? 1 : 0;
      for (uint8_t ch = 0; ch < 4; ch++) fAinLast[addr][sIdx][ch] = v[ch];
    }

    docOut.clear();
    docOut["addr"] = addr;
    docOut["side"] = (side == SIDE_B) ? "B" : "A";
    { char s[10];
      snprintf(s,sizeof(s),"%.3f", ok ? v[0] : 0.0f); docOut["ch1"] = serialized(s);
      snprintf(s,sizeof(s),"%.3f", ok ? v[1] : 0.0f); docOut["ch2"] = serialized(s);
      snprintf(s,sizeof(s),"%.3f", ok ? v[2] : 0.0f); docOut["ch3"] = serialized(s);
      snprintf(s,sizeof(s),"%.3f", ok ? v[3] : 0.0f); docOut["ch4"] = serialized(s);
    }
    docOut["ok"]   = ok;   // ok global dels 4 canals
    char buf[200];
    serializeJson(docOut, buf, sizeof(buf));
    mqttPublish((pre + TOPIC_AIN).c_str(), buf);
    return;
  }

  // --- ain/freq: configura tramesa periodica autonoma de la vertebra ---
  // ms=0 atura la tramesa. La vertebra envia els costats amb entrades ain
  // de forma autonoma; el dispatcher els desa a _aMem i vTaskMqtt els
  // publica a ain/change si el canvi supera AIN_CHANGE_THRESHOLD.
  if (szTopic == pre + TOPIC_AIN_FREQ) {
    if (deserializeJson(docIn, payload, length)) return;
    uint8_t  addr = docIn["addr"] | 0;
    uint32_t ms   = docIn["ms"]   | 0;
    iotv.setAinFreq(addr, ms);
    return;
  }

  // --- aoutv ---
  if (szTopic == pre + TOPIC_AOUTV) {
    if (deserializeJson(docIn, payload, length)) return;
    uint8_t addr  = docIn["addr"]  | 0;
    IotvSide side = strToSide(docIn["side"] | "A");
    uint8_t ch    = docIn["ch"]    | 1;
    float volts   = docIn["volts"] | 0.0f;
    iotv.aoutv(addr, side, ch, volts);
    return;
  }

  // --- scan/req -> scan ---
  if (szTopic == pre + TOPIC_SCAN_REQ) {
    vPublicaScan();
    return;
  }
}

void vSetupMqtt() {
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(receivedCallback);
}

void vReconnectWifiMqtt() {
  vSetupWifi();
  szGetMac().toCharArray(sMac, MAC_SIZE);
  Serial.println("\nWiFi connectat");
  Serial.print("IP: "); Serial.println(WiFi.localIP());
  vSetupMqtt();
  mqttconnect();
}

void vTaskMqtt(void* pvParameters) {
  Serial.print("vTaskMqtt al core "); Serial.println(xPortGetCoreID());

  for (;;) {
    if (!client.connected()) {
      vReconnectWifiMqtt();
    }

    // Publicar canvi digital pendent (din/change) generat pel dispatcher.
    // Es comprova abans de client.loop() amb el mutex (sense bloqueig).
    if (xSemaphoreTake(xDinMutex, 0) == pdTRUE) {
      if (bDinReady) {
        mqttPublish(szDinTopic, szDinPayload);
        bDinReady = false;
      }
      xSemaphoreGive(xDinMutex);
    }

    // Publicar canvis analogics async (ain/change).
    // Nomes es comprova si _aMemValid es true per a l'adreca (iotv.aMemValid()),
    // evitant les 32 publicacions espuries a l'arrencada (adreces sense vertebra).
    // iainv() llegeix _aMem actualitzat pel dispatcher o per ainv4() sincron.
    // Es compara amb fAinLast: si algun canal varia mes de AIN_CHANGE_THRESHOLD
    // es publica el costat sencer i s'actualitza fAinLast.
    for (uint8_t a = 0; a < 16; a++) {
      for (uint8_t s = 0; s < 2; s++) {
        if (!iotv.aMemValid(a, (IotvSide)s)) continue;  // cap dada rebuda per aquest costat
        bool changed = false;
        float v[4];
        for (uint8_t ch = 0; ch < 4; ch++) {
          v[ch] = iotv.iainv(a, (IotvSide)s, ch + 1);
          if (isnan(fAinLast[a][s][ch]) ||
              fabsf(v[ch] - fAinLast[a][s][ch]) > AIN_CHANGE_THRESHOLD) {
            changed = true;
          }
        }
        if (changed) {
          for (uint8_t ch = 0; ch < 4; ch++) fAinLast[a][s][ch] = v[ch];
          docOut.clear();
          docOut["addr"] = a;
          docOut["side"] = (s == 1) ? "B" : "A";
          { char s[10];
            snprintf(s,sizeof(s),"%.3f",v[0]); docOut["ch1"] = serialized(s);
            snprintf(s,sizeof(s),"%.3f",v[1]); docOut["ch2"] = serialized(s);
            snprintf(s,sizeof(s),"%.3f",v[2]); docOut["ch3"] = serialized(s);
            snprintf(s,sizeof(s),"%.3f",v[3]); docOut["ch4"] = serialized(s);
          }
          char buf[200];
          serializeJson(docOut, buf, sizeof(buf));
          String topic = String("/") + sMac + TOPIC_AIN_CHANGE;
          mqttPublish(topic.c_str(), buf);
        }
      }
    }

    client.loop();
    vTaskDelay(MINIMUM_DELAY_ALLOWING_MULTITASKING);
  }
  vTaskDelete(NULL);  // mai s'arriba aqui
}

// ===[ 7. CALLBACK IOTV ASYNC ]===
// Invocat pel dispatcher intern de la biblioteca (task FreeRTOS, core 0)
// quan detecta un canvi d'entrada digital. NO pot cridar client.publish()
// directament: deixa el missatge al buffer compartit protegit per mutex.

void onDinChangeCallback(uint8_t addr, uint8_t valA, uint8_t valB) {
  if (xSemaphoreTake(xDinMutex, portMAX_DELAY) == pdTRUE) {
    snprintf(szDinTopic, sizeof(szDinTopic), "/%s%s", sMac, TOPIC_DIN_CHANGE);
    snprintf(szDinPayload, sizeof(szDinPayload),
             "{\"addr\":%u,\"valA\":%u,\"valB\":%u}", addr, valA, valB);
    bDinReady = true;
    xSemaphoreGive(xDinMutex);
  }
}

// ===[ 8. SETUP ]===

void setup() {
  Serial.begin(115200);
  Serial.println(__FILE__);
  pinMode(32, OUTPUT);  // LED indicador de sistema preparat

  // Mutex per a la comunicacio dispatcher -> task MQTT (abans de iotv.begin())
  xDinMutex = xSemaphoreCreateMutex();

  // Inicialitzar memoria ain/change a NAN (mai publicat)
  for (uint8_t a = 0; a < 16; a++)
    for (uint8_t s = 0; s < 2; s++)
      for (uint8_t ch = 0; ch < 4; ch++)
        fAinLast[a][s][ch] = NAN;

  pinMode(BT_IO0, INPUT);

  // Inicia CAN + power-on automatic (pins i CTRL del board package)
  if (!iotv.begin()) {
    Serial.println("ERROR: iotv.begin() ha fallat");
  }
  iotv.onDinChange(onDinChangeCallback);

  // Inicia la connexió WiFi en background (WiFi.begin no bloqueja).
  // L'escaneig de vèrtebres pot tardar fins a 16 x 2 x 500ms = 16s en el
  // pitjor cas; aprofitem aquest temps perquè el WiFi es connecti en paral·lel.
  while (!bStartWifi()) vDelayESP(1000);

  // Escaneig inicial per Serial (la MAC encara no es coneix: la publicacio
  // MQTT del scan es fa a mqttconnect()).
#ifndef NO_SCAN
  Serial.println("--- Escaneig inicial de vertebres ---");
  for (uint8_t a = 0; a < 16; a++) {
    // Digital i analogica poden compartir adreca: s'escanegen sempre les dues.
    String dv = iotv.dversion(a);
    if (dv != "") {
      Serial.printf("addr %u: DIG v%s [%s]\n",
                    a, dv.c_str(), iotv.getdsetup(a).c_str());
    }
    String av = iotv.aversion(a);
    if (av != "") {
      Serial.printf("addr %u: ANA v%s [%s]\n",
                    a, av.c_str(), iotv.getasetup(a).c_str());
    }
  }
  Serial.println("--- Fi escaneig ---");
#endif

  // Ara esperem que el WiFi acabi de connectar-se (probablement ja ha acabat)
  // i llavors arranquem el task MQTT que publicarà el scan.
  vWaitWifi();

  xTaskCreatePinnedToCore(
      vTaskMqtt,    // funcio del task
      "vTaskMqtt",  // nom
      15000,        // stack
      NULL,         // parametre
      1,            // prioritat
      &TaskMqtt,    // handle
      0);           // core 0
}

// ===[ 9. LOOP ]===
// El dispatcher intern de la biblioteca gestiona la lectura CAN: aqui nomes
// es comprova el boto IO0. No cal llegir CAN.

void loop() {
  static boolean bIO0wasPressed = false;
  static unsigned int n = 1;

  boolean bIO0now = (digitalRead(BT_IO0) == LOW);  // actiu baix

  if (bIO0wasPressed != bIO0now) {
    delay(2);  // antirebot
    if (bIO0now) {
      Serial.printf("%u) Boto IO0 (BOOT) premut\n", n++);
    }
    bIO0wasPressed = bIO0now;
  }

  vTaskDelay(MINIMUM_DELAY_ALLOWING_MULTITASKING);
}
