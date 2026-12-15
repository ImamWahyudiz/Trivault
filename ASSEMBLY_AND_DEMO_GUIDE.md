# Hardware Assembly, LDR Calibration & Demonstration Guide

**Project:** TriVault — Post-Compromise Contained Tri-Band Physical-Layer Zero-Trust Data Vault (RFID + Per-Card PIN + X25519 3-Move CBR + 8-Bit Optical SAS)

## 1. Bill of Materials

1. ESP32 DevKit V1 (30-pin) + USB data cable
2. RFID RC522 module + MIFARE Classic 1K cards
3. 3-Pin LDR photoresistor module (LM393 comparator with blue trimmer potentiometer)
4. Active or passive buzzer (universal 3-mode driver supported in firmware)
5. 3 Status LEDs (Red, Yellow, Green) + 3 current-limiting resistors (220 to 330 Ohm)
6. Breadboard and jumper wires

## 2. Wiring Schematic & Pinout Table

![TriVault ESP32 Hardware Wiring Schematic](./wiring_schematic.svg)

> **Voltage Caution:** Connect RFID RC522 (3.3V) and LDR (VCC) strictly to the ESP32 3V3 rail. Never connect either module to 5V or VIN.

| Module | Module Pins | ESP32 DevKit V1 Pins |
| :--- | :--- | :--- |
| RFID RC522 | 3.3V, GND, SDA (SS), SCK, MOSI, MISO, RST | 3V3, GND, GPIO 5, GPIO 18, GPIO 23, GPIO 19, GPIO 22 (leave IRQ open) |
| 3-Pin LDR (LM393) | VCC, GND, DO | 3V3, GND, GPIO 32 |
| Buzzer | + (or S), - | GPIO 25, GND (for 3-pin KY-012, connect middle pin to 3V3) |
| Red LED + Resistor | Anode (+) via resistor, Cathode (-) | GPIO 26, GND |
| Yellow LED + Resistor | Anode (+) via resistor, Cathode (-) | GPIO 27, GND |
| Green LED + Resistor | Anode (+) via resistor, Cathode (-) | GPIO 14, GND |

## 3. Compiling & Uploading Firmware

### Using Arduino CLI

```powershell
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install "MFRC522"
arduino-cli compile --fqbn esp32:esp32:esp32 .\trivault_esp32
arduino-cli upload -p COM5 --fqbn esp32:esp32:esp32 .\trivault_esp32
```

### Using Arduino IDE

1. Install the **esp32** board package (by Espressif Systems) and the **MFRC522** library (by GithubCommunity).
2. Open `trivault_esp32/trivault_esp32.ino`, select **ESP32 Dev Module**, and click Upload.

## 4. Access Portals & 30-Second LDR Calibration

Connect your phone or laptop to the **TriVault-Node01** Wi-Fi SoftAP:
- User Portal: http://192.168.4.1/
- Admin Console (PIN 1234): http://192.168.4.1/admin
- Live Tracker & Wi-Fi Traffic Mirror: http://192.168.4.1/tracker

Calibration steps:
1. Open http://192.168.4.1/admin, sign in with PIN 1234, and navigate to **Cards & Sensors**.
2. Set your smartphone screen brightness to 100%.
3. Cover the LDR with a black screen at 1–2 cm distance and adjust the blue trimmer potentiometer until the status reads **Dark**.
4. Display a white screen at 1–2 cm distance and confirm the status switches immediately to **Bright**.

## 5. Four-Scene Demonstration Script

### Preparation
- In http://192.168.4.1/admin, enter a cardholder name, a 4–6 digit card PIN, and an optional archive title/message, then click **Provision & Seal Card** and tap a MIFARE Classic 1K card within 45 seconds.
- Open http://192.168.4.1/tracker on a laptop screen to display live Wi-Fi payloads and security events.
- Open http://192.168.4.1/ on the user smartphone.

### Demonstration Flow
1. **Scene 1 — Remote Access Rejection & Single-Strike PIN Defense:** Click **Open Vault Archive** without tapping a card (rejected with HTTP 403 and logged in Tracker). Then tap a valid card and enter an incorrect PIN — a single wrong PIN immediately triggers the Red LED alarm and requires a fresh tap.
2. **Scene 2 — Unregistered / Cloned Card & 3-Strike Quarantine:** Tap an unregistered card or a stale cloned card. On the third clone attempt, the card is permanently quarantined in NVS until unlocked by the administrator.
3. **Scene 3 — Optical Spoofing / Dead-Zone Rejection:** Tap a valid card, enter the correct PIN, and shine a random flashlight or dead-zone pulse (271–439 ms) onto the LDR — rejected as an invalid optical pattern while the Yellow LED stays steady.
4. **Scene 4 — Legitimate 4-Factor Unlock & Remote ECIES Update:** Tap the card, enter the valid PIN, and transmit the 8-bit optical SAS. The Green LED lights for 5 seconds, the payload decrypts locally with unique code TV-XXXX-XXXX, while Tracker shows only ciphertext. Finally, update the card's message in Admin without the physical card and verify the new message decrypts on the next tap.
