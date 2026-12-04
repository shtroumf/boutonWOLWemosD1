/*
 * boutonWOLWemosD1.ino
 * ---------------------------------------------------------------------------
 * Bouton "Wake on LAN" sur Wemos D1 mini (ESP8266).
 *
 * A chaque boot (mise sous tension ou appui sur le bouton RST) :
 *   1. connexion au WiFi "yourwifi" (WPA2, 2.4 GHz)
 *   2. envoi de plusieurs magic packets WOL vers TARGET_MAC
 *   3. coupure du WiFi puis sommeil profond INFINI (ESP.deepSleep(0))
 *
 * Le reveil se fait uniquement en appuyant sur RST (front bas sur la broche
 * RST). Aucun cavalier D0 -> RST n'est necessaire.
 *
 * Board Arduino IDE : "LOLIN(WEMOS) D1 R2 & mini"
 * ---------------------------------------------------------------------------
 */

#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

/* ===================== Réglages ===================== */

// Réseau WiFi (l'ESP8266 ne gère que le 2,4 GHz)
static const char* WIFI_SSID = "yourwifi";
static const char* WIFI_PASS = "yourpassword";

// Adresse MAC de la carte réseau du PC à réveiller
static const uint8_t TARGET_MAC[6] = { 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF };

static const uint16_t WOL_PORTS[]     = { 9, 7 };   // 9 = standard, 7 = secours
static const uint8_t  REPEAT          = 3;          // nombre de salves
static const uint32_t WIFI_TIMEOUT_MS = 20000;      // attente max de connexion

// LED interne du D1 mini : GPIO2 / D4, active à l'état BAS
static const uint8_t LED_PIN = LED_BUILTIN;

/* ===================== Outils ===================== */

WiFiUDP udp;

static inline void led(bool on) {
  digitalWrite(LED_PIN, on ? LOW : HIGH);
}

// Broadcast du sous-réseau (ex. 192.168.1.255) : plus fiable que 255.255.255.255
static IPAddress subnetBroadcast() {
  IPAddress ip   = WiFi.localIP();
  IPAddress mask = WiFi.subnetMask();
  IPAddress bc;
  for (uint8_t i = 0; i < 4; i++) {
    bc[i] = ip[i] | (uint8_t)~mask[i];
  }
  return bc;
}

// Magic packet : 6 x 0xFF suivis de 16 répétitions de la MAC (102 octets)
static void sendMagicPacket(const IPAddress& dst, uint16_t port) {
  uint8_t pkt[102];
  memset(pkt, 0xFF, 6);
  for (uint8_t i = 0; i < 16; i++) {
    memcpy(pkt + 6 + i * 6, TARGET_MAC, 6);
  }

  udp.beginPacket(dst, port);
  udp.write(pkt, sizeof(pkt));
  udp.endPacket();
}

static void blink(uint8_t times, uint16_t onMs, uint16_t offMs) {
  for (uint8_t i = 0; i < times; i++) {
    led(true);
    delay(onMs);
    led(false);
    delay(offMs);
  }
}

/* ===================== Programme ===================== */

void setup() {
  pinMode(LED_PIN, OUTPUT);
  led(false);

  Serial.begin(115200);
  delay(50);
  Serial.println(F("\n[WOL] boot"));

  WiFi.persistent(false);          // ne pas réécrire la config en flash
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.hostname("wol-button");
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_TIMEOUT_MS) {
    delay(50);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("[WOL] connecte, IP = "));
    Serial.println(WiFi.localIP());

    udp.begin(0);
    IPAddress bc = subnetBroadcast();
    Serial.print(F("[WOL] broadcast = "));
    Serial.println(bc);

    for (uint8_t r = 0; r < REPEAT; r++) {
      for (uint8_t k = 0; k < sizeof(WOL_PORTS) / sizeof(WOL_PORTS[0]); k++) {
        sendMagicPacket(bc, WOL_PORTS[k]);
        sendMagicPacket(IPAddress(255, 255, 255, 255), WOL_PORTS[k]);
      }
      delay(150);
    }
    udp.stop();

    Serial.println(F("[WOL] magic packet envoye"));
    blink(3, 80, 80);              // OK : 3 clignotements rapides
  } else {
    Serial.println(F("[WOL] echec WiFi, aucun paquet envoye"));
    blink(5, 300, 300);            // KO : 5 clignotements lents
  }

  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  Serial.flush();
  delay(100);

  // Sommeil infini : la carte ne se réveille qu'avec le bouton RST
  ESP.deepSleep(0);
}

void loop() {
  // Jamais atteint : setup() termine par ESP.deepSleep(0)
}
