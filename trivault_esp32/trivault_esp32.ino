/*
 * ============================================================================
 * TUGAS AKHIR KOMPUTASI BERGERAK — JALUR A (IEEE IoT-J / ACM WiSec)
 * TriVault: Post-Compromise Contained Tri-Band Physical-Layer Zero-Trust Vault
 * ----------------------------------------------------------------------------
 * Kanal 1 : RFID 13.56 MHz (MIFARE Sektor 1: Block 4 Rolling Key,
 *           Blocks 5-6 ECIES Private Key sk_card, Block 7 Diversified Key A/B)
 * Kanal 2 : Wi-Fi 2.4 GHz SoftAP (RFC 7748 X25519 + 3-Move Commit-Before-Reveal
 *           + SHA-256-CTR Bound to K_x25519 || cardBind || R_C || R_S)
 * Kanal 3 : Li-Fi Cahaya Layar HP -> LDR (8-Bit Optical SAS, 170 ms Guard Band,
 *           Side-Channel Muted)
 * At-Rest : Per-Card ECIES Sealed Box (X25519(e_priv, PK_card) + K_nvs_pepper
 *           + HMAC-SHA256 Tag) -> Zero Plaintext & Zero Cross-Card Access!
 * ----------------------------------------------------------------------------
 * ESP32 DevKit V1 Pinout (matches wiring_schematic.svg):
 *   RFID RC522   : 3.3V->3V3 (JANGAN 5V!), GND->GND, SDA->5, SCK->18,
 *                  MOSI->23, MISO->19, RST->22
 *   LDR 3-Pin    : VCC->3V3, GND->GND, DO->32
 *   Active Buzzer: (+ / S)->25, (-)->GND
 *   LED Merah    : (+ via Resistor)->26, (-)->GND
 *   LED Kuning   : (+ via Resistor)->27, (-)->GND
 *   LED Hijau    : (+ via Resistor)->14, (-)->GND
 * ============================================================================
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <SPI.h>
#include <MFRC522.h>

#include "lifi_protocol.h"
#include "crypto_triband.h"
#include "web_ui.h"

// -------------------- PIN HARDWARE --------------------
constexpr uint8_t PIN_RFID_SS    = 5;
constexpr uint8_t PIN_RFID_RST   = 22;
constexpr uint8_t PIN_LDR_DO     = 32;
constexpr uint8_t PIN_BUZZER     = 25;
constexpr uint8_t PIN_LED_RED    = 26;
constexpr uint8_t PIN_LED_YEL    = 27;
constexpr uint8_t PIN_LED_GRN    = 14;

constexpr byte MIFARE_BLK_KEY    = 4; // Sector 1: Rolling Key 128-bit
constexpr byte MIFARE_BLK_SHARE0 = 5; // Sector 1: sk_card[0..15]
constexpr byte MIFARE_BLK_SHARE1 = 6; // Sector 1: sk_card[16..31]
constexpr byte MIFARE_BLK_TRAIL  = 7; // Sector 1: Diversified Key A/B Trailer

// -------------------- JARINGAN WI-FI SOFTAP --------------------
const char* AP_SSID = "TriVault-Node01";
const char* AP_PASS = "";
IPAddress apIP(192, 168, 4, 1);
IPAddress netMsk(255, 255, 255, 0);

DNSServer dnsServer;
WebServer server(80);
Preferences prefs;
MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);
MFRC522::MIFARE_Key factoryDefaultKey;
LiFiDecoder lifi;

// -------------------- STRUKTUR DATA KARTU, AUDIT & SNIFFER --------------------
constexpr int MAX_CARDS   = 10;
constexpr int MAX_AUDITS  = 12;
constexpr int MAX_PACKETS = 10;

struct CardRecord {
  bool             used = false;
  bool             hasPin = false;
  String           uid;
  String           label;
  String           docTitle;
  uint8_t          pinSalt[8];
  uint8_t          pinHash[32];
  DualSlotKeyState slot;
};

struct AuditEntry {
  String time;
  String type;
  String detail;
  bool   ok;
};

struct SniffPacket {
  String time;
  String dir;
  String label;
  String hex;
};

CardRecord  cards[MAX_CARDS];
AuditEntry  audits[MAX_AUDITS];
SniffPacket packets[MAX_PACKETS];
int auditCount  = 0;
int packetCount = 0;

// Konfigurasi & Pepper NVS
String  adminPin     = "1234";
bool    ldrActiveLow = true;
uint8_t buzzerMode   = 0; // 0 = Tone 2.4 kHz, 1 = DC Active-HIGH, 2 = DC Active-LOW
uint8_t masterSalt[16];
uint8_t legacySalt[16];
bool    hasLegacySalt = false;
uint8_t nvsPepper[32];

// Challenge-Response Admin Auth
String   adminChallengeHex;
String   activeAdminToken;
uint32_t adminTokenUntilMs = 0;

// -------------------- STATE OPERASIONAL TRI-BAND --------------------
enum NodeMode : uint8_t {
  MODE_IDLE = 0,
  MODE_PROVISION,
  MODE_WAIT_COMMIT,
  MODE_WAIT_REVEAL,
  MODE_WAIT_LIFI,
  MODE_UNLOCKED,
  MODE_SUCCESS_HOLD,
  MODE_ALARM_HOLD
};

NodeMode nodeMode = MODE_IDLE;
uint32_t modeUntilMs = 0;
String   provLabel;
String   provPin;
String   provTitle;
String   provBody;

// Pesan galat & sukses terisolasi per halaman dengan masa berlaku otomatis (TTL) & nomor urut (seq)
String   userAlertMsg;
uint32_t userAlertUntilMs = 0;
uint32_t userAlertSeq = 0;

String   adminAlertMsg;
uint32_t adminAlertUntilMs = 0;
uint32_t adminAlertSeq = 0;

String   adminOkMsg;
uint32_t adminOkUntilMs = 0;
uint32_t adminOkSeq = 0;

String   trackerAlertMsg;
uint32_t trackerAlertUntilMs = 0;
uint32_t trackerAlertSeq = 0;

// State sesi aktif (RAM sementara, di-zeroize setelah selesai/gagal)
int     activeCardIdx = -1;
uint8_t tapPinAttempts = 0;
uint8_t sessionTapNonce[16];
uint8_t sessionCardKey[16];
uint8_t sessionCardBind[32];
uint8_t sessionPkClient[32];
uint8_t sessionPkServer[32];
uint8_t sessionCommit[32];
uint8_t sessionRs[16];
uint8_t sessionRc[16];
uint8_t sessionKx25519[32];
String  sessionPlainDocVolatile;
String  encNonceHex;
String  encCipherHex;
String  revealedCardBindHex;
String  encTagHex;

// -------------------- BUZZER NON-BLOCKING UNIVERSAL --------------------
struct BeepStep { uint16_t onMs; uint16_t offMs; };
BeepStep beepQueue[8];
uint8_t  beepHead = 0, beepTail = 0;
bool     beepPhaseOn = false;
bool     buzzerPinOn = false;
uint32_t beepPhaseEndMs = 0;

void setBuzzerState(bool on) {
  buzzerPinOn = on;
  if (buzzerMode == 0) {
    if (on) tone(PIN_BUZZER, 2400);
    else noTone(PIN_BUZZER);
  } else if (buzzerMode == 1) {
    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
  } else {
    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, on ? LOW : HIGH);
  }
}

void clearBeeps() { beepHead = beepTail = 0; beepPhaseOn = false; setBuzzerState(false); }
void enqueueBeep(uint16_t onMs, uint16_t offMs = 40) {
  uint8_t next = (beepTail + 1) % 8;
  if (next == beepHead) return;
  beepQueue[beepTail] = { onMs, offMs };
  beepTail = next;
}
void playTick() { enqueueBeep(26, 20); }
void playTapOk() { clearBeeps(); enqueueBeep(65, 45); enqueueBeep(65, 30); }
void playSuccessMelody() { clearBeeps(); enqueueBeep(70, 50); enqueueBeep(70, 50); enqueueBeep(220, 40); }
void playAlarmBuzzer() { clearBeeps(); for (int i = 0; i < 4; i++) enqueueBeep(155, 95); }

void updateBuzzer(uint32_t nowMs) {
  if (!beepPhaseOn && beepHead == beepTail) return;
  if (!beepPhaseOn) {
    setBuzzerState(true);
    beepPhaseOn = true;
    beepPhaseEndMs = nowMs + beepQueue[beepHead].onMs;
  } else if (nowMs >= beepPhaseEndMs) {
    if (buzzerPinOn) {
      setBuzzerState(false);
      beepPhaseEndMs = nowMs + beepQueue[beepHead].offMs;
    } else {
      beepHead = (beepHead + 1) % 8;
      beepPhaseOn = false;
    }
  }
}

// -------------------- UTILITAS --------------------
String formatClock() {
  uint32_t s = millis() / 1000;
  char buf[16];
  snprintf(buf, sizeof(buf), "+%02lu:%02lu:%02lu", (unsigned long)((s/3600)%24), (unsigned long)((s/60)%60), (unsigned long)(s%60));
  return String(buf);
}

bool readLdrBright() {
  int raw = digitalRead(PIN_LDR_DO);
  return ldrActiveLow ? (raw == LOW) : (raw == HIGH);
}

String jsonEsc(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"') out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') continue;
    else out += c;
  }
  return out;
}

void wipeSessionSecrets() {
  activeCardIdx = -1;
  tapPinAttempts = 0;
  sessionPlainDocVolatile = "";
  secureZero(sessionTapNonce, sizeof(sessionTapNonce));
  secureZero(sessionCardKey, sizeof(sessionCardKey));
  secureZero(sessionCardBind, sizeof(sessionCardBind));
  secureZero(sessionPkClient, sizeof(sessionPkClient));
  secureZero(sessionPkServer, sizeof(sessionPkServer));
  secureZero(sessionCommit, sizeof(sessionCommit));
  secureZero(sessionRs, sizeof(sessionRs));
  secureZero(sessionRc, sizeof(sessionRc));
  secureZero(sessionKx25519, sizeof(sessionKx25519));
}

void addAudit(const String& type, const String& detail, bool ok) {
  int lim = (auditCount < MAX_AUDITS) ? auditCount : (MAX_AUDITS - 1);
  for (int i = lim; i > 0; i--) audits[i] = audits[i - 1];
  audits[0] = { formatClock(), type, detail, ok };
  if (auditCount < MAX_AUDITS) auditCount++;
  Serial.printf("[AUDIT] %s: %s\n", type.c_str(), detail.c_str());
}

void addSniffPacket(const String& dir, const String& label, const String& hexData) {
  int lim = (packetCount < MAX_PACKETS) ? packetCount : (MAX_PACKETS - 1);
  for (int i = lim; i > 0; i--) packets[i] = packets[i - 1];
  packets[0] = { formatClock(), dir, label, hexData };
  if (packetCount < MAX_PACKETS) packetCount++;
}

enum AlertScope : uint8_t {
  SCOPE_USER = 0,
  SCOPE_ADMIN = 1
};

void setUserAlert(const String& msg, uint32_t ttlMs = 10000) {
  userAlertMsg = msg;
  userAlertUntilMs = msg.length() ? (millis() + ttlMs) : 0;
  if (msg.length()) userAlertSeq++;
}

void setAdminAlert(const String& msg, uint32_t ttlMs = 12000) {
  adminAlertMsg = msg;
  adminAlertUntilMs = msg.length() ? (millis() + ttlMs) : 0;
  if (msg.length()) {
    adminAlertSeq++;
    adminOkMsg = "";
    adminOkUntilMs = 0;
  }
}

void setAdminOk(const String& msg, uint32_t ttlMs = 10000) {
  adminOkMsg = msg;
  adminOkUntilMs = msg.length() ? (millis() + ttlMs) : 0;
  if (msg.length()) {
    adminOkSeq++;
    adminAlertMsg = "";
    adminAlertUntilMs = 0;
  }
}

void setTrackerAlert(const String& msg, uint32_t ttlMs = 15000) {
  trackerAlertMsg = msg;
  trackerAlertUntilMs = msg.length() ? (millis() + ttlMs) : 0;
  if (msg.length()) trackerAlertSeq++;
}

void expireAlerts(uint32_t nowMs) {
  if (userAlertMsg.length() && userAlertUntilMs > 0 && nowMs >= userAlertUntilMs) {
    userAlertMsg = ""; userAlertUntilMs = 0;
  }
  if (adminAlertMsg.length() && adminAlertUntilMs > 0 && nowMs >= adminAlertUntilMs) {
    adminAlertMsg = ""; adminAlertUntilMs = 0;
  }
  if (adminOkMsg.length() && adminOkUntilMs > 0 && nowMs >= adminOkUntilMs) {
    adminOkMsg = ""; adminOkUntilMs = 0;
  }
  if (trackerAlertMsg.length() && trackerAlertUntilMs > 0 && nowMs >= trackerAlertUntilMs) {
    trackerAlertMsg = ""; trackerAlertUntilMs = 0;
  }
}

void triggerAlarm(const String& type, const String& detail, AlertScope scope = SCOPE_USER) {
  lifi.reset();
  wipeSessionSecrets();
  encNonceHex = "";
  encCipherHex = "";
  revealedCardBindHex = "";
  encTagHex = "";
  String fullMsg = type + ": " + detail;
  if (scope == SCOPE_ADMIN) {
    setAdminAlert(fullMsg, 12000);
  } else {
    setUserAlert(fullMsg, 10000);
  }
  setTrackerAlert(fullMsg, 15000);
  nodeMode = MODE_ALARM_HOLD;
  modeUntilMs = millis() + 3500;
  addAudit(type, detail, false);
  playAlarmBuzzer();
}

// -------------------- PENYIMPANAN NVS FLASH (ECIES SEALED BOX PER-KARTU) --------------------
void savePersistent() {
  prefs.begin("trivault3", false);
  prefs.putBool("actLow", ldrActiveLow);
  prefs.putUChar("buzMode", buzzerMode);
  prefs.putBytes("salt", masterSalt, 16);
  prefs.putBytes("pepper", nvsPepper, 32);
  for (int i = 0; i < MAX_CARDS; i++) {
    String p = "c" + String(i) + "_";
    prefs.putBool((p + "u").c_str(), cards[i].used);
    if (cards[i].used) {
      prefs.putString((p + "uid").c_str(), cards[i].uid);
      prefs.putString((p + "lbl").c_str(), cards[i].label);
      prefs.putString((p + "ttl").c_str(), cards[i].docTitle);
      prefs.putBytes((p + "act").c_str(), cards[i].slot.activeKey, 16);
      prefs.putBytes((p + "pnd").c_str(), cards[i].slot.pendingKey, 16);
      prefs.putBytes((p + "pkc").c_str(), cards[i].slot.pkCard, 32);
      prefs.putBytes((p + "epb").c_str(), cards[i].slot.ePub, 32);
      prefs.putBytes((p + "dnc").c_str(), cards[i].slot.docNonce, 16);
      prefs.putBytes((p + "tag").c_str(), cards[i].slot.hmacTag, 32);
      prefs.putUShort((p + "dln").c_str(), cards[i].slot.docLen);
      if (cards[i].slot.docLen > 0) {
        prefs.putBytes((p + "dcp").c_str(), cards[i].slot.docCipher, cards[i].slot.docLen);
      }
      prefs.putBool((p + "hp").c_str(), cards[i].slot.hasPending);
      prefs.putBool((p + "qr").c_str(), cards[i].slot.quarantined);
      prefs.putUChar((p + "st").c_str(), cards[i].slot.cloneStrikes);
      prefs.putUInt((p + "gen").c_str(), cards[i].slot.generation);
      prefs.putBool((p + "hpn").c_str(), cards[i].hasPin);
      if (cards[i].hasPin) {
        prefs.putBytes((p + "pns").c_str(), cards[i].pinSalt, 8);
        prefs.putBytes((p + "pnh").c_str(), cards[i].pinHash, 32);
      }
    }
  }
  prefs.end();
}

void loadPersistent() {
  prefs.begin("trivault3", true);
  ldrActiveLow = prefs.getBool("actLow", true);
  buzzerMode   = prefs.getUChar("buzMode", 0);
  if (buzzerMode > 2) buzzerMode = 0;
  if (prefs.getBytesLength("salt") == 16) prefs.getBytes("salt", masterSalt, 16);
  else esp_fill_random(masterSalt, 16);
  if (prefs.getBytesLength("pepper") == 32) prefs.getBytes("pepper", nvsPepper, 32);
  else esp_fill_random(nvsPepper, 32);

  for (int i = 0; i < MAX_CARDS; i++) {
    String p = "c" + String(i) + "_";
    cards[i].used = prefs.getBool((p + "u").c_str(), false);
    if (cards[i].used) {
      cards[i].uid      = prefs.getString((p + "uid").c_str(), "");
      cards[i].label    = prefs.getString((p + "lbl").c_str(), "");
      cards[i].docTitle = prefs.getString((p + "ttl").c_str(), "");
      prefs.getBytes((p + "act").c_str(), cards[i].slot.activeKey, 16);
      prefs.getBytes((p + "pnd").c_str(), cards[i].slot.pendingKey, 16);
      prefs.getBytes((p + "pkc").c_str(), cards[i].slot.pkCard, 32);
      prefs.getBytes((p + "epb").c_str(), cards[i].slot.ePub, 32);
      prefs.getBytes((p + "dnc").c_str(), cards[i].slot.docNonce, 16);
      prefs.getBytes((p + "tag").c_str(), cards[i].slot.hmacTag, 32);
      cards[i].slot.docLen = prefs.getUShort((p + "dln").c_str(), 0);
      if (cards[i].slot.docLen > MAX_CARD_DOC_BYTES) cards[i].slot.docLen = 0;
      if (cards[i].slot.docLen > 0) prefs.getBytes((p + "dcp").c_str(), cards[i].slot.docCipher, cards[i].slot.docLen);
      cards[i].slot.hasPending   = prefs.getBool((p + "hp").c_str(), false);
      cards[i].slot.quarantined  = prefs.getBool((p + "qr").c_str(), false);
      cards[i].slot.cloneStrikes = prefs.getUChar((p + "st").c_str(), 0);
      cards[i].slot.generation   = prefs.getUInt((p + "gen").c_str(), 1);
      cards[i].hasPin = prefs.getBool((p + "hpn").c_str(), false) &&
                        prefs.getBytesLength((p + "pns").c_str()) == 8 &&
                        prefs.getBytesLength((p + "pnh").c_str()) == 32;
      if (cards[i].hasPin) {
        prefs.getBytes((p + "pns").c_str(), cards[i].pinSalt, 8);
        prefs.getBytes((p + "pnh").c_str(), cards[i].pinHash, 32);
      }
    }
  }
  prefs.end();

  // Baca masterSalt lama dari namespace trivault2 (jika ada) untuk migrasi mulus kartu lama
  hasLegacySalt = false;
  if (prefs.begin("trivault2", true)) {
    if (prefs.getBytesLength("salt") == 16) {
      prefs.getBytes("salt", legacySalt, 16);
      hasLegacySalt = true;
    }
    prefs.end();
  }
}

int findCardByUid(const String& uid) {
  for (int i = 0; i < MAX_CARDS; i++) {
    if (cards[i].used && cards[i].uid.equalsIgnoreCase(uid)) return i;
  }
  return -1;
}

// Enkripsi ECIES Sealed Box ke slot kartu tanpa butuh kartu fisik di meja!
bool sealCardDocument(int idx, const String& title, const String& body) {
  if (idx < 0 || idx >= MAX_CARDS || !cards[idx].used) return false;
  String effectiveTitle = title;
  effectiveTitle.trim();
  if (effectiveTitle.length() == 0) effectiveTitle = "Encrypted Archive — " + cards[idx].label;

  String effectiveBody = body;
  effectiveBody.trim();
  if (effectiveBody.length() == 0) {
    effectiveBody = "Active vault slot for " + cards[idx].label + " — no message configured yet.";
  }

  size_t len = effectiveBody.length();
  if (len > MAX_CARD_DOC_BYTES) len = MAX_CARD_DOC_BYTES;

  uint8_t ePriv[32];
  esp_fill_random(ePriv, 32);
  esp_fill_random(cards[idx].slot.docNonce, 16);

  bool ok = sealAtRestMessage(
    ePriv,
    cards[idx].slot.pkCard,
    nvsPepper,
    cards[idx].uid.c_str(),
    cards[idx].slot.docNonce,
    (const uint8_t*)effectiveBody.c_str(),
    len,
    cards[idx].slot.ePub,
    cards[idx].slot.docCipher,
    cards[idx].slot.hmacTag
  );
  secureZero(ePriv, sizeof(ePriv));
  if (!ok) return false;

  cards[idx].docTitle = effectiveTitle;
  cards[idx].slot.docLen = (uint16_t)len;
  return true;
}

// -------------------- AKSES MIFARE CLASSIC SEKTOR 1 (BLOCKS 4, 5, 6, 7) --------------------
bool mifareAuthWithKeyA(byte blockAddr, const uint8_t keyBytes[6]) {
  MFRC522::MIFARE_Key k;
  memcpy(k.keyByte, keyBytes, 6);
  return rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, blockAddr, &k, &(rfid.uid)) == MFRC522::STATUS_OK;
}

bool mifareReadBlock(byte blockAddr, uint8_t out16[16]) {
  byte buf[18];
  byte sz = sizeof(buf);
  if (rfid.MIFARE_Read(blockAddr, buf, &sz) != MFRC522::STATUS_OK) return false;
  memcpy(out16, buf, 16);
  return true;
}

bool mifareWriteBlock(byte blockAddr, const uint8_t in16[16]) {
  MFRC522::StatusCode st = rfid.MIFARE_Write(blockAddr, (byte*)in16, 16);
  if (st != MFRC522::STATUS_OK) {
    Serial.printf("[RFID] MIFARE_Write blk %u failed: %s (%u)\n", blockAddr, rfid.GetStatusCodeName(st), (unsigned)st);
    return false;
  }
  return true;
}

bool mifareWriteBlockRetry(byte blockAddr, const uint8_t in16[16], const uint8_t keyA[6]) {
  if (mifareWriteBlock(blockAddr, in16)) return true;
  delay(20);
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  byte atqa[2]; byte atqaLen = sizeof(atqa);
  if (rfid.PICC_WakeupA(atqa, &atqaLen) == MFRC522::STATUS_OK && rfid.PICC_ReadCardSerial()) {
    if (mifareAuthWithKeyA(blockAddr, keyA)) {
      return mifareWriteBlock(blockAddr, in16);
    }
  }
  return false;
}

// -------------------- KONTROL 3 LED (SIDE-CHANNEL MUTED) --------------------
void updateLeds(uint32_t nowMs) {
  switch (nodeMode) {
    case MODE_IDLE:
      digitalWrite(PIN_LED_RED, LOW);
      digitalWrite(PIN_LED_YEL, LOW);
      digitalWrite(PIN_LED_GRN, LOW);
      break;
    case MODE_PROVISION:
      digitalWrite(PIN_LED_RED, LOW);
      digitalWrite(PIN_LED_YEL, ((nowMs / 220) % 2) ? HIGH : LOW);
      digitalWrite(PIN_LED_GRN, LOW);
      break;
    case MODE_WAIT_COMMIT:
    case MODE_WAIT_REVEAL:
    case MODE_WAIT_LIFI:
      digitalWrite(PIN_LED_RED, LOW);
      digitalWrite(PIN_LED_YEL, HIGH);
      digitalWrite(PIN_LED_GRN, LOW);
      break;
    case MODE_UNLOCKED:
    case MODE_SUCCESS_HOLD:
      digitalWrite(PIN_LED_RED, LOW);
      digitalWrite(PIN_LED_YEL, LOW);
      digitalWrite(PIN_LED_GRN, HIGH);
      break;
    case MODE_ALARM_HOLD:
      digitalWrite(PIN_LED_RED, ((nowMs / 120) % 2) ? HIGH : LOW);
      digitalWrite(PIN_LED_YEL, LOW);
      digitalWrite(PIN_LED_GRN, LOW);
      break;
  }
}

// -------------------- POLLING RFID RC522 (PER-CARD ECIES + ROLLING KEY) --------------------
void initRfidReader() {
  rfid.PCD_Init();
  delay(4);
  rfid.PCD_SetAntennaGain(rfid.RxGain_max);
}

void ensureRfidHealthy(uint32_t nowMs) {
  static uint32_t lastHealthMs = 0;
  if (nowMs - lastHealthMs < 2500) return;
  lastHealthMs = nowMs;
  byte ver = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  byte tx  = rfid.PCD_ReadRegister(MFRC522::TxControlReg);
  if (ver == 0x00 || ver == 0xFF || (tx & 0x03) != 0x03) {
    Serial.printf("[RFID] RC522 fault detected (ver=0x%02X tx=0x%02X), auto re-init...\n", ver, tx);
    initRfidReader();
  }
}

void pollRfid(uint32_t nowMs) {
  // Hanya baca kartu saat perangkat siap (MODE_IDLE) atau sedang mendaftarkan kartu (MODE_PROVISION).
  // Mencegah pembacaan berulang & bunyi buzzer terus-menerus saat kartu masih menempel di MODE_WAIT_COMMIT / MODE_WAIT_REVEAL.
  if (nodeMode != MODE_IDLE && nodeMode != MODE_PROVISION) return;

  ensureRfidHealthy(nowMs);

  static uint32_t lastPollMs = 0;
  static uint32_t tapCooldownUntilMs = 0;
  if (nowMs < tapCooldownUntilMs) return;
  if (nowMs - lastPollMs < 150) return;
  lastPollMs = nowMs;

  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
  tapCooldownUntilMs = nowMs + 1200;

  String uidStr;
  for (byte i = 0; i < rfid.uid.size; i++) {
    char h[4];
    snprintf(h, sizeof(h), "%s%02X", (i > 0 ? ":" : ""), rfid.uid.uidByte[i]);
    uidStr += h;
  }

  uint8_t divKeyA[6], divKeyB[6];
  deriveDiversifiedMifareKeys(masterSalt, uidStr.c_str(), divKeyA, divKeyB);

  // 1. Mode Provisioning (Tulis Block 4 Key, Blocks 5-6 sk_card, Block 7 Diversified Trailer, + Seal ECIES Box)
  if (nodeMode == MODE_PROVISION) {
    int existingIdx = findCardByUid(uidStr);
    uint8_t legacyKeyA[6], legacyKeyB[6];
    if (hasLegacySalt) {
      deriveDiversifiedMifareKeys(legacySalt, uidStr.c_str(), legacyKeyA, legacyKeyB);
    }

    // Coba autentikasi dengan urutan: current divKeyA (jika sudah terdaftar) / factory FF..FF / legacy trivault2
    const uint8_t* tryKeys[3];
    bool           needsUpgrade[3];
    int            numTries = 0;

    if (existingIdx >= 0) {
      tryKeys[numTries] = divKeyA;                   needsUpgrade[numTries] = false; numTries++;
      tryKeys[numTries] = factoryDefaultKey.keyByte; needsUpgrade[numTries] = true;  numTries++;
    } else {
      tryKeys[numTries] = factoryDefaultKey.keyByte; needsUpgrade[numTries] = true;  numTries++;
      tryKeys[numTries] = divKeyA;                   needsUpgrade[numTries] = false; numTries++;
    }
    if (hasLegacySalt) {
      tryKeys[numTries] = legacyKeyA;                needsUpgrade[numTries] = true;  numTries++;
    }

    bool authOk = false;
    bool needsTrailerWrite = true;
    for (int t = 0; t < numTries; t++) {
      if (t > 0) {
        rfid.PICC_HaltA();
        rfid.PCD_StopCrypto1();
        byte atqa[2]; byte atqaLen = sizeof(atqa);
        if (rfid.PICC_WakeupA(atqa, &atqaLen) != MFRC522::STATUS_OK || !rfid.PICC_ReadCardSerial()) {
          break;
        }
      }
      if (mifareAuthWithKeyA(MIFARE_BLK_TRAIL, tryKeys[t])) {
        authOk = true;
        needsTrailerWrite = needsUpgrade[t];
        break;
      }
    }

    if (!authOk) {
      rfid.PICC_HaltA(); rfid.PCD_StopCrypto1();
      triggerAlarm("Card Authentication Failed",
        "Card " + uidStr + " is locked with an unrecognized Sector 1 key.",
        SCOPE_ADMIN);
      return;
    }

    uint8_t initKey[16], skCard[32], pkCard[32];
    esp_fill_random(initKey, 16);
    esp_fill_random(skCard, 32);
    x25519PublicKey(pkCard, skCard);

    bool wrOk = mifareWriteBlock(MIFARE_BLK_KEY, initKey) &&
                mifareWriteBlock(MIFARE_BLK_SHARE0, skCard) &&
                mifareWriteBlock(MIFARE_BLK_SHARE1, skCard + 16);

    if (wrOk && needsTrailerWrite) {
      uint8_t trailer[16];
      memcpy(trailer, divKeyA, 6);
      trailer[6] = 0xFF; trailer[7] = 0x07; trailer[8] = 0x80; trailer[9] = 0x69;
      memcpy(trailer + 10, divKeyB, 6);
      wrOk = mifareWriteBlock(MIFARE_BLK_TRAIL, trailer);
      secureZero(trailer, sizeof(trailer));
    }

    rfid.PICC_HaltA(); rfid.PCD_StopCrypto1();
    secureZero(skCard, sizeof(skCard));

    if (!wrOk) {
      secureZero(initKey, sizeof(initKey));
      secureZero(pkCard, sizeof(pkCard));
      initRfidReader();
      triggerAlarm("Sector 1 Write Failed", "EEPROM write to Blocks 4-7 failed on card " + uidStr + ". Hold the card steady.", SCOPE_ADMIN);
      return;
    }

    int idx = existingIdx;
    if (idx < 0) {
      for (int i = 0; i < MAX_CARDS; i++) if (!cards[i].used) { idx = i; break; }
    }
    if (idx < 0) {
      secureZero(initKey, sizeof(initKey));
      secureZero(pkCard, sizeof(pkCard));
      triggerAlarm("Card Registry Full", "Maximum capacity of " + String(MAX_CARDS) + " cards reached. Remove an old card first.", SCOPE_ADMIN);
      return;
    }

    cards[idx].used = true;
    cards[idx].uid = uidStr;
    cards[idx].label = provLabel;
    memcpy(cards[idx].slot.activeKey, initKey, 16);
    memcpy(cards[idx].slot.pkCard, pkCard, 32);
    cards[idx].slot.hasPending   = false;
    cards[idx].slot.quarantined  = false;
    cards[idx].slot.cloneStrikes = 0;
    cards[idx].slot.generation   = 1;

    esp_fill_random(cards[idx].pinSalt, 8);
    computeCardPinHash(cards[idx].pinSalt, provPin.c_str(), cards[idx].pinHash);
    cards[idx].hasPin = true;

    sealCardDocument(idx, provTitle, provBody);
    String doneLabel = provLabel;
    provPin   = "";
    provTitle = "";
    provBody  = "";
    savePersistent();
    addAudit("ECIES Provisioning", "Sector 1 keys, Card PIN & Sealed Box active for " + doneLabel + " (" + uidStr + ").", true);
    setAdminOk("Card for " + doneLabel + " (" + uidStr + ") provisioned, PIN-locked, and sealed.", 12000);
    playSuccessMelody();
    nodeMode = MODE_SUCCESS_HOLD;
    modeUntilMs = millis() + 3000;

    secureZero(initKey, sizeof(initKey));
    secureZero(pkCard, sizeof(pkCard));
    return;
  }

  // 2. Runtime Tap Mode: Accept ONLY Diversified Key A
  int idx = findCardByUid(uidStr);
  if (idx < 0) {
    rfid.PICC_HaltA(); rfid.PCD_StopCrypto1();
    triggerAlarm("Unregistered Card", "UID " + uidStr + " is not authorized on this node.");
    return;
  }

  if (cards[idx].slot.quarantined) {
    rfid.PICC_HaltA(); rfid.PCD_StopCrypto1();
    triggerAlarm("Card Quarantined", "Card " + cards[idx].label + " is locked after 3 clone detections.");
    return;
  }

  uint8_t block4[16], skCard[32];
  if (!mifareAuthWithKeyA(MIFARE_BLK_KEY, divKeyA) ||
      !mifareReadBlock(MIFARE_BLK_KEY, block4) ||
      !mifareReadBlock(MIFARE_BLK_SHARE0, skCard) ||
      !mifareReadBlock(MIFARE_BLK_SHARE1, skCard + 16)) {
    rfid.PICC_HaltA(); rfid.PCD_StopCrypto1();
    secureZero(skCard, sizeof(skCard));
    initRfidReader();
    triggerAlarm("Sector 1 Auth Failed", "Card " + uidStr + " failed diversified Key A authentication.");
    return;
  }

  RollingVerifyResult vr = verifyDualSlotKey(cards[idx].slot, block4, sessionCardKey);
  if (vr == ROLL_ERR_CLONE_STRIKE || vr == ROLL_ERR_QUARANTINED) {
    rfid.PICC_HaltA(); rfid.PCD_StopCrypto1();
    secureZero(skCard, sizeof(skCard));
    savePersistent();
    if (vr == ROLL_ERR_QUARANTINED) {
      triggerAlarm("3-Strike Clone Quarantine", "Card " + cards[idx].label + " permanently quarantined until unlocked by Admin.");
    } else {
      triggerAlarm("EEPROM Clone Detected",
        "Stale/cloned Block 4 key (" + String(cards[idx].slot.cloneStrikes) + "/3 strikes before quarantine).");
    }
    return;
  }

  // Strict Write-Failure Abort: nextKey must be written before entering MODE_WAIT_COMMIT
  uint8_t nextKey[16];
  esp_fill_random(nextKey, 16);
  if (!mifareWriteBlockRetry(MIFARE_BLK_KEY, nextKey, divKeyA)) {
    rfid.PICC_HaltA(); rfid.PCD_StopCrypto1();
    secureZero(skCard, sizeof(skCard));
    secureZero(nextKey, sizeof(nextKey));
    triggerAlarm("Key Rotation Interrupted", "Card removed too quickly while writing Block 4. Tap the card again.");
    return;
  }
  stagePendingRollingKey(cards[idx].slot, nextKey);
  savePersistent();
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  secureZero(nextKey, sizeof(nextKey));

  // Buka ECIES Sealed Box khusus milik kartu ini di RAM sementara (HMAC-SHA256 verified!)
  sessionPlainDocVolatile = "";
  if (cards[idx].slot.docLen > 0) {
    uint8_t* pBuf = (uint8_t*)malloc(cards[idx].slot.docLen + 1);
    if (pBuf) {
      bool okOpen = openAtRestMessage(
        skCard,
        cards[idx].slot.ePub,
        nvsPepper,
        cards[idx].uid.c_str(),
        cards[idx].slot.docNonce,
        cards[idx].slot.docCipher,
        cards[idx].slot.docLen,
        cards[idx].slot.hmacTag,
        pBuf
      );
      if (okOpen) {
        pBuf[cards[idx].slot.docLen] = '\0';
        sessionPlainDocVolatile = String((char*)pBuf);
      } else {
        secureZero(pBuf, cards[idx].slot.docLen);
        free(pBuf);
        secureZero(skCard, sizeof(skCard));
        triggerAlarm("ECIES Integrity Failed", "HMAC-SHA256 verification of Sealed Box failed for " + cards[idx].label + ".");
        return;
      }
      secureZero(pBuf, cards[idx].slot.docLen);
      free(pBuf);
    }
  }

  computeCardBinding(sessionCardKey, skCard, sessionCardBind);
  secureZero(skCard, sizeof(skCard));

  activeCardIdx = idx;
  tapPinAttempts = 0;
  esp_fill_random(sessionTapNonce, 16);
  encNonceHex = "";
  encCipherHex = "";
  revealedCardBindHex = "";
  encTagHex = "";
  setUserAlert("");
  nodeMode = MODE_WAIT_COMMIT;
  modeUntilMs = nowMs + 45000;
  playTapOk();
  Serial.printf("[RFID] Sector 1 valid (%s, Gen #%lu). ECIES Sealed Box opened in RAM. Waiting for X25519 Commit...\n",
    cards[idx].label.c_str(), (unsigned long)cards[idx].slot.generation);
}

// -------------------- ENKRIPSI PAYLOAD SAAT 8-BIT LI-FI SAS SAH --------------------
void finalizeUnlockedPayload() {
  if (activeCardIdx < 0) return;

  commitPendingRollingKey(cards[activeCardIdx].slot);
  savePersistent();

  uint8_t kSession[32];
  deriveTriBandSessionKey(sessionKx25519, sessionCardBind, sessionRc, sessionRs, kSession);

  char codeBuf[20];
  snprintf(codeBuf, sizeof(codeBuf), "TV-%02X%02X-%02X%02X", kSession[0], kSession[1], kSession[2], kSession[3]);

  char cbHex[65];
  bytesToHex(sessionCardBind, 32, cbHex);
  revealedCardBindHex = String(cbHex);

  String plainJson = "{";
  plainJson += "\"title\":\"" + jsonEsc(cards[activeCardIdx].docTitle) + "\",";
  plainJson += "\"body\":\"" + jsonEsc(sessionPlainDocVolatile) + "\",";
  plainJson += "\"code\":\"" + String(codeBuf) + "\",";
  plainJson += "\"owner\":\"" + jsonEsc(cards[activeCardIdx].label) + "\",";
  plainJson += "\"gen\":" + String(cards[activeCardIdx].slot.generation) + ",";
  plainJson += "\"time\":\"" + formatClock() + "\"}";

  uint8_t nonce[16];
  esp_fill_random(nonce, 16);
  size_t len = plainJson.length();
  uint8_t* cipherBuf = (uint8_t*)malloc(len);
  if (cipherBuf) {
    sha256CtrXor(kSession, nonce, (const uint8_t*)plainJson.c_str(), cipherBuf, len);
    uint8_t tTag[32];
    computeTransportTag(kSession, nonce, cipherBuf, len, tTag);
    char tHex[65];
    bytesToHex(tTag, 32, tHex);
    encTagHex = String(tHex);
    char nHex[33];
    bytesToHex(nonce, 16, nHex);
    encNonceHex = String(nHex);
    char* cHex = (char*)malloc(len * 2 + 1);
    if (cHex) {
      bytesToHex(cipherBuf, len, cHex);
      encCipherHex = String(cHex);
      free(cHex);
    }
    secureZero(cipherBuf, len);
    free(cipherBuf);
  }
  secureZero(kSession, sizeof(kSession));
  sessionPlainDocVolatile = "";

  addSniffPacket("ESP32 -> CLIENT", "TRIBAND CIPHERTEXT (X25519 + ECIES + CBR)",
    "NONCE=" + encNonceHex + " | CIPHER=" + encCipherHex.substring(0, 88) + "...");
  addAudit("Tri-Band Access Granted",
    cards[activeCardIdx].label + " unlocked encrypted archive (Gen #" + String(cards[activeCardIdx].slot.generation) + ").", true);

  nodeMode = MODE_UNLOCKED;
  modeUntilMs = millis() + 5000;
  playSuccessMelody();
}

// -------------------- AUTH ADMIN (CHALLENGE-RESPONSE + X-ADMIN-TOKEN) --------------------
bool checkAdminToken() {
  String tok = server.header("X-Admin-Token");
  if (tok.length() == 0 || activeAdminToken.length() == 0 || millis() > adminTokenUntilMs) return false;
  return tok == activeAdminToken;
}

void handleAdminChallenge() {
  uint8_t n[16];
  esp_fill_random(n, 16);
  char hex[33];
  bytesToHex(n, 16, hex);
  adminChallengeHex = String(hex);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", "{\"nonce\":\"" + adminChallengeHex + "\"}");
}

void handleAdminLogin() {
  String proof = server.arg("proof");
  proof.trim();
  proof.toUpperCase();
  if (adminChallengeHex.length() != 32 || proof.length() != 64) {
    server.send(403, "application/json", "{\"ok\":false,\"msg\":\"Invalid login challenge.\"}");
    return;
  }
  char expected[65];
  computeAdminProof(adminPin.c_str(), adminChallengeHex.c_str(), expected);
  adminChallengeHex = "";
  if (!ctEqual((const uint8_t*)proof.c_str(), (const uint8_t*)expected, 64)) {
    server.send(403, "application/json", "{\"ok\":false,\"msg\":\"Incorrect Administrator PIN.\"}");
    return;
  }
  uint8_t tBytes[16];
  esp_fill_random(tBytes, 16);
  char tHex[33];
  bytesToHex(tBytes, 16, tHex);
  activeAdminToken = String(tHex);
  adminTokenUntilMs = millis() + 600000;
  server.send(200, "application/json", "{\"ok\":true,\"token\":\"" + activeAdminToken + "\"}");
}

// -------------------- HTTP REST API --------------------
void sendJson(int code, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}

void handleRoot() { server.send_P(200, "text/html", USER_HTML); }
void handleAdminPage() { server.send_P(200, "text/html", ADMIN_HTML); }
void handleTrackerPage() { server.send_P(200, "text/html", TRACKER_HTML); }

void handleRemoteAttempt() {
  String msg = "Wi-Fi unlock request rejected without valid RFID session and optical SAS.";
  setTrackerAlert("Remote Access Denied: " + msg, 15000);
  addAudit("Remote Access Denied", msg, false);
  sendJson(403, "{\"ok\":false,\"msg\":\"Access denied. Tap a registered RFID card and complete 8-bit optical verification first.\"}");
}

void handleDhCommit() {
  if (nodeMode != MODE_WAIT_COMMIT || activeCardIdx < 0) {
    sendJson(409, "{\"ok\":false,\"msg\":\"Tap an authorized RFID card first.\"}");
    return;
  }
  String pkHex = server.arg("pkClient"); pkHex.trim(); pkHex.toUpperCase();
  String cmHex = server.arg("commit");   cmHex.trim(); cmHex.toUpperCase();
  uint8_t candPkClient[32], candCommit[32];
  if (!hexToBytes(pkHex.c_str(), candPkClient, 32) || !hexToBytes(cmHex.c_str(), candCommit, 32)) {
    sendJson(400, "{\"ok\":false,\"msg\":\"Invalid X25519 key or commitment format.\"}");
    return;
  }

  memcpy(sessionPkClient, candPkClient, 32);
  memcpy(sessionCommit, candCommit, 32);

  uint8_t skS[32];
  esp_fill_random(skS, 32);
  if (!x25519PublicKey(sessionPkServer, skS) || !x25519ScalarMult(sessionKx25519, skS, sessionPkClient)) {
    secureZero(skS, sizeof(skS));
    triggerAlarm("Weak X25519 Key", "Low-order curve point (all-zero shared secret) rejected.");
    sendJson(400, "{\"ok\":false,\"msg\":\"Invalid X25519 public key.\"}");
    return;
  }
  secureZero(skS, sizeof(skS));
  esp_fill_random(sessionRs, 16);

  char pkSHex[65], rsHex[33];
  bytesToHex(sessionPkServer, 32, pkSHex);
  bytesToHex(sessionRs, 16, rsHex);

  addSniffPacket("CLIENT -> ESP32", "MOVE 1: X25519 PK_C + COMMIT", "PK_C=" + pkHex.substring(0, 32) + "... | H=" + cmHex.substring(0, 32) + "...");
  addSniffPacket("ESP32 -> CLIENT", "MOVE 2: X25519 PK_S + R_S", "PK_S=" + String(pkSHex).substring(0, 32) + "... | R_S=" + String(rsHex));

  nodeMode = MODE_WAIT_REVEAL;
  modeUntilMs = millis() + 10000;   // a real client reveals right after Move 2
  sendJson(200, "{\"ok\":true,\"pkServer\":\"" + String(pkSHex) + "\",\"rs\":\"" + String(rsHex) + "\",\"uid\":\"" + jsonEsc(cards[activeCardIdx].uid) + "\"}");
}

void handleDhReveal() {
  if (nodeMode != MODE_WAIT_REVEAL || activeCardIdx < 0) {
    sendJson(200, "{\"ok\":false,\"msg\":\"Handshake session is not active.\"}");
    return;
  }
  String rcHex = server.arg("rc"); rcHex.trim(); rcHex.toUpperCase();
  if (!hexToBytes(rcHex.c_str(), sessionRc, 16)) {
    sendJson(200, "{\"ok\":false,\"msg\":\"Invalid nonce R_C.\"}");
    return;
  }

  uint8_t checkCommit[32];
  computeClientCommitment(sessionPkClient, sessionRc, checkCommit);
  if (!ctEqual(checkCommit, sessionCommit, 32)) {
    triggerAlarm("Commit-Reveal Mismatch", "Commit-Before-Reveal handshake tampering detected.");
    sendJson(200, "{\"ok\":false,\"msg\":\"Commitment verification failed.\"}");
    return;
  }

  // Per-Card PIN proof, keyed by K_x25519 so a passive sniffer cannot brute-force it offline.
  // A single wrong attempt aborts the session and requires a fresh physical tap.
  if (cards[activeCardIdx].hasPin) {
    String pinProofHex = server.arg("pinProof");
    pinProofHex.trim(); pinProofHex.toUpperCase();
    uint8_t candPinProof[32], expectedPinProof[32];
    bool validFormat = hexToBytes(pinProofHex.c_str(), candPinProof, 32);
    if (validFormat) {
      computeCardPinProof(sessionKx25519, sessionRc, sessionRs, cards[activeCardIdx].pinHash,
                          sessionTapNonce, sessionPkClient, sessionPkServer, expectedPinProof);
    }
    bool pinOk = validFormat && ctEqual(candPinProof, expectedPinProof, 32);
    secureZero(expectedPinProof, sizeof(expectedPinProof));
    if (!pinOk) {
      triggerAlarm("Invalid Card PIN", "Incorrect card PIN. Session aborted; tap the card again.", SCOPE_USER);
      sendJson(403, "{\"ok\":false,\"msg\":\"Incorrect card PIN. Session aborted; tap the card again.\"}");
      return;
    }
  }

  uint8_t sas8 = computeCommittedSas8(sessionPkClient, sessionPkServer, sessionRc, sessionRs, cards[activeCardIdx].uid.c_str());
  addSniffPacket("CLIENT -> ESP32", "MOVE 3: REVEAL R_C + PINPROOF", "R_C=" + rcHex + " (SAS_8 NEVER TRANSMITTED OVER WI-FI)");

  lifi.arm(sas8, millis(), 25000, readLdrBright());
  nodeMode = MODE_WAIT_LIFI;
  sendJson(200, "{\"ok\":true}");
}

void handleState() {
  uint32_t nowMs = millis();
  String mStr = "IDLE";
  uint32_t remSec = 0;
  if (nodeMode == MODE_PROVISION) { mStr = "PROVISION"; remSec = (nowMs < modeUntilMs) ? ((modeUntilMs - nowMs) / 1000) : 0; }
  else if (nodeMode == MODE_WAIT_COMMIT) { mStr = "WAIT_COMMIT"; remSec = (nowMs < modeUntilMs) ? ((modeUntilMs - nowMs) / 1000) : 0; }
  else if (nodeMode == MODE_WAIT_REVEAL) { mStr = "WAIT_REVEAL"; remSec = (nowMs < modeUntilMs) ? ((modeUntilMs - nowMs) / 1000) : 0; }
  else if (nodeMode == MODE_WAIT_LIFI) { mStr = "WAIT_LIFI"; remSec = (lifi.remainingMs(nowMs) + 999) / 1000; }
  else if (nodeMode == MODE_UNLOCKED || nodeMode == MODE_SUCCESS_HOLD) { mStr = "UNLOCKED"; }
  else if (nodeMode == MODE_ALARM_HOLD) { mStr = "ALARM"; }

  String json;
  json.reserve(2048);
  json = "{";
  json += "\"mode\":\"" + mStr + "\",";
  json += "\"remSec\":" + String(remSec) + ",";
  json += "\"ldrBright\":" + String(readLdrBright() ? "true" : "false") + ",";
  json += "\"userAlert\":\"" + jsonEsc(userAlertMsg) + "\",";
  json += "\"userAlertSeq\":" + String(userAlertSeq) + ",";
  json += "\"trackerAlert\":\"" + jsonEsc(trackerAlertMsg) + "\",";
  json += "\"trackerAlertSeq\":" + String(trackerAlertSeq) + ",";
  json += "\"provLabel\":\"" + jsonEsc(provLabel) + "\",";

  // Privasi Layar: nama pemilik kartu & UID TIDAK disiarkan saat WAIT_COMMIT (hanya tampil setelah dekripsi di HP pemilik)
  if (activeCardIdx >= 0 && nodeMode == MODE_WAIT_COMMIT) {
    char tNonceHex[33];
    bytesToHex(sessionTapNonce, 16, tNonceHex);
    json += "\"cardGen\":" + String(cards[activeCardIdx].slot.generation) + ",";
    json += "\"requirePin\":" + String(cards[activeCardIdx].hasPin ? "true" : "false") + ",";
    json += "\"tapNonce\":\"" + String(tNonceHex) + "\",";
    if (cards[activeCardIdx].hasPin) {
      char tSaltHex[17];
      bytesToHex(cards[activeCardIdx].pinSalt, 8, tSaltHex);
      json += "\"tapSalt\":\"" + String(tSaltHex) + "\",";
    }
  }

  if (nodeMode == MODE_UNLOCKED && encCipherHex.length() > 0) {
    json += "\"enc\":{\"nonce\":\"" + encNonceHex + "\",\"cipher\":\"" + encCipherHex + "\",\"tag\":\"" + encTagHex + "\",\"cardBind\":\"" + revealedCardBindHex + "\"},";
  }

  json += "\"packets\":[";
  for (int i = 0; i < packetCount; i++) {
    if (i > 0) json += ",";
    json += "{\"time\":\"" + jsonEsc(packets[i].time) + "\",\"dir\":\"" + jsonEsc(packets[i].dir) +
            "\",\"label\":\"" + jsonEsc(packets[i].label) + "\",\"hex\":\"" + jsonEsc(packets[i].hex) + "\"}";
  }
  json += "],\"audits\":[";
  for (int i = 0; i < auditCount; i++) {
    if (i > 0) json += ",";
    json += "{\"time\":\"" + jsonEsc(audits[i].time) + "\",\"type\":\"" + jsonEsc(audits[i].type) +
            "\",\"detail\":\"" + jsonEsc(audits[i].detail) + "\",\"ok\":" + String(audits[i].ok ? "true" : "false") + "}";
  }
  json += "]";

  if (checkAdminToken()) {
    json += ",\"admin\":{\"buzzerMode\":" + String(buzzerMode) +
            ",\"adminAlert\":\"" + jsonEsc(adminAlertMsg) +
            "\",\"adminAlertSeq\":" + String(adminAlertSeq) +
            ",\"adminOk\":\"" + jsonEsc(adminOkMsg) +
            "\",\"adminOkSeq\":" + String(adminOkSeq) + ",\"cards\":[";
    bool first = true;
    for (int i = 0; i < MAX_CARDS; i++) {
      if (!cards[i].used) continue;
      if (!first) json += ",";
      first = false;
      json += "{\"uid\":\"" + jsonEsc(cards[i].uid) + "\",\"label\":\"" + jsonEsc(cards[i].label) +
              "\",\"docTitle\":\"" + jsonEsc(cards[i].docTitle) + "\",\"gen\":" + String(cards[i].slot.generation) +
              ",\"hasPin\":" + String(cards[i].hasPin ? "true" : "false") +
              ",\"strikes\":" + String(cards[i].slot.cloneStrikes) +
              ",\"quarantined\":" + String(cards[i].slot.quarantined ? "true" : "false") + "}";
    }
    json += "]}";
  }

  json += "}";
  sendJson(200, json);
}

bool requireAdmin() {
  if (!checkAdminToken()) {
    sendJson(403, "{\"ok\":false,\"msg\":\"Admin session is invalid or expired.\"}");
    return false;
  }
  return true;
}

void handleAdminProvision() {
  if (!requireAdmin()) return;
  provLabel = server.arg("label"); provLabel.trim();
  provPin   = server.arg("pin");   provPin.trim();
  provTitle = server.arg("title"); provTitle.trim();
  provBody  = server.arg("body");  provBody.trim();
  if (provLabel.length() == 0) {
    sendJson(400, "{\"ok\":false,\"msg\":\"Cardholder name is required.\"}");
    return;
  }
  bool pinDigitsOk = (provPin.length() >= 4 && provPin.length() <= 6);
  for (size_t i = 0; i < provPin.length() && pinDigitsOk; i++) {
    if (provPin[i] < '0' || provPin[i] > '9') pinDigitsOk = false;
  }
  if (!pinDigitsOk) {
    sendJson(400, "{\"ok\":false,\"msg\":\"Card PIN must be 4 to 6 numeric digits.\"}");
    return;
  }
  setAdminAlert("");
  setAdminOk("");
  lifi.reset();
  nodeMode = MODE_PROVISION;
  modeUntilMs = millis() + 45000;
  playTick();
  sendJson(200, "{\"ok\":true}");
}

void handleAdminUnquarantine() {
  if (!requireAdmin()) return;
  int idx = findCardByUid(server.arg("uid"));
  if (idx >= 0) {
    cards[idx].slot.quarantined = false;
    cards[idx].slot.cloneStrikes = 0;
    savePersistent();
    addAudit("Quarantine Lifted", "Admin unlocked quarantined card " + cards[idx].label + ".", true);
    setAdminOk("Quarantine lifted for card " + cards[idx].label + ".", 8000);
  }
  sendJson(200, "{\"ok\":true}");
}

void handleAdminDeleteCard() {
  if (!requireAdmin()) return;
  int idx = findCardByUid(server.arg("uid"));
  if (idx >= 0) {
    String lbl = cards[idx].label;
    cards[idx].used = false;
    cards[idx].hasPin = false;
    savePersistent();
    setAdminOk("Card " + lbl + " removed from registry.", 8000);
  }
  sendJson(200, "{\"ok\":true}");
}

void handleAdminDoc() {
  if (!requireAdmin()) return;
  int idx = findCardByUid(server.arg("uid"));
  if (idx < 0) { sendJson(400, "{\"ok\":false,\"msg\":\"Select a registered card first.\"}"); return; }
  if (!sealCardDocument(idx, server.arg("title"), server.arg("body"))) {
    setAdminAlert("Failed to encrypt message into card Sealed Box.", 10000);
    sendJson(500, "{\"ok\":false,\"msg\":\"Failed to encrypt message into card Sealed Box.\"}");
    return;
  }
  savePersistent();
  addAudit("Archive Updated", "ECIES Sealed Box for " + cards[idx].label + " updated without physical card.", true);
  setAdminOk("New message sealed (ECIES Sealed Box) for " + cards[idx].label + ".", 10000);
  playTick();
  sendJson(200, "{\"ok\":true,\"msg\":\"New message sealed (ECIES Sealed Box) for " + jsonEsc(cards[idx].label) + ".\"}");
}

void handleAdminClearAudit() {
  if (!requireAdmin()) return;
  auditCount = 0;
  packetCount = 0;
  setUserAlert("");
  setAdminAlert("");
  setTrackerAlert("");
  setAdminOk("Audit logs and packet capture cleared.", 6000);
  sendJson(200, "{\"ok\":true}");
}

void handleAdminLdrPolarity() {
  if (!requireAdmin()) return;
  ldrActiveLow = !ldrActiveLow;
  savePersistent();
  playTick();
  setAdminOk("LDR sensor polarity inverted.", 6000);
  sendJson(200, "{\"ok\":true}");
}

void handleAdminBuzzerTest() {
  if (!requireAdmin()) return;
  playTapOk();
  sendJson(200, "{\"ok\":true,\"mode\":" + String(buzzerMode) + "}");
}

void handleAdminBuzzerMode() {
  if (!requireAdmin()) return;
  setBuzzerState(false);
  buzzerMode = (buzzerMode + 1) % 3;
  savePersistent();
  playTapOk();
  setAdminOk("Buzzer driver mode updated.", 6000);
  sendJson(200, "{\"ok\":true,\"mode\":" + String(buzzerMode) + "}");
}

// -------------------- SETUP & LOOP --------------------
void setup() {
  Serial.begin(115200);
  for (byte i = 0; i < 6; i++) factoryDefaultKey.keyByte[i] = 0xFF;

  pinMode(PIN_LDR_DO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_YEL, OUTPUT);
  pinMode(PIN_LED_GRN, OUTPUT);
  setBuzzerState(false);

  loadPersistent();
  SPI.begin(18, 19, 23, PIN_RFID_SS);
  initRfidReader();

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, netMsk);
  WiFi.softAP(AP_SSID, AP_PASS);
  dnsServer.start(53, "*", apIP);

  const char* headerKeys[] = { "X-Admin-Token" };
  server.collectHeaders(headerKeys, 1);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/admin", HTTP_GET, handleAdminPage);
  server.on("/admin/", HTTP_GET, handleAdminPage);
  server.on("/tracker", HTTP_GET, handleTrackerPage);
  server.on("/tracker/", HTTP_GET, handleTrackerPage);
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/dh/commit", HTTP_POST, handleDhCommit);
  server.on("/api/dh/reveal", HTTP_POST, handleDhReveal);
  server.on("/api/remote_attempt", HTTP_POST, handleRemoteAttempt);
  server.on("/api/admin/challenge", HTTP_GET, handleAdminChallenge);
  server.on("/api/admin/login", HTTP_POST, handleAdminLogin);
  server.on("/api/admin/provision", HTTP_POST, handleAdminProvision);
  server.on("/api/admin/unquarantine", HTTP_POST, handleAdminUnquarantine);
  server.on("/api/admin/delete_card", HTTP_POST, handleAdminDeleteCard);
  server.on("/api/admin/doc", HTTP_POST, handleAdminDoc);
  server.on("/api/admin/clear_audit", HTTP_POST, handleAdminClearAudit);
  server.on("/api/admin/ldr_polarity", HTTP_POST, handleAdminLdrPolarity);
  server.on("/api/admin/buzzer_test", HTTP_POST, handleAdminBuzzerTest);
  server.on("/api/admin/buzzer_mode", HTTP_POST, handleAdminBuzzerMode);
  server.onNotFound([]() {
    server.sendHeader("Location", String("http://") + apIP.toString() + "/", true);
    server.send(302, "text/plain", "");
  });

  server.begin();
  playTapOk();
  Serial.println("\nTriVault Per-Card ECIES Node Active -> Wi-Fi: TriVault-Node01");
  Serial.println("  User    : http://192.168.4.1/");
  Serial.println("  Admin   : http://192.168.4.1/admin");
  Serial.println("  Tracker : http://192.168.4.1/tracker");
}

void loop() {
  uint32_t nowMs = millis();
  dnsServer.processNextRequest();
  server.handleClient();
  updateBuzzer(nowMs);
  expireAlerts(nowMs);

  if ((nodeMode == MODE_PROVISION || nodeMode == MODE_WAIT_COMMIT || nodeMode == MODE_WAIT_REVEAL ||
       nodeMode == MODE_UNLOCKED || nodeMode == MODE_SUCCESS_HOLD || nodeMode == MODE_ALARM_HOLD) && nowMs >= modeUntilMs) {
    if (nodeMode == MODE_PROVISION) {
      provPin = "";
      rfid.PCD_StopCrypto1();
      triggerAlarm("Provisioning Timeout", "45-second registration window expired. Start provisioning again and tap the card.", SCOPE_ADMIN);
    } else if (nodeMode == MODE_WAIT_COMMIT || nodeMode == MODE_WAIT_REVEAL) {
      rfid.PCD_StopCrypto1();
      triggerAlarm("Tap Session Expired", "PIN/X25519 verification timed out. Tap the card again to restart.", SCOPE_USER);
    } else {
      if (nodeMode == MODE_UNLOCKED) wipeSessionSecrets();
      else if (nodeMode == MODE_ALARM_HOLD) rfid.PCD_StopCrypto1();
      nodeMode = MODE_IDLE;
    }
  }

  if (nodeMode == MODE_WAIT_LIFI && activeCardIdx >= 0) {
    LiFiEvent evt = lifi.update(readLdrBright(), nowMs);
    if (evt == LIFI_EVT_SYNC_OK) {
      Serial.printf("[LIFI] SYNC OK (%lu ms)\n", (unsigned long)lifi.lastPulseMs());
    } else if (evt == LIFI_EVT_VERIFIED) {
      finalizeUnlockedPayload();
    } else if (evt == LIFI_EVT_FAILED) {
      Serial.printf("[LIFI] FAILED state=%u lastPulse=%lu ms\n", (unsigned)lifi.state(), (unsigned long)lifi.lastPulseMs());
      initRfidReader();
      if (lifi.state() == LIFI_ERR_TIMEOUT) {
        triggerAlarm("Optical Verification Timeout", "8-bit optical SAS was not received within the time window.");
      } else if (lifi.state() == LIFI_ERR_MISMATCH) {
        triggerAlarm("Optical SAS Mismatch", "8-bit optical SAS mismatch — potential Man-in-the-Middle attack detected.");
      } else {
        triggerAlarm("Invalid Optical Pattern", "LDR sensor detected spoofed or dead-zone light pulses.");
      }
    }
  }

  pollRfid(nowMs);
  updateLeds(nowMs);
}
