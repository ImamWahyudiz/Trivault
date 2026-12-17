# TriVault: Post-Compromise Contained Tri-Band Physical-Layer Zero-Trust Data Vault

TriVault is an air-gapped local data vault running on a single ESP32 microcontroller. It eliminates reliance on internet connectivity, cloud servers, and public Certificate Authorities by binding four independent verification factors across three physical electromagnetic spectra: 13.56 MHz RFID, 2.4 GHz Wi-Fi, and visible-light optical communication (Li-Fi).

## Live Interactive Portal

Explore the full documentation, browser protocol simulator, interactive 3D hardware housing, and 17-wire assembly checklist on GitHub Pages:

https://imamwahyudiz.github.io/Trivault/

## System Architecture

![TriVault Four-Factor Tri-Band Architecture](./architecture_diagram.svg)

### Security Layers

1. **Band 1 — 13.56 MHz RFID (MIFARE Classic 1K, Sector 1)**
   - **Block 4 (Dual-Slot Rolling Key):** A 128-bit single-tap rolling key with active and pending slots. A strict write-failure abort halts the session if the card is lifted before rotation completes.
   - **Blocks 5–6 (Per-Card ECIES Private Key):** Stores the 256-bit X25519 private key exclusively on the physical card. The ESP32 NVS Flash stores only the encrypted ECIES Sealed Box, an HMAC-SHA256 tag, and a hardware-random NVS pepper, ensuring a Flash memory dump yields zero plaintext and prevents cross-card access.
   - **Block 7 (Diversified Sector Keys):** Sector 1 Key A and Key B are uniquely derived per card UID from the node master salt, rejecting factory default 0xFF keys.
   - **3-Strike Clone Quarantine:** Three stale or cloned card attempts permanently quarantine the card in NVS until unlocked by an administrator.

2. **Factor 2 — Per-Card PIN Challenge-Response**
   - Each card is protected by a 4 to 6 digit cardholder PIN stored only as a salted SHA-256 verifier in NVS.
   - During a tap session, the client proves knowledge of the PIN in Move 3 with an HMAC keyed by the X25519 shared secret and bound to the single-use tap nonce and both public keys. A passive Wi-Fi sniffer therefore cannot brute-force the PIN offline from a captured transcript. A single incorrect PIN immediately aborts the session and requires a fresh physical tap.
   - Cardholder identity is never broadcast during the handshake stage; the owner name appears only inside the locally decrypted payload.

3. **Band 2 — 2.4 GHz Wi-Fi SoftAP (TriVault-Node01, 192.168.4.1)**
   - **Constant-Time RFC 7748 X25519:** Replaces legacy MODP Diffie-Hellman and rejects low-order curve points (all-zero shared secrets).
   - **3-Move Unidirectional Commit-Before-Reveal:** The client commits to its public key and random nonce before receiving the server parameters, closing deterministic Man-in-the-Middle attacks.
   - **Session Binding:** The transport key mixes the X25519 shared secret, the RFID card binding hash, and both Commit-Before-Reveal nonces. The card binding ties the session to the tapped card generation; confidentiality rests on X25519. The payload is encrypted with SHA-256-CTR and authenticated with HMAC-SHA256 (encrypt-then-MAC).
   - **Role-Separated Portals:** Separate local routes isolate User Access (/), Administrator Console (/admin, protected by challenge-response tokens), and the Live Wi-Fi Traffic Mirror (/tracker), each with scoped, auto-expiring alerts.

4. **Band 3 — Visible-Light Optical SAS (Smartphone Screen to LDR, GPIO 32)**
   - **170 ms PHY Guard Band:** Uses a 920 ms SYNC pulse (780–1150 ms), 160 ms for Bit 0 (60–270 ms), a rejected dead-zone at 271–439 ms, and 560 ms for Bit 1 (440–760 ms) to absorb ESP32 Wi-Fi jitter and CdS photoresistor lag while rejecting spoofed flashlight pulses.
   - **Side-Channel Muting:** Acoustic ticks are disabled and the Yellow status LED remains steady throughout the optical window so bit values never leak via sound or light reflections.

## Hardware Wiring Schematic

> **Voltage Caution:** Connect RFID RC522 (3.3V) and the LDR sensor (VCC) strictly to the ESP32 3V3 rail. Never connect either module to 5V or VIN.

![TriVault ESP32 Hardware Wiring Schematic](./wiring_schematic.svg)

For the interactive 3D housing model and 17-wire assembly checklist, visit the [TriVault GitHub Pages portal](https://imamwahyudiz.github.io/Trivault/).

## Status LED & Acoustic Indicators

| Device State | Status LEDs | Buzzer |
| :--- | :--- | :--- |
| Idle | All LEDs off | Silent (two short beeps on boot) |
| Card Provisioning | Yellow blinking (45 s window) | Single tick when started |
| Active Session (PIN / X25519 / Li-Fi) | Yellow steady (side-channel muted) | Two short beeps on valid tap; silent during PIN & Li-Fi |
| Access Granted / Card Provisioned | Green solid (5 s unlock / 3 s provision) | Three-note success melody |
| Failure / Threat / Timeout | Red blinking (3.5 s) | Four-beep warning alarm |

## Known Limitations

TriVault is a portfolio / coursework prototype, not a production security product.

- **MIFARE Classic is broken.** Crypto1 sector keys can be recovered with off-the-shelf tools, so the card's X25519 private key (Blocks 5–6) can be read by an attacker who holds the card. The rolling key only detects a clone after one of the copies is used. A production build should use DESFire EV2/EV3 or NTAG 424 DNA.
- **Open SoftAP and active attackers.** The SoftAP has no password. A passive sniffer cannot recover the card PIN, but any active man-in-the-middle on the network (a fake `TriVault-Node01` access point, or ARP spoofing on the real one) receives a PIN proof keyed to its own X25519 secret and can brute-force the PIN offline, even though the optical SAS later aborts that session. A balanced PAKE (CPace, SPAKE2) would close this.
- **Admin console.** The default admin PIN is `1234` and its challenge-response can be brute-forced from sniffed traffic. Change it before any demo on a shared network.
- **8-bit SAS.** A man-in-the-middle succeeds with probability 1/256 per tapped session.
- **Flash dump.** The NVS holds the card PIN verifier, so an attacker with a flash dump can pass the PIN step without knowing the PIN. The sealed document still requires the physical card.
- **Formal model.** `proverif/trivault_protocol.pv` is a symbolic model with the abstractions listed in its header; it does not model the PIN.

## Testing

Host-side tests cover SHA-256 (FIPS 180-4 vectors), HMAC-SHA256, X25519 (RFC 7748), the ECIES sealed box, the rolling key and quarantine logic, the Li-Fi decoder, and the PIN proof and transport MAC. A Node.js cross-check runs the real browser client code from `web_ui.h` and confirms it produces the same PIN proof and MAC as the firmware.

```powershell
g++ -std=c++14 -O2 -I trivault_esp32 tests/host_test.cpp -o host_test.exe
.\host_test.exe
node tests/crosscheck_js.js trivault_esp32/web_ui.h
```

## Repository Structure

| Path | Description |
| :--- | :--- |
| [index.html](./index.html) | GitHub Pages documentation landing portal linking all interactive tools and diagrams |
| [architecture_diagram.svg](./architecture_diagram.svg) | Publication-grade vector diagram of the 4-factor tri-band architecture |
| [wiring_schematic.svg](./wiring_schematic.svg) | Vector hardware wiring schematic for ESP32 DevKit V1 (17 connections) |
| [wiring_explorer.html](./wiring_explorer.html) | Interactive wiring explorer and 17-wire assembly checklist |
| [housing_3d.html](./housing_3d.html) | Interactive Three.js 3D enclosure and hardware housing model |
| [ASSEMBLY_AND_DEMO_GUIDE.md](./ASSEMBLY_AND_DEMO_GUIDE.md) | Pin-to-pin wiring table, LDR calibration, build instructions, and demo script |
| [trivault_esp32/trivault_esp32.ino](./trivault_esp32/trivault_esp32.ino) | Main ESP32 firmware (MIFARE Sector 1, per-card ECIES, PIN proof, X25519 CBR, HTTP portals) |
| [trivault_esp32/crypto_triband.h](./trivault_esp32/crypto_triband.h) | Constant-time X25519, SHA-256, HMAC-SHA256, SHA-256-CTR, ECIES, and PIN/CBR primitives |
| [trivault_esp32/lifi_protocol.h](./trivault_esp32/lifi_protocol.h) | 8-bit optical SAS PWM decoder state machine with 170 ms guard band |
| [trivault_esp32/web_ui.h](./trivault_esp32/web_ui.h) | Embedded offline web portals (User, Admin, Tracker) with Pure-JS X25519 & SHA-256 |
| [simulator/index.html](./simulator/index.html) | Browser-based hardware-in-the-loop protocol simulator |
| [proverif/trivault_protocol.pv](./proverif/trivault_protocol.pv) | Symbolic ProVerif model for document secrecy under flash dump and injective authentication |
| [tests/host_test.cpp](./tests/host_test.cpp) | Host-side test vectors for the crypto module and Li-Fi decoder |
| [tests/crosscheck_js.js](./tests/crosscheck_js.js) | Cross-checks the browser client crypto against the firmware |

## Quick Build & Flash

Install the ESP32 Arduino core and MFRC522 library, then compile and upload using Arduino CLI:

```powershell
arduino-cli core install esp32:esp32
arduino-cli lib install "MFRC522"
arduino-cli compile --fqbn esp32:esp32:esp32 .\trivault_esp32
arduino-cli upload -p COM5 --fqbn esp32:esp32:esp32 .\trivault_esp32
```

Connect to Wi-Fi network **TriVault-Node01** and open:
- User Portal: http://192.168.4.1/
- Admin Console (default PIN 1234): http://192.168.4.1/admin
- Live Traffic Mirror & Audit Tracker: http://192.168.4.1/tracker
