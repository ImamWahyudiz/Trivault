# Draft Literature Review Matrix & Preliminary Novelty Analysis — TriVault

**Target System:** TriVault (*Tri-Band Physical-Layer Zero-Trust Data Vault*)  
**Hardware:** 1× ESP32 DevKit V1 (Xtensa LX6) + RFID RC522 (MIFARE Classic 1K) + 3-pin LDR (LM393) + Buzzer + 3 LEDs  
**Current Implementation ([`trivault_esp32/`](../trivault_esp32/)):**
- **Channel 1 (RFID 13.56 MHz):** MIFARE Classic 1K EEPROM Block 4 128-bit **Single-Tap Dual-Slot Rolling Key** (`activeKey` + `pendingKey` in ESP32 NVS `Preferences`, `< 30 ms` write).
- **Channel 2 (Wi-Fi 2.4 GHz SoftAP):** 768-bit MODP Diffie-Hellman (RFC 2409 Oakley Group 1, 128-bit private exponent, `mbedtls_mpi` on ESP32 + pure-JS `BigInt` in `PROGMEM` captive-portal UI) + unauthenticated `SHA-256-CTR` payload encryption (`kSession = SHA-256(kDh || "VAULT")`).
- **Channel 3 (Li-Fi / VLC Optical OOB):** Smartphone screen PWM (`PRE_DARK 450 ms`, `SYNC 660 ms`, `GAP 200 ms`, `Bit 0: 180 ms`, `Bit 1: 440 ms`) to LM393 LDR (`GPIO 32`, `18 ms` debounce) transmitting **8-bit Optical SAS** (`SHA-256(kDh || pkClient || pkServer || uid)[0]`, `0x00 -> 0xA5`).

---

## 1. Corpus Summary (45 Papers Total)

- **Open-Access PDFs Downloaded & Verified via `pixy doc pdf-info` + `pixy doc pdf-extract`:** **27 PDFs** (15 Cluster A: Optical OOB / Multi-Band / SAS; 12 Cluster B: RFID Anti-Clone / Crypto / ESP32 / Captive Portal). **0 scanned pages** across all 27 PDFs (424 total pages extracted cleanly to `extracted/*.txt`).
- **Paywalled Papers Cataloged (Metadata + DOI + URL):** **18 papers** (9 Cluster A, 9 Cluster B) across IEEE Xplore, ACM DL, Springer LNCS, Elsevier, and Wiley. *(Note: IACR ePrint 2024/1275 by Teuwen on FM11RF08S static-encrypted-nonce & backdoor is also noted as a relevant 2024 MIFARE Classic reference, blocked by automated HTTP 403 WAF).*

### 1A. Downloaded Open-Access PDFs (27)

| # | ID | Authors & Year | Venue / Source | Pages | Local PDF |
|---:|---|---|---|---:|---|
| 1 | `Vaudenay2005_SAS` | Vaudenay (2005) | CRYPTO / LNCS (EPFL OA) | 18 | `pdfs/Vaudenay2005_SAS_InsecureChannels.pdf` |
| 2 | `PasiniVaudenay2006_SAS_AKE` | Pasini & Vaudenay (2006) | PKC / LNCS (EPFL OA) | 15 | `pdfs/PasiniVaudenay2006_SAS_AKE.pdf` |
| 3 | `Cagalj2006_KeyAgreementP2P` | Čagalj, Čapkun, Hubaux (2006) | Proc. IEEE (EPFL OA) | 12 | `pdfs/Cagalj2006_KeyAgreementP2PWireless.pdf` |
| 4 | `Zhang2015_SBVLC` | Zhang et al. (2015) | IEEE TMC (Lancaster OA) | 14 | `pdfs/Zhang2015_SBVLC_TMC.pdf` |
| 5 | `Liu2018_RetroVLC` | Liu et al. (2018) | arXiv:1801.09812 | 15 | `pdfs/arXiv2018_LowPowerDuplexVLC.pdf` |
| 6 | `Fomichev2018_SDPSurvey` | Fomichev et al. (2018) | IEEE COMST / arXiv:1709.02690 | 34 | `pdfs/Fomichev2018_SurveySecureDevicePairing.pdf` |
| 7 | `Latvala2019_EvalOOB` | Latvala, Sethi, Aura (2019) | SN Computer Science (OA) | 17 | `pdfs/SNCS2019_EvalOOBChannelsIoT.pdf` |
| 8 | `Wang2022_CamShield` | Wang et al. (2022) | USENIX Security '22 | 19 | `pdfs/Wang2022_CamShield_USENIX.pdf` |
| 9 | `Hasan2024_IoTKASurvey` | Hasan et al. (2024) | IEEE Access (OA) | 25 | `pdfs/IEEEAccess2024_IoTKeyAgreementSurvey.pdf` |
| 10 | `Vela2025_CRIS_VLC_PLA` | Vela, Vela, Tomasin (2025) | IEEE PIMRC / arXiv:2504.13666 | 6 | `pdfs/arXiv2025_VLC_PhysicalLayerAuth.pdf` |
| 11 | `Jayaweera2025_HybridNFCVLC` | Jayaweera et al. (2025) | MDPI Network (OA) | 15 | `pdfs/HybridNFCVLC2025_Network.pdf` |
| 12 | `MarinGarcia2025_VLCvsOCC` | Marin-Garcia et al. (2025) | MDPI Photonics (OA) | 21 | `pdfs/VLC_OCC_Security2025_Photonics.pdf` |
| 13 | `Elamrawy2025_VLCPhotodetectors` | Elamrawy et al. (2025) | Nature Scientific Reports (OA) | 11 | `pdfs/Elamrawy2025_VLC_Photodetectors_LDR.pdf` |
| 14 | `DeVincenzi2025_CARBUROS` | De Vincenzi et al. (2025) | IEEE Access (OA) | 22 | `pdfs/DeVincenzi2025_CARBUROS_IEEEAccess.pdf` |
| 15 | `Javaid2026_NFCOOB_PQ` | Javaid et al. (2026) | IEEE HealthCom / arXiv:2610.07870 | 6 | `pdfs/arXiv2026_NFC_OOB_Pairing.pdf` |
| 16 | `deKoningGans2008` | de Koning Gans et al. (2008) | CARDIS / arXiv:0803.2285 | 15 | `pdfs/deKoningGans2008_PracticalAttackMIFARE.pdf` |
| 17 | `Courtois2009` | Courtois (2009) | SECRYPT (SciTePress OA) | 8 | `pdfs/Courtois2009_DarkSideMIFARE.pdf` |
| 18 | `RAFI2022` | Kumar et al. (2022) | MDPI Sensors (OA) | 16 | `pdfs/RAFI2022_RobustRFIDFramework.pdf` |
| 19 | `Waqas2025` | Muhammad et al. (2025) | IEEE IoT-J (AAM OA) | 13 | `pdfs/Waqas2025_DesyncResistantRFID.pdf` |
| 20 | `ServerlessRFID2026` | Wei et al. (2026) | MDPI Electronics (OA) | 20 | `pdfs/ServerlessRFID2026_AuthenticationProtocol.pdf` |
| 21 | `Adrian2015` | Adrian et al. (2015) | ACM CCS (OA) | 13 | `pdfs/Adrian2015_LogjamImperfectForwardSecrecy.pdf` |
| 22 | `Bernstein2006` | Bernstein (2006) | PKC (OA) | 22 | `pdfs/Bernstein2006_Curve25519SpeedRecords.pdf` |
| 23 | `IoTST2023` | Salles & Farias (2023) | MDPI Sensors (OA) | 20 | `pdfs/IoTST2023_ESP32TLSBenchmark.pdf` |
| 24 | `Gillot2026` | Gillot et al. (2026) | QSIoT / arXiv:2610.27766 | 8 | `pdfs/Gillot2026_TLS13PQCConstrainedESP32.pdf` |
| 25 | `RiveraDourado2024` | Rivera-Dourado et al. (2024) | MDPI Applied Sciences / arXiv:2402.12864 | 16 | `pdfs/RiveraDourado2024_FIDO2CaptivePortal.pdf` |
| 26 | `U2Fi2019` | Kang (2019) | arXiv:1906.06009 | 6 | `pdfs/U2Fi2019_ProvisioningIoTTokens.pdf` |
| 27 | `ZeroTrustIoT2026` | Bobelin (2023/2026) | C&ESAR / arXiv:2604.06272 | 17 | `pdfs/ZeroTrustIoT2026_Review.pdf` |

### 1B. Paywalled Papers Cataloged (18)

| # | ID | Authors & Year | Venue | DOI / URL |
|---:|---|---|---|---|
| 1 | `McCune2005_SeeingIsBelieving` | McCune, Perrig, Reiter (2005) | IEEE S&P | `10.1109/sp.2005.19` |
| 2 | `LaurNyberg2006_MA3` | Laur & Nyberg (2006) | ICICS / LNCS | `10.1007/11935070_6` |
| 3 | `JareckiSaxena2010_SASKeyReuse` | Jarecki & Saxena (2010) | SCN / LNCS | `10.1007/978-3-642-15317-4_17` |
| 4 | `Hu2013_LightSync` | Hu, Gu, Pu (2013) | ACM MobiCom | `10.1145/2500423.2500437` |
| 5 | `Kovacevic2015_FlashingDisplays` | Kovačević, Perković, Čagalj (2015) | Sec. & Comm. Netw. | `10.1002/sec.1400` |
| 6 | `Wang2015_InFramePlusPlus` | Wang et al. (2015) | ACM MobiSys | `10.1145/2742647.2742652` |
| 7 | `Nguyen2015_ScreenToCameraOCC` | Nguyen, Le, Jang (2015) | IEEE ICOIN | `10.1109/icoin.2015.7057916` |
| 8 | `Sasi2024_Lumina` | Sasi et al. (2024) | IEEE ICDICI | `10.1109/icdici62993.2024.10810936` |
| 9 | `Arokiaraj2025_LiFiBlockchain` | Arokiaraj et al. (2025) | IEEE ICSSS | `10.1109/icsss66939.2025.11346151` |
| 10 | `Garcia2008` | Garcia et al. (2008) | ESORICS / LNCS | `10.1007/978-3-540-88313-5_7` |
| 11 | `Garcia2009` | Garcia et al. (2009) | IEEE S&P | `10.1109/sp.2009.6` |
| 12 | `Mayes2010` | Mayes & Cid (2010) | Inf. Sec. Tech. Rep. | `10.1016/j.istr.2010.10.009` |
| 13 | `Golic2013` | Golić (2013) | Springer LNCS | `10.1007/978-3-642-36095-4_16` |
| 14 | `Chiu2014` | Chiu et al. (2014) | Springer LNCS | `10.1007/978-3-319-12087-4_10` |
| 15 | `Li2018` | Li et al. (2018) | ACM WiSec | `10.1145/3212480.3212496` |
| 16 | `Liu2025` | Liu et al. (2025) | IEEE ICIVC | `10.1109/icivc66358.2025.11200254` |
| 17 | `Tariq2026` | Tariq et al. (2026) | IEEE TCE | `10.1109/tce.2026.3695891` |
| 18 | `Goyal2026` | Goyal & Gudhka (2026) | IEEE ICNCCom | `10.1109/icnccom69117.2026.11736334` |

---

## 2. Preliminary Literature Review Matrix (Synthesized Key Works + TriVault)

| Work / System | Channels / Bands | Hardware / Platform | Key Exchange & Crypto | OOB / Anti-MitM Mechanism | Anti-Clone / Desync | Key Metrics | Gaps / Limitations vs. TriVault |
|---|---|---|---|---|---|---|---|
| **TriVault (Current)** | 13.56 MHz RFID + 2.4 GHz Wi-Fi SoftAP + Visible Light (screen→LDR) | 1× ESP32 + RC522 + LM393 LDR + MIFARE Classic 1K + browser | 768-bit MODP DH + SHA-256-CTR (unauthenticated) | 8-bit Optical SAS (`SHA-256(kDh\|\|pkC\|\|pkS\|\|uid)[0]`) | Dual-slot `activeKey` / `pendingKey` in Block 4 (`<30 ms`) | ~4.5–5.5 s optical frame; 18 ms debounce | 768-bit DH Logjam-weak; 8-bit SAS (`2^-8`); `kSession` omits `kCard`; no AEAD MAC; no formal proof |
| `Vaudenay2005_SAS` | Broadband + narrowband OOB | Theoretical (Bellare-Rogaway) | Commit-before-reveal + XOR SAS | $k$-bit SAS ($2^{-k}$ one-shot bound) | N/A | $k \ge 15$ (3-shot), $50$ (targeted) | Requires commit-before-reveal; $k=8$ gives $1/256$ MitM odds |
| `PasiniVaudenay2006` | Broadband + bidirectional OOB | Theoretical (ROM / Std Model) | DH + commitment + universal hash | 3-move MCA / 4-move MMA SAS | N/A | $\rho=15$–$49$ bits | Symmetric SAS assumes bidirectional OOB |
| `Cagalj2006` | 802.11 + Visual / UWB / OOK | Theoretical + ARP-spoof PoC | Ephemeral DH + commit/open | DH-SC / DH-DB / DH-IC | N/A | $k=50$; I-codes $0.05$–$0.5$ s | Shows uncommitted hashes fail; needs human compare or UWB |
| `Zhang2015_SBVLC` | Screen-to-camera duplex VLC | Smartphones (AMOLED/LCD) | QR XOR + AES-128 + SHA-1 | Directional visual angle + 3M filter | N/A | $70$ kbps; $d_{\text{save}} \approx 143$ cm | Needs camera+screen both ends; wide-angle leakage (`1.43 m`) |
| `Liu2018_RetroVLC` | 1 MHz VLC down + 0.5 kHz backscatter | ViReader + ViTag (BPW34, MSP430) | None (physical confinement) | Retro-reflective beam + 3-bit filter | Clock recovery | $10$ kbps / $0.5$ kbps; $183.8\ \mu$W | Back-cone sniffing ($\pm 15^\circ$); no crypto |
| `Latvala2019_EvalOOB` | 13.56 MHz NFC + QR + Audio | Laptop + ACR122U + phones | EAP-NOOB (DH + 16B Noob/Hoob) | NFC / QR / Chirp audio | N/A | Audio $15.7$–$88.2$ bps; NFC $3$–$8$ cm | Rogue MIFARE tag on reader hijacks tap (misbinding) |
| `Wang2022_CamShield` | 8-color VLC + QR + Wi-Fi/cloud | Jetson Nano (`$100`) + `$50` LCD | PSK + AES-GCM tile ROI + RS FEC | Physical isolation + Msg LED | N/A | $757$ kbps @ $99.5\%$ decode | `~$150` BOM + camera sink; not ultra-low-cost MCU |
| `Vela2025_CRIS_VLC` | Indoor NLoS multicolor VLC | Simulation (`5x5x3 m`, 960–1500 CRIS) | Challenge-response `L(P)` | Dynamic random $U[0,1]$ per session | N/A | DET $P_{\text{FA}}/P_{\text{MD}} \to 10^{-5}$ | Fixed/4-profile optical patterns fail vs LoS injection |
| `Jayaweera2025` | 13.56 MHz NFC + VLC/LiFi | Survey (PN532 + 80W LiFi, phones) | NFC handshaking + LiFi data | Proximity NFC + LoS LiFi | N/A | $>40$ dB SNR; $>90.7\%$ detect | No unified standard; ambient light & handover gaps |
| `MarinGarcia2025` | Photodiode VLC vs Camera OCC | Risk Matrix (ISO/IEC 27005) | PSK / physical-layer | Risk Rank (NRR) evaluation | N/A | DoS NRR $1.41$; Evil Twin $1.36$ | Photodiode/LDR highly exposed to Optical DoS & Evil Twin |
| `Elamrawy2025` | Indoor OOK VLC (White LED) | Arduino Uno + BPW34 / Solar / **CdS LDR** | Unencrypted OOK | None | N/A | BPW34 $9.15$–$16.3$ m @ $1$ kbps; **LDR slowest** | CdS LDR photoconductive lag caps bit rate vs BPW34 |
| `DeVincenzi2025` | Remote TLS + Optical LoS | ProVerif + Jetson Orin testbed | 8-msg MFA + XOR mask + signed token | Optical challenge + `Umarell` model | $2$–$3$ s timeout | ProVerif $60$–$70$ ms; $96.6\%$ CNN | Symbolic ProVerif model; high-end V2X hardware |
| `Javaid2026` | 13.56 MHz NFC + 2.4 GHz BLE | **ESP32-S3** + **NXP PN532** + Android | Kyber-512/768/1024 + SABER over NFC | BLE gated behind NFC PQC KEM | N/A | $11.4$–$20.7$ s; Encaps $10$–$47$ ms; $<45\%$ DRAM | Passive NFC sniffing `~10 m`; `11-20 s` APDU latency |
| `deKoningGans2008` / `Courtois2009` | 13.56 MHz MIFARE Classic | Proxmark III / TI TRF7960EVM | CRYPTO1 (48-bit LFSR) | None | Broken | `~300` queries (`10s–5m`), FM11RF08 `~16` (`1s`) | Proves MIFARE Classic HW crypto is broken |
| `Waqas2025` | Wireless RFID | RPi 5 simulation + AVISPA | Ideal/Noisy PUF + Fuzzy Extractor | None (single-band RF) | Dual old/new creds | $1.04$–$1.06$ ms TCO; $11.1$–$13.7$ ms | Needs custom silicon PUF (not COTS MIFARE) |
| `ServerlessRFID2026` | Serverless RFID | Analytical only | 3-round hash `h(x\|\|y)` | None (single-band RF) | `L_old` / `L_new` dual lists | $O(2nL)$ reader storage | Needs hash-capable tag; no prototype or formal proof |
| `Adrian2015` | TLS / IPsec / SSH | Xeon cluster (CADO-NFS) | 512/768/1024-bit MODP DH | N/A | N/A | 768-bit: $36.5$k core-yr precomp, $2$ core-days/log | Directly breaks TriVault's 768-bit Oakley Group 1 DH |
| `IoTST2023` & `Gillot2026` | Wi-Fi TLS 1.3 | **ESP32 (Xtensa LX6 240 MHz)** | Curve25519 / P-256 / ML-KEM-512 | N/A | N/A | mbedTLS Curve25519 `0.58s`; wolfSSL P-256 `121.8ms`, ML-KEM-512 `98.1ms`, C X25519 `874ms` | Shows 1-CPU avoids 48% idle; 95–100 ms crypto blocks |
| `RiveraDourado2024` | Wi-Fi Captive Portal + FIDO2 | OpenNDS + Android/iOS/Win/Mac | WebAuthn + AES-256-CBC + SHA-256 | FIDO2 user presence | N/A | $69.23\%$ completion; $1.93$ errors/user | OS captive mini-browsers strip WebAuthn/WebCrypto |
| `U2Fi2019` | Wi-Fi + SmartCfg + U2F | RPi + Cloud + COTS U2F | ECDSA + TUP button | Physical TUP button | N/A | Qualitative PoC only | Needs cloud + RPi; calls screen-PD VLC unstable |

---

## 3. Preliminary Novelty Assessment

### A. What Is Genuinely Distinctive in TriVault?
1. **Tri-Band Asymmetric Role-Split on a Single COTS ESP32 (`~$5` BOM):** Unlike `HybridNFCVLC2025` (NFC auth → LiFi payload) or `Javaid2026` (NFC-only PQC KEM → BLE), TriVault splits roles across 3 spectra on one MCU: **13.56 MHz RFID** (possession + physical rolling state), **2.4 GHz Wi-Fi SoftAP** (high-throughput key exchange + encrypted payload), and **Visible Light screen→LDR** (directional physical proximity + anti-MitM SAS).
2. **Dual-Slot Rolling Key Adapted to Passive Memory-Only COTS MIFARE Classic:** `Waqas2025` (PUF) and `ServerlessRFID2026` (on-tag hash) require custom or compute-capable tags. TriVault implements `activeKey`/`pendingKey` desync recovery on dumb, COTS MIFARE Classic 1K cards in `< 30 ms`, offloading all state/hashing to the ESP32.
3. **Zero-App Captive-Portal Pure-JS Cryptography:** `RiveraDourado2024` proves OS captive-portal mini-browsers break WebAuthn (and HTTP breaks WebCrypto), causing 69.23% completion. TriVault embeds pure-JS crypto in `PROGMEM` to run inside stripped mini-browsers with zero internet/cloud (`ZeroTrustIoT2026`).

### B. Critical Weaknesses Reviewers Will Attack (From Literature + Code Inspection)
1. **768-bit MODP DH (`crypto_triband.h`) is Broken at Academic Scale:** Per `Adrian2015`, Oakley Group 1 (`768-bit`) falls to ~36,500 core-years precomputation and **~2 core-days per session**. Plus `esp32DhKeyExchange` uses a 128-bit exponent `b`.
2. **Decoupled Session Key & SAS Commitment Flaws (`crypto_triband.h` & `.ino`):**
   - `deriveSessionKey(sessionKdh, kSession)` encrypts the vault payload using **only `kDh`**, completely omitting `sessionCardKey` (`K_card`)! (`K_card` is only used for the display code `TV-XXXX-XXXX`). Thus, if an attacker bypasses or brute-forces the 8-bit SAS (`1/256`), possession of the physical RFID card's `Block 4` secret is not cryptographically required to decrypt the Wi-Fi payload!
   - `computeOpticalSas8` hashes `kDh` *without* a prior commit-before-reveal round (`Vaudenay2005_SAS`, `Cagalj2006`).
   - `sha256CtrXor` has **no MAC / AEAD tag** — vulnerable to bit-flipping/ciphertext malleability.
3. **8-bit Optical SAS (`2^-8 = 1/256`) & CdS LDR Constraints:** `Vaudenay2005` recommends $\ge 15$–$20$ bits; `Elamrawy2025` proves CdS LDRs have severe photoconductive lag; `MarinGarcia2025` flags Optical DoS (`NRR 1.41`) and Evil Twin (`NRR 1.36`) as top VLC risks; `Zhang2015` shows AMOLED leakage up to `143 cm`.
4. **MIFARE Classic CRYPTO1 Is Broken (`deKoningGans2008`, `Courtois2009`):** A proximity attacker can dump `Block 4` in `1 s – 5 min` (`~16–300` queries) without sniffing the ESP32, so `Block 4` only provides **clone-detection/revocation after first use**, not secrecy against pre-tap card reading.
5. **No Formal Verification & No Quantitative Hardware Evaluation:** Unlike `DeVincenzi2025` (ProVerif), `Waqas2025` (AVISPA), or `IoTST2023`/`Gillot2026` (ESP32 latency/energy benchmarks), TriVault currently lacks formal proofs and empirical BER/latency/ambient-lux measurements.

### C. Candidate Novelty Upgrades (Feasible on Existing ESP32 + RC522 + LDR Hardware)
1. **Upgrade 1 — Cryptographic Tri-Band Binding + Modern ECC/AEAD (`X25519` or `ECDH P-256` + `HMAC-SHA256` / `ChaCha20-Poly1305` + Commit-Before-SAS):** Replace 768-bit DH with hardware-accelerated `P-256` (`121.8 ms` per `Gillot2026`) or `X25519` (`IoTST2023` / `Bernstein2006`) in pure-JS + mbedTLS; bind `K_card` directly into `K_session = HKDF(K_dh || K_card || transcript)`; add formal Vaudenay commit-before-reveal; authenticate CTR ciphertext with HMAC-SHA256 (Encrypt-then-MAC).
2. **Upgrade 2 — Adaptive/Manchester-Encoded 16-bit Optical SAS + Physical Shroud:** Double SAS security from $2^{-8}$ to $2^{-16}$ (`1/65,536`) using faster Manchester/differential PWM pulse widths (`~2–3 s` total) calibrated for CdS LDR lag (`Elamrawy2025`), paired with an empirical lux/distance/angle (`Zhang2015`) + Optical DoS (`MarinGarcia2025`) benchmark.
3. **Upgrade 3 — Formal ProVerif Multi-Channel Verification (`DeVincenzi2025` pattern):** Model Wi-Fi as Dolev-Yao, Optical SAS as `Umarell` (proximity-bounded), and MIFARE Classic `Block 4` as a revocable dual-slot stateful token to formally prove secrecy, mutual authentication, and desync-resistance.
