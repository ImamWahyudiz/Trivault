# External Academic Peer Review Report — TriVault

**Reviewed Artifacts:**
- Literature Review & Preliminary Novelty Draft: [`literature-review/DRAFT_REVIEW.md`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/literature-review/DRAFT_REVIEW.md)
- System Documentation: [`README.md`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/README.md), [`PANDUAN_RAKIT_DAN_DEMO.md`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/PANDUAN_RAKIT_DAN_DEMO.md)
- Firmware & Client Implementation: [`crypto_triband.h`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/crypto_triband.h), [`lifi_protocol.h`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/lifi_protocol.h), [`trivault_esp32.ino`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/trivault_esp32.ino), [`web_ui.h`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/web_ui.h)

**Reviewer Perspective:** TPC / Editorial Board (IEEE Internet of Things Journal, ACM MobiSys, NDSS)  
**Target Hardware Constraint:** 1× ESP32 DevKit V1 + RC522 (MIFARE Classic 1K) + 3-pin LM393 LDR (`DO` only on `GPIO 32`) + Active Buzzer + 3 LEDs + unmodified smartphone browser (zero new hardware)  
**Overall Recommendation:** **Reject in Current Form / Major Revision Required Before Submission**

---

## Executive Verdict

As a semester capstone prototype, TriVault demonstrates commendable end-to-end systems integration on ultra-low-cost COTS hardware. As a publishable security paper targeting IEEE IoT-J, ACM MobiSys/WiSec, or NDSS, however, **both the current implementation and the novelty framing in `DRAFT_REVIEW.md` fail under adversarial scrutiny**:

1. **The headline security guarantee collapses deterministically (`P = 1.0`, not `2^-8`).** Because `computeOpticalSas8` lacks a commit-before-reveal step and the ESP32 exposes `uid` + `pkServer` before optical verification (`trivault_esp32.ino:478-510`), an active Wi-Fi MitM can brute-force a colliding `pkServer'` in **~256 local trials (estimated <150 ms on a laptop CPU)** and force the victim's phone to flash the *exact* 8-bit SAS expected by the ESP32.
2. **The browser cryptography is bootstrapped over an unauthenticated open Wi-Fi HTTP channel (`AP_PASS = ""`),** creating an unaddressed HTTP JS-injection / Evil-Twin trust paradox (`trivault_esp32.ino:44, 471`).
3. **The "Tri-Band Cryptographic Binding" claim is false in the code:** `K_card` (`sessionCardKey`) is never mixed into `kSession` (`crypto_triband.h:160-167`), MIFARE Sector 1 still uses the factory default key `0xFF..FF` (`trivault_esp32.ino:625`), and `adminPin = "1234"` is transmitted in cleartext HTTP GET queries (`web_ui.h:795-796`) to an endpoint that returns `docBody` in plaintext JSON (`trivault_esp32.ino:547-548`).
4. **Several novelty claims in `DRAFT_REVIEW.md` (§3A) overlap directly with 10–20-year-old prior art** (notably `Kovacevic2015_FlashingDisplays` and `Enlighten Me!` in `Fomichev2018_SDPSurvey`, which `DRAFT_REVIEW.md` omits from its synthesis matrix), while `DRAFT_REVIEW.md`'s own Upgrade 1 (`K_session = HKDF(K_dh || K_card || transcript)`) is **protocol-infeasible as written** because the smartphone never reads `K_card`.

Despite these flaws, the **exact hardware trilemma** TriVault sits on—*(unmodified captive-portal browser) + (broken-CRYPTO1 memory-only RFID) + (1-bit digital CdS LDR)*—harbors two genuinely novel, publishable research directions if redesigned rigorously (Section 4).

---

## 1. Novelty Overclaims & Prior Art Overlap

### 1.1 "Tri-Band Asymmetric Role-Split" (`DRAFT_REVIEW.md` §3A-1)
- **Code vs. Claim Mismatch:** `DRAFT_REVIEW.md` claims TriVault splits cryptographic roles across 3 spectra (`13.56 MHz` RFID, `2.4 GHz` Wi-Fi, Visible Light). In reality, [`crypto_triband.h:160-167`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/crypto_triband.h#L160-L167), [`trivault_esp32.ino:430-431`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/trivault_esp32.ino#L430-L431), and [`web_ui.h:829`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/web_ui.h#L829) show `kSession = SHA-256(kDh || "VAULT")`. Likewise, [`computeOpticalSas8`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/crypto_triband.h#L143-L158) hashes `(kDh || pkClient || pkServer || uid)`—**omitting `sessionCardKey` (`K_card`)**. Channel 1 (`Block 4`) is merely a *local ESP32 state-machine gate* before `MODE_WAIT_DH`, not a cryptographically bound key-agreement factor.
- **Direct Prior Art Overlap on Screen-to-Photodiode OOB:** `DRAFT_REVIEW.md` §3A-1 contrasts TriVault only against `Jayaweera2025_HybridNFCVLC` and `Javaid2026_NFCOOB_PQ`, ignoring that **smartphone-screen brightness modulation → simple photodiode on a headless MCU to authenticate an insecure RF channel** was solved a decade ago:
  - `Kovacevic2015_FlashingDisplays` (listed in §1B #5, omitted from §2!) specifically flashes a smartphone screen to a cheap photodiode on constrained RF nodes and hardens it with integrity codes against screen-eavesdropping.
  - Gauger et al.'s *"Enlighten Me!"* and Roman & Lopez's *"KeyLED"* (both detailed in `Fomichev2018_SDPSurvey`, extracted lines 1315–1351) already use screen-to-sensor OOK/Manchester optical links on constrained MCUs.
  - `U2Fi2019` (extracted lines 176–186) explicitly notes smartphone-screen-to-photodiode VLC provisioning as pre-existing commercial/academic practice.
  - `Latvala2019_EvalOOB` already hybridized `13.56 MHz` MIFARE/NFC + visual optical OOB + Wi-Fi/EAP-NOOB.
  - `DeVincenzi2025_CARBUROS` already binds an RF channel + LoS optical challenge + short-lived identifier (`squawk`) + timeout desync recovery.
- **"Air-Gapped" & "Zero-Trust" Terminology Overclaims:** [`README.md:3`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/README.md#L3) and [`web_ui.h:254`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/web_ui.h#L254) label the system *"air-gapped"*. An active, unencrypted 2.4 GHz Wi-Fi SoftAP (`AP_PASS = ""` at [`trivault_esp32.ino:44`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/trivault_esp32.ino#L44)) reachable from tens of meters away is **offline/standalone**, not air-gapped. Similarly, `ZeroTrustIoT2026` (Bobelin, lines 111–119) states NIST ZTA requires *every* flow to be authenticated and encrypted by endpoints with no implicit trust—violated by TriVault's open SoftAP, unauthenticated `/api/state` polling, cleartext `pin=1234`, and factory-default MIFARE key `0xFF..FF`.

### 1.2 "Dual-Slot Rolling Key on Passive Memory-Only MIFARE Classic" (`DRAFT_REVIEW.md` §3A-2)
- Maintaining `(activeKey, pendingKey)` / `(old, new)` states on the verifier to survive mid-update tear-offs is standard RFID engineering (explicitly present as `TIDo/Ko` + `TIDn/Kn` in `Waqas2025` and `L_old/L_new` in `ServerlessRFID2026`).
- Storing an unauthenticated 16-byte nonce in `Block 4` protected by `0xFF..FF` (`trivault_esp32.ino:625`) is **strictly weaker** than `Waqas2025` (PUF) and `ServerlessRFID2026` (on-tag hash + tag anonymity), because:
  1. Any smartphone NFC tool reads/writes `Block 4` in `< 10 ms` without breaking CRYPTO1; and
  2. TriVault uses **static cleartext 4-byte `UID` lookup** (`findCardByUid` at [`trivault_esp32.ino:364`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/trivault_esp32.ino#L364)), sacrificing the tag untraceability/anonymity that `Waqas2025` and `ServerlessRFID2026` achieve.
- Without a novel **post-compromise containment** or **split-secret** property (Section 4.1), dual-slot storage in NVS is an implementation detail, not standalone novelty.

### 1.3 "Zero-App Captive-Portal Pure-JS Cryptography" (`DRAFT_REVIEW.md` §3A-3)
- Serving pure-JS `BigInt` + SHA-256 in `PROGMEM` is practical engineering to survive HTTP captive mini-browsers (where `window.crypto.subtle` is blocked due to non-HTTPS context and WebAuthn fails on non-Windows mini-browsers per `RiveraDourado2024`).
- However, it is **not yet an academic contribution**: TriVault contains **no compatibility evaluation** across iOS CNA / Android `CaptivePortalLogin` / Windows / macOS mini-browsers (unlike `RiveraDourado2024` Table I), and running security-critical JS over plain HTTP introduces a fatal bootstrap vulnerability (Flaw 2.2 below).

---

## 2. Cryptographic, State-Machine & Physical-Layer Flaws (Code Audit)

Beyond the 5 high-level weaknesses `DRAFT_REVIEW.md` §3B already noted (768-bit Logjam DH, `kSession` omitting `K_card`, no MAC on CTR, 8-bit SAS length, no ProVerif/benchmarks), inspecting the actual source reveals **six deeper, critical vulnerabilities**:

### 2.1 Deterministic 100%-Success MitM (`P = 1.0`, ~100 ms) via Uncommitted 8-Bit SAS
`DRAFT_REVIEW.md` §3B-2/3 treats 8-bit SAS (`1/256`) and missing commit-before-reveal as separate minor flaws. In the actual protocol ([`trivault_esp32.ino:478-510`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/trivault_esp32.ino#L478-L510), [`crypto_triband.h:143-158`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/crypto_triband.h#L143-L158), [`web_ui.h:656-668`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/web_ui.h#L656-L668)), **their interaction completely destroys anti-MitM security with probability 1**:
1. Victim taps legitimate RFID card (`MODE_WAIT_DH`). Phone sends `pkClient_C` ($A$) to `POST /api/dh/init`.
2. Wi-Fi MitM intercepts `pkClient_C`, picks arbitrary `a_M`, and forwards `pkClient_M` ($A'$) to the ESP32.
3. ESP32 computes `sessionKdh_ME`, arms `lifi` with `sas8_E = SHA-256(sessionKdh_ME || pkClient_M || pkServer_E || uid)[0]`, and returns `(pkServer_E, uid)` in plaintext JSON (`trivault_esp32.ino:507-509`). MitM now knows the exact target `sas8_E`.
4. Because the phone **did not commit to a nonce before receiving `pkServer`**, and the ESP32 **did not commit to `pkServer`**, MitM simply iterates an expected ~256 candidate exponents $x_i$ on a laptop (estimated ~50–150 ms for 768-bit MODP, or precomputed $g^{x_i} \bmod P$), computing `B' = g^{x_i} mod P` and `K_CM = pkClient_C^{x_i} mod P`, until `SHA-256(K_CM || pkClient_C || B' || uid)[0] == sas8_E`.
5. MitM returns `(B', uid)` to the phone. The phone computes `localSas8 == sas8_E` and **flashes the exact SAS expected by the ESP32**!
6. ESP32 unlocks, encrypts `plainJson` with `sessionKdh_ME`, and exposes `enc.nonce` + `enc.cipher` on `GET /api/state` (`trivault_esp32.ino:535-537`), which the MitM fetches and decrypts.

> **Crucial Corollary for `DRAFT_REVIEW.md` §3C:** Even upgrading to a **16-bit SAS** (`2^-16 = 65,536` trials, `< 5 s` on a laptop/GPU) **remains completely broken** (`Cagalj2006` §III-A Maher attack) unless `PasiniVaudenay2006` / `Vaudenay2005` commit-before-reveal is implemented first. Furthermore, `computeOpticalSas8` (`crypto_triband.h:157`) and `arm()` (`lifi_protocol.h:77`) remap `0x00 -> 0xA5`, doubling the probability of `0xA5` to `1/128`.

### 2.2 Captive-Portal HTTP JS Injection & Evil-Twin Bootstrap Paradox
- `TriVault-Node01` runs with `AP_PASS = ""` (`trivault_esp32.ino:44`), serves `INDEX_HTML` over plain HTTP (`line 471`), and intercepts all DNS (`line 641`) + 302 redirects (`lines 652-655`).
- The smartphone browser executes **every security primitive**—DH keygen, `sha256`, `localSas8`, Li-Fi flashing, and payload decryption (`web_ui.h:484-742, 828-831`)—using JavaScript downloaded over the **unauthenticated open Wi-Fi channel under Dolev-Yao attack**.
- An active Wi-Fi attacker or Evil-Twin AP (`TriVault-Node01`) modifying `GET /` can exfiltrate `a`, `localKdh`, `decoded.body`, or `adminPin` directly from the browser, or hijack the entire UI while the real ESP32 sits idle/times out (`PasiniVaudenay2006` unidirectional SAS provides zero server-to-client authentication without a physical trusted path or authenticated channel).

### 2.3 Factory-Default MIFARE Key (`0xFF..FF`), Silent Write-Failure, & Clone-Lockout Bugs
- **Zero-Effort Block 4 Read/Write (`trivault_esp32.ino:52, 253-272, 625`):** `mifareDefaultKey` is hardcoded to `0xFF 0xFF 0xFF 0xFF 0xFF 0xFF`, and Sector 1's trailer (`Block 7`) is never updated. An attacker does not even need Darkside (`Courtois2009`) or Nested (`Garcia2009`) attacks—any NFC-enabled Android app reads or overwrites `Block 4` instantaneously.
- **Silent EEPROM Write Failure (`trivault_esp32.ino:389-392`):**
  ```cpp
  if (mifareWriteBlock4(nextKey)) {
    stagePendingRollingKey(cards[idx].slot, nextKey);
    savePersistent();
  }
  ```
  If the user lifts the card mid-write (RF tear-off), `mifareWriteBlock4` returns `false`, **yet `pollRfid` still enters `MODE_WAIT_DH` (`line 400`)**. Inside `finalizeUnlockedPayload()` (`line 412`), `commitPendingRollingKey` sees `hasPending == false` (`crypto_triband.h:250`) and **skips key rotation completely**, while `addAudit` (`line 458`) and `web_ui.h:837` falsely claim the card rotated!
- **Pre-Tap Clone Retry / Permanent Victim Lockout (`trivault_esp32.ino:378-392`):** Because `stagePendingRollingKey` persists `pendingKey` to NVS immediately upon RFID tap (`line 391`) *before* Li-Fi succeeds:
  1. An attacker with a pre-tap clone of `activeKey` taps first → ESP32 writes `nextKey` onto the **attacker's clone** and keeps `activeKey` valid! If the attacker intentionally fails Li-Fi, `activeKey` is *not* burned and the attacker now holds both `activeKey` and `pendingKey`, granting unlimited online SAS attempts (`1/256` each) until one succeeds—at which point `commitPendingRollingKey` overwrites `activeKey` and **permanently bricks the legitimate user's card**!
  2. Even worse, `pollRfid` is not blocked during `MODE_WAIT_DH` or `MODE_UNLOCKED` (`line 312` only checks `MODE_WAIT_LIFI`).

### 2.4 Unauthenticated Endpoints, Cleartext `adminPin`, & Zero-Cost Wi-Fi Session Kill-Switch
- **Remote DoS Kill-Switch (`trivault_esp32.ino:473-476`):** `handleRemoteAttempt()` unconditionally calls `triggerAlarm(...)` (`line 192`), which calls `lifi.reset()`, sets `activeCardIdx = -1`, clears `encCipherHex`, and forces `MODE_ALARM_HOLD` for 3.5 s. **Any unauthenticated Wi-Fi client can send `POST /api/remote_attempt` mid-session to abort a legitimate user's active DH or Li-Fi verification.**
- **DH Race Hijack (`trivault_esp32.ino:478-510`):** During `MODE_WAIT_DH`, the first client to hit `POST /api/dh/init` transitions the ESP32 to `MODE_WAIT_LIFI` (`line 501`), locking out the legitimate cardholder's phone.
- **Cleartext Admin PIN & Plaintext Vault Leak (`trivault_esp32.ino:87, 513, 547-564, 570-576`, `web_ui.h:795-796, 919`):**
  - `GET /api/state?pin=1234` transmits the hardcoded 4-digit PIN in the URL query string **every 500 ms** over unencrypted HTTP.
  - Any passive sniffer (or 10,000-guess brute force—`checkAdminPin` has zero rate limiting) captures `pin`, retrieves `docTitle` + `docBody` in plaintext JSON (`line 548`), or provisions a rogue MIFARE card (`/api/admin/provision`).
- **Plaintext Flash Storage & Unzeroed RAM (`trivault_esp32.ino:109-110, 205-223, 670`):** `docBody`, `activeKey`, and `pendingKey` sit unencrypted in NVS Flash (`savePersistent()`), trivially dumped via UART (`esptool`). `sessionCardKey` and `sessionKdh` are global buffers never wiped (`memset`) on abort/timeout/unlock, and `encCipherHex` remains readable on `/api/state` for 45 s (`line 461`).

### 2.5 Mathematical & Implementation Bugs in `crypto_triband.h` and `web_ui.h`
- **Trivial Small-Subgroup / `P - 1` Key Collapse (`crypto_triband.h:275`, `web_ui.h:661-662`):**
  - `esp32DhKeyExchange` checks `A < 2 || A >= P` (`line 275`), **failing to reject `A == P - 1`** (which passes `length() == 192` at `trivault_esp32.ino:486`) and failing to verify the prime-order-$q$ Legendre subgroup ($A^q \equiv 1 \pmod P$). Sending `pkClient = P - 1` forces $S \in \{1, P - 1\}$, collapsing `outKdh` to 2 possible hashes and leaking the LSB of `b`!
  - On the client side (`web_ui.h:661-662`), `res.pkServer` has **zero validation** (`0`, `1`, `P - 1` are all accepted blindly).
- **128-bit Exponent Caps Security at ~64 Bits (`crypto_triband.h:278-280`, `web_ui.h:648-651`):** Even if `DH_PRIME_HEX` were enlarged to 2048/3072 bits, a 128-bit secret exponent gives only $2^{64}$ resistance against Pollard's kangaroo/lambda (`Bernstein2006`).
- **Weak RNG Fallback (`web_ui.h:649-650`):** Falls back to non-cryptographic `Math.random()` if `crypto.getRandomValues` is absent.
- **Unbound KDF & Unescaped Control Chars:** `outKdh = SHA-256(bufS)` (`crypto_triband.h:295-298`) lacks public-key/transcript binding; `jsonEsc` (`trivault_esp32.ino:163-175`) omits ASCII `< 0x20` control characters (e.g., `\t`, `\b`), which breaks client `JSON.parse`.

### 2.6 Physical-Layer, Real-Time Scheduling & Side-Channel Flaws (`lifi_protocol.h`, `trivault_esp32.ino`)
- **Single-Threaded `loop()` vs. HTTP Jitter (`trivault_esp32.ino:662-693`, `web_ui.h:919`):** `lifi.update()` is polled sequentially after `dnsServer.processNextRequest()` and `server.handleClient()`. Worse, `web_ui.h:919` keeps firing `pollState()` every 500 ms *while transmitting Li-Fi*, and `handleRoot()` serves ~32 KB of `PROGMEM` HTML over LwIP TCP. Per `IoTST2023`, ESP32 crypto/RTOS operations block for `95–100 ms`. With `lifi_protocol.h:45-46` defining `bit0MaxMs = 310` and `bit1MinMs = 315` (**only a 5 ms threshold separation**, rejecting just `311–314 ms`), combined with `debounceMs = 18 ms`, 60 Hz display frame quantization (±16.7 ms, `Zhang2015`, `Hu2013`), `setTimeout` jitter (`web_ui.h:714-735`), and asymmetric CdS photoconductive lag (`Elamrawy2025`), pulse widths easily cross `310–315 ms` or fail as `LIFI_ERR_SPOOF`.
- **Acoustic & Optical Bit-Oracle Side Channels (`trivault_esp32.ino:294, 676-677`):**
  1. `playTick()` fires on `LIFI_EVT_SYNC_OK` and every `LIFI_EVT_BIT_READ`, broadcasting the inter-bit intervals (`380 ms` for Bit 0 vs `640 ms` for Bit 1) audibly into the room and signaling an optical attacker the exact instant ESP32 enters `LIFI_IN_GAP`.
  2. `PIN_LED_YEL` (`line 294`) mirrors `!readLdrBright()` in real time—both leaking bit pulses visually across the room and causing **optical self-interference** on the breadboard if the Yellow LED illuminates the adjacent LDR when the phone screen turns black!
- **Fragile Post-SYNC Error Handling & Binary Comparator Spoofing (`lifi_protocol.h:84, 183-227`):**
  - While `LIFI_IN_SYNC` tolerates `maxNoiseGlints = 6`, `LIFI_IN_GAP` and `LIFI_IN_BIT` abort immediately to `LIFI_ERR_SPOOF` on any single out-of-window glitch—making the receiver trivially DoS-able (`MarinGarcia2025` Optical DoS `NRR = 1.41`).
  - Because `PIN_LDR_DO` (`GPIO 32`) reads a binary LM393 comparator (`PANDUAN_RAKIT_DAN_DEMO.md:50`), in a dim room (`currentBright == false`), `arm()` (`lifi_protocol.h:84`) skips `LIFI_WAIT_DARK` altogether, allowing an attacker with a flashlight or laser across the room (`Zhang2015` 143 cm / `Fomichev2018` line 1306) to inject optical frames without touching the sensor. Moreover, smartphone **OLED 240/480 Hz PWM dimming** at sub-100% brightness can cause rapid comparator chattering above `debounceMs = 18 ms`.

---

## 3. Literature Matrix Gaps, Mischaracterizations & Methodological Weaknesses

Reviewing `DRAFT_REVIEW.md` §§1–2 against the extracted texts (`extracted/*.txt`) and metadata reveals several analytical and citation defects that reviewers will flag:

1. **All 18 Paywalled Works (§1B) Are Excluded From the Matrix (§2):** Most fatally, **`Kovacevic2015_FlashingDisplays`**, **`LaurNyberg2006_MA3`**, **`Hu2013_LightSync`**, **`Garcia2009`** (Nested attack), **`Chiu2014`**, and **`Li2018`** (WiSec SmartCfg credential harvesting) are listed in §1B but completely absent from Table 2. Leaving `Kovacevic2015_FlashingDisplays` out of the comparison matrix reads like hiding the closest prior art.
2. **Conflation of TLS 1.3 Handshakes vs. Raw ECDH & Unexplained `IoTST2023` vs. `Gillot2026` Contradiction (`DRAFT_REVIEW.md` line 96):**
   - `IoTST2023` (`0.58 s` Curve25519+RSA vs `1.01 s` P-256+RSA) and `Gillot2026` (`121.8 ms` P-256+RSA vs `874.2 ms` X25519+RSA) benchmark **full TLS 1.3 handshakes** (including TCP/record parsing + RSA/ECDSA signatures), not bare ECDH.
   - Worse, `DRAFT_REVIEW.md` lumps them into one row without explaining why **Curve25519 won by 1.74× in `IoTST2023` (ESP-IDF v4.1 mbedTLS)** while **P-256 won by 7.18× in `Gillot2026` (wolfSSL)**—namely, wolfSSL lacks Xtensa LX6 assembly for X25519 (`379.65 ms` keygen in generic C) while leveraging ESP32's hardware bignum MPI accelerator for P-256!
   - Neither paper benchmarks **pure-JS `BigInt` execution size/speed in `PROGMEM`** (where X25519 Montgomery ladder is ~40 lines of JS vs. complex P-256 Jacobian point math and validation).
3. **Inaccurate Characterization of `RiveraDourado2024` (line 97):** `DRAFT_REVIEW.md` states *"OS captive mini-browsers strip WebAuthn/WebCrypto"*. In fact, `RiveraDourado2024` evaluated **WebAuthn** over HTTPS OpenNDS (not `WebCrypto`, which HTTP disables via Secure Context rules), excluded 2 iOS devices outright, achieved `69.23%` only across the remaining 13 Android users after manual browser redirection, and reported a **`1.93` error rate and `0%` user preference** for hardware tokens in captive portals—an important usability caveat `DRAFT_REVIEW.md` ignores.
4. **Unidirectional OOB Asymmetry Ignored in `PasiniVaudenay2006` & `DeVincenzi2025` Synthesis:** `DRAFT_REVIEW.md` notes in passing that `PasiniVaudenay2006` assumes bidirectional OOB (`line 80`), yet fails to carry that constraint into §3: how does the smartphone authenticate the ESP32 if only Phone→ESP32 has an optical channel? Likewise, the matrix misses `DeVincenzi2025_CARBUROS`'s `chall XOR bitmask` mechanism (masking optical transmissions against passive visual eavesdropping).
5. **Corpus & Survey Dating / Framing Issues:** `ZeroTrustIoT2026` (Bobelin) is cited as a 2026 reference (`line 47`), whereas the actual text (`ZeroTrustIoT2026_Review.txt:37, 536`) is a **C&ESAR 2023** workshop review of early-2023 vendor snapshots. `Fomichev2018` is 2017 in `cluster_a_papers.json` (`2018` print).
6. **Missing Literature Axes:**
   - **OLED PWM dimming & display refresh sync** (`Hu2013_LightSync`, `Wang2015_InFramePlusPlus`) against 1-bit comparators (`LM393`).
   - **Hardware AES/SHA-2 acceleration on ESP32** (`IoTST2023`, `Gillot2026`) vs. custom unauthenticated `SHA-256-CTR`.
   - **MIFARE Classic Nested/Backdoor/Relay/Magic-UID attacks** (`Garcia2009`, Teuwen 2024/1275, Ghost-and-Leech relay) and **Acoustic/LED side channels** on optical receivers.
   - **Biased Matrix Framing:** "Gaps / Limitations vs. TriVault" frames every prior work solely by what it lacks relative to TriVault, without evaluating TriVault against `ServerlessRFID2026`/`Waqas2025`'s anonymity criteria or `RiveraDourado2024`'s WPA3-OWE/HTTPS baseline.

---

## 4. Strongest, Most Publishable & Hardware-Feasible Novelty Roadmap

### Critique of `DRAFT_REVIEW.md` §3C Candidate Upgrades
- **Upgrade 1 (`K_session = HKDF(K_dh || K_card || transcript)`) is broken as written:** The smartphone **never taps the MIFARE card** (`RC522` is wired to the ESP32, and mobile captive mini-browsers lack WebNFC/MIFARE Classic support). Thus the phone **cannot compute `K_card`** unless the ESP32 transmits it over Wi-Fi—which defeats the point if Wi-Fi DH isn't already authenticated!
- **Upgrade 2 (16-bit Manchester SAS)** is necessary, **but insecure without commit-before-reveal** (Flaw 2.1).
- **Upgrade 3 (ProVerif)** is a verification methodology, not a novelty claim unless paired with a genuinely new protocol design.

To achieve publication in **IEEE IoT-J, ACM WiSec, ACM MobiSys Workshop, or MDPI Sensors** using **strictly the existing hardware (`ESP32 DevKit V1 + RC522 + MIFARE Classic 1K + 3-pin LM393 DO + Buzzer + 3 LEDs`)**, pursue the following **two complementary novelty directions** (after fixing the baseline security bugs in Section 2):

---

### Recommended Direction 1 (Protocol & Security — Target: *IEEE IoT-J / ACM WiSec*)
**Title Concept:** *Post-Compromise Contained Tri-Band Zero-Trust Access for Legacy Broken-Crypto RFID (`MIFARE Classic`) and Unidirectional Optical OOB*

#### Core Scientific Novelty (Not Solved in the 45-Paper Corpus)
Unlike `Waqas2025` (custom PUF) and `ServerlessRFID2026` (on-tag SHA), millions of legacy deployments use passive memory-only MIFARE Classic cards whose CRYPTO1 falls in `< 1 s` (`Courtois2009`, `Garcia2009`). Conversely, `Kovacevic2015_FlashingDisplays` and `PasiniVaudenay2006` do not couple a **revocable stateful physical token with split-secret at-rest encryption** to a **unidirectional optical SAS**.

#### Hardware-Feasible Technical Architecture (Software-Only Changes)
1. **Split-Secret Storage-at-Rest + Diversified Multi-Block Rolling State (MIFARE Classic Blocks 4, 5, 6, 7):**
   - Stop using `0xFF..FF`: diversify Sector 1 `Key A` per card (`trunc48(HMAC-SHA256(K_master, UID || "MFKEY"))`) in Block 7.
   - Instead of storing `docBody` in plaintext ESP32 NVS Flash (`trivault_esp32.ino:208`) and pretending `K_card` enters `kSession`, **encrypt `docBody` at rest in ESP32 NVS using a 2-of-2 share split between ESP32 NVS and MIFARE Blocks 5–6 (`K_data = K_esp ^ K_tag_static` or wrapped per-card key, with Block 4 holding the rolling token)**. Now, dumping ESP32 Flash alone cannot decrypt the vault without the physical card!
   - Fix tear-off desync & pre-tap clone lockout: fail closed if `mifareWriteBlock4` fails (`line 389`), enforce a **3-attempt per-card optical-failure quarantine** (capping online SAS guessing to $3 \times 2^{-16}$), and gate Wi-Fi SoftAP / `handleDhInit` strictly inside the card-activated window (killing `handleRemoteAttempt()` remote DoS and `Javaid2026` RF exposure).
2. **Unidirectional Pasini-Vaudenay Commit-Before-Reveal `X25519` + Hardware-Accelerated AEAD:**
   - Replace broken 768-bit DH with **X25519** (~35–50 lines of constant-time Montgomery ladder in pure-JS `BigInt` inside `web_ui.h`, avoiding complex P-256 Jacobian validation bugs in JS while running `< 0.5–0.8 s` on ESP32; validate all peer public keys for non-zero/low-order points).
   - Run the **3-move Commit-Before-Reveal protocol** (`PasiniVaudenay2006` Fig. 4 adapted for unidirectional Phone→LDR):
     - Phone → ESP32 (Wi-Fi): `(pkClient, c = SHA-256("CMT" || pkClient || r_C))` *(256-bit commitment before seeing `pkServer`)*.
     - ESP32 → Phone (Wi-Fi): `(pkServer, R_S, sessNonce)` *(16–20-bit random `R_S`)*.
     - Phone → ESP32 (Wi-Fi): `r_C` (opening) + Phone → ESP32 (**Optical**): `SAS_16 = R_S XOR trunc_16(SHA-256(r_C || pkClient || pkServer || sessNonce))`.
   - Encrypt vault payload using **ESP32 hardware AES-128-GCM** (`mbedtls_gcm` + compact pure-JS AES-GCM or `SHA-256-CTR + HMAC-SHA256` Encrypt-then-MAC in `web_ui.h`) using `K_session = HKDF-SHA256(X25519_shared, "VAULT" || transcriptHash)`, authenticating `docBody` and `TV-XXXX-XXXX` against bit-flipping.
   - **Honest Threat-Model Scoping (Crucial for NDSS/WiSec):** Pair SoftAP with **WPA2-PSK** (or explicitly state that unencrypted HTTP captive-portal JS bootstrap assumes initial JS integrity while proving security against active Dolev-Yao DH/payload tampering + `Umarell` optical adversaries + post-tap MIFARE cloning, and verify this exact model in **ProVerif** following `DeVincenzi2025_CARBUROS`).

---

### Recommended Direction 2 (Systems & Physical Layer — Target: *ACM MobiSys Workshop / MDPI Sensors*)
**Title Concept:** *Self-Calibrating Differential Optical SAS on Unmodified Smartphone Displays and 1-Bit CdS LDR Comparators (`LM393`)*

#### Core Scientific Novelty (Directly Closes the `Elamrawy2025` + `Hu2013` + `MarinGarcia2025` + `Zhang2015` Gap)
`Elamrawy2025` proved CdS LDRs suffer severe photoconductive lag under fixed thresholds; `Hu2013_LightSync` showed unsynchronized display refresh causes timing jitter; `MarinGarcia2025` flagged Optical DoS (`NRR 1.41`) and Evil Twin (`NRR 1.36`) as top photodiode risks; `U2Fi2019` dismissed screen-to-photodiode VLC as unstable. **No work in the corpus solves reliable, side-channel-free 16-bit cryptographic SAS transmission from arbitrary browser JS (without native app or VSYNC API) to a 1-bit digital `LM393 DO` CdS LDR.**

#### Hardware-Feasible Technical Architecture (Software-Only Changes)
1. **Equal-Duration Differential Manchester / Bi-Phase Encoding (`lifi_protocol.h` + `web_ui.h`):**
   - Replace asymmetric PWM (`180 ms` vs `440 ms`, 5 ms deadband!) with **constant-period Manchester / Bi-Phase-L** (`0 = Dark→Bright`, `1 = Bright→Dark`, or differential transitions) preceded by a **3-edge adaptive calibration preamble** (`SYNC_HI`, `SYNC_LO`, `REF_CELL`).
   - **Three Immediate Gains on Existing Hardware:**
     1. *Neutralizes CdS rise/fall asymmetry lag & 60/120 Hz display drift:* Every bit compares half-cells or measures relative transition ratios calibrated to the preamble, targeting **16-bit SAS** in an estimated `~2.4–3.2 s` (`T_half ≈ 75 ms`, faster than the current 8-bit `~4.5–5.5 s` frame).
     2. *Eliminates the Acoustic & LED Bit-Oracle Side Channels:* Every bit has identical duration $T_b$; disable `playTick()` and `PIN_LED_YEL` real-time mirroring during `MODE_WAIT_LIFI` (`trivault_esp32.ino:294, 677`), eliminating both room eavesdropping and breadboard LED self-interference.
     3. *Enables Resilient Mid-Frame Glitch Rejection:* Tolerate sub-10 ms OLED 240 Hz PWM dropouts inside half-cells via edge-integration in an interrupt handler rather than aborting immediately to `LIFI_ERR_SPOOF`.
2. **Interrupt-Pinned Sampling & Wi-Fi Isolation (`IoTST2023` Architecture):**
   - Move `GPIO 32` sampling from sequential `loop()` polling to a **hardware GPIO `CHANGE` ISR + ring buffer** (timestamps via `esp_timer_get_time()`), and pause `pollState()` in `web_ui.h:919` while `isTransmitting == true`. This isolates optical decoding from LwIP TCP/HTTP stalls (`95–100 ms` blocks in `IoTST2023`).
3. **Rigorous Hardware Evaluation Matrix (Using Only Existing Components + Smartphone/Lux Meter App or Cardboard Shroud):**
   - Measure **BER / Frame-Decode Success Rate** across: (a) LCD vs. OLED screens (at 100%, 75%, 50% brightness to expose OLED PWM dimming), (b) ambient illuminance (`50 lx` dark room vs. `500 lx` office vs. `> 2000 lx` daylight/flashlight), (c) distance (`0.5–10 cm`) & off-axis angle (`0°–60°` comparing bare LDR vs. simple paper/heat-shrink optical shroud, testing against `Zhang2015`'s `143 cm` leakage baseline), and (d) concurrent Wi-Fi HTTP flood (`IoTST2023` isolation test).

---

### Prioritized Execution Roadmap
1. **Phase 1 (Immediate Security Triage — Mandatory Before Any Demo/Paper):** Eliminate deterministic MitM (commit-before-reveal), upgrade 768-bit DH → X25519 (with `0`/`1`/`P-1`/low-order checks) + Encrypt-then-MAC (`HMAC-SHA256`), diversify MIFARE Block 7 keys, fix `handleRemoteAttempt()` DoS & `/api/state` PIN/plaintext leaks, fail closed on Block 4 write errors, and mute `playTick()`/`PIN_LED_YEL` during Li-Fi.
2. **Phase 2 (Pick Primary Contribution Track):** Build **Direction 1** (ProVerif model + split-secret at-rest encryption + 3-attempt clone quarantine + WPA2/HTTP-scoped threat model) as the security spine, and integrate **Direction 2** (ISR-driven Differential Manchester 16-bit SAS) as the PHY/systems spine. Combining clean Protocol+ProVerif (Direction 1) with Empirical Differential-Manchester LDR Characterization (Direction 2) gives a complete, tight **IEEE IoT-J** or **ACM WiSec** submission on the existing `~$5` COTS BOM.
3. **Phase 3 (Literature Matrix Revision):** Integrate `Kovacevic2015_FlashingDisplays`, `LaurNyberg2006_MA3`, `Hu2013_LightSync`, `Garcia2009`, and `Li2018` into `DRAFT_REVIEW.md` §2; separate TLS vs. raw ECDH metrics (`IoTST2023` vs. `Gillot2026`); correct `RiveraDourado2024` (WebAuthn vs. WebCrypto) and `ZeroTrustIoT2026` (2023 date); and add a symmetric capability-comparison column covering anonymity, formal proof, and captive-portal bootstrap integrity.
