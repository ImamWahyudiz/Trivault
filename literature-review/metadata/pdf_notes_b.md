# Cluster B Literature Reading Notes (`pdf_notes_b`)

All 12 open-access PDFs in Cluster B were verified with `pixy doc pdf-info` (0 scanned pages across all 12 files; 100% native extractable text) and extracted to `literature-review/extracted/<basename>.txt`.

## Extraction Summary

| ID | PDF Filename | Pages | Scanned | Key Focus |
| :--- | :--- | :---: | :---: | :--- |
| `deKoningGans2008` | `deKoningGans2008_PracticalAttackMIFARE.pdf` | 15 | 0 | MIFARE Classic Crypto1 keystream recovery & malleability |
| `Courtois2009` | `Courtois2009_DarkSideMIFARE.pdf` | 8 | 0 | MIFARE Classic card-only Darkside key-recovery attack |
| `RAFI2022` | `RAFI2022_RobustRFIDFramework.pdf` | 16 | 0 | Symmetric/hash IoT-RFID AKA in Random Oracle Model |
| `Waqas2025` | `Waqas2025_DesyncResistantRFID.pdf` | 13 | 0 | PUF + fuzzy-extractor dual-credential anti-desync RFID |
| `ServerlessRFID2026` | `ServerlessRFID2026_AuthenticationProtocol.pdf` | 20 | 0 | 3-round serverless dual-key RFID authentication |
| `Adrian2015` | `Adrian2015_LogjamImperfectForwardSecrecy.pdf` | 13 | 0 | Logjam & NFS cryptanalysis of 512/768/1024-bit MODP DH |
| `Bernstein2006` | `Bernstein2006_Curve25519SpeedRecords.pdf` | 22 | 0 | Curve25519 constant-time 128-bit ECDH design & speed |
| `IoTST2023` | `IoTST2023_ESP32TLSBenchmark.pdf` | 20 | 0 | ESP32 FreeRTOS scheduler-trace TLS 1.3 benchmarks |
| `Gillot2026` | `Gillot2026_TLS13PQCConstrainedESP32.pdf` | 8 | 0 | ESP32/Pico W 36-suite PQC & X25519 TLS 1.3 benchmarks |
| `RiveraDourado2024` | `RiveraDourado2024_FIDO2CaptivePortal.pdf` | 16 | 0 | FIDO2CAP captive-portal protocol & OS/UX evaluation |
| `U2Fi2019` | `U2Fi2019_ProvisioningIoTTokens.pdf` | 6 | 0 | U2F hardware-token IoT provisioning + SmartCfg |
| `ZeroTrustIoT2026` | `ZeroTrustIoT2026_Review.pdf` | 17 | 0 | Industrial NIST Zero Trust IoT survey (17 vendors) |

---

## Per-Paper Notes

### 1. `deKoningGans2008` — A Practical Attack on the MIFARE Classic
- **Channels / Bands**: `13.56 MHz` RFID / ISO 14443-A contactless smart card (MIFARE Classic).
- **Hardware / Platform**: MIFARE Classic cards (320B, 1KB, 4KB); Proxmark III (FPGA + MCU) with custom ISO 14443-A firmware.
- **Crypto / OOB Mechanism**: Proprietary CRYPTO1 bitwise stream cipher (48-bit Sector Key A/B, 32-bit LFSR PRNG three-pass auth). Exploits stateless LFSR PRNG predictability and stream-cipher XOR malleability + shared keystream bits on encrypted parity bits.
- **Threat Model & Attacks Mitigated**: Adversary with Proxmark III + card access + one eavesdropped genuine trace recovers keystream without the 48-bit key, replays auth, reads all Sector 0 blocks via predictable MFR1 bytes, and reads/modifies blocks in sectors with one known block. Recommends backoffice AES encryption of tag payloads, fraud detection, and migration to open-design cards.
- **Key Experimental Metrics**: 600,000 nonces/h queried (repeat ≥ 4×/h; LFSR shifts every `9.44 µs`, theoretical repeat `0.618 s`; `1 ETU = 1.18 µs`); fixed power-up timing reduces nonces to 10 values; online brute force takes `5 ms/attempt` (~44,627 years); cited ~$17,000 hardware offline brute force ~1 h; keystream recovery in minutes; sample trace recovers 198 keystream bits.
- **Limitations / Gaps**: Requires at least one eavesdropped genuine reader-card trace; cannot directly extract the 48-bit sector key (leaves 4 bytes `[AC, U]` unrevealed in higher sectors unless shifted by value-block commands).
- **Comparison to TriVault**: Proves CRYPTO1 provides zero confidentiality or integrity against RF sniffers, directly motivating TriVault's application-layer 128-bit rolling key in `Block 4` combined with Wi-Fi DH and 8-bit Li-Fi SAS.

### 2. `Courtois2009` — The Dark Side of Security by Obscurity
- **Channels / Bands**: `13.56 MHz` RFID / ISO 14443-A contactless smart card (MIFARE Classic).
- **Hardware / Platform**: MIFARE Classic 1K cards (genuine NXP and unlicensed clones e.g. Fudan FM11RF08 / Kiev transit); TI TRF7960EVM reader with modified UCL firmware; laptop.
- **Crypto / OOB Mechanism**: Card-only "Darkside" algebraic/differential key-recovery attack on CRYPTO1 48-bit LFSR using timing-controlled `nT`, 4-bit encrypted NACK (`0x5`) parity oracle (`1/256` genuine, `1` on weak clones), low `ks1` dependence on `c3` (`0.75`), and nested authentication.
- **Threat Model & Attacks Mitigated**: Card-only proximity attacker (no genuine reader trace needed) recovers 48-bit sector keys to clone cards. Recommends physical RF shielding (foil/wallets) and Common Criteria (ISO 15408) openness.
- **Key Experimental Metrics**: `~300` queries average with zero precomputation; `~5 min` at 1 tx/s (`~10 s` with faster hardware); `~2^22` laptop computation (few seconds); weak clone cards (e.g., FM11RF08) require `~16` queries and `~1 s` to clone (vs `2^31 s` ≈ 93 years online brute force).
- **Limitations / Gaps**: Needs precise timing control and brief proximity; proposed defense is physical RF shielding rather than protocol remediation.
- **Comparison to TriVault**: Proves proximity attackers can extract MIFARE Classic sector keys and read `Block 4` without sniffing a TriVault reader. TriVault's per-tap rolling-key rotation revokes clones post-tap, while Wi-Fi DH + Li-Fi SAS defend against pre-commit clone reuse.

### 3. `RAFI2022` — Robust Authentication Framework for IoT-Based RFID Infrastructure
- **Channels / Bands**: Wireless RFID channel (Tag ↔ Reader ↔ Backend Server).
- **Hardware / Platform**: Theoretical/analytical evaluation using published Ubuntu 2.20 GHz Pentium CPU / 2048 MB RAM primitive timings (no RFID/MCU testbed).
- **Crypto / OOB Mechanism**: Static pre-shared credentials `{S1, S2, SNi}`, XOR-masked nonces (`r, r2`), timestamps `T1..T8` (`4T` bound), symmetric encryption `EK1`, and session key `SK = h(IDS||IDTi||r||r2||SNi||S1||S2||T5)`; Random Oracle Model proof (Theorem 1).
- **Threat Model & Attacks Mitigated**: DY/CK wireless adversary (eavesdropping, replay, MitM, impersonation, insider, stolen verifier, parallel session, desync/DoS). Explicitly notes (§4.1.6) lack of forward secrecy because shared secrets are never rotated.
- **Key Experimental Metrics**: Tag `2*Th + TE/D`, Server `2*Th + TE/D`, Total `4*Th + 2*TE/D ≈ 0.0184 ms` (`Th = 0.0023 ms`, `TE/D = 0.0046 ms`); Communication: `832 bits` across 4 messages (64-bit ID/nonce/timestamp, 160-bit hash, 256-bit AES).
- **Limitations / Gaps**: Requires continuous online backend server and tag clock synchronization; lacks true forward secrecy; desktop CPU timing assumptions.
- **Comparison to TriVault**: Unlike RAFI's backend + synchronized-clock model, TriVault runs air-gapped on one ESP32, needs no tag clock, rotates `Block 4` secrets per tap, and provides forward secrecy via ephemeral DH.

### 4. `Waqas2025` — Desynchronization-Resistant Anonymous Authentication Protocol for RFID Systems Utilizing PUFs
- **Channels / Bands**: Wireless RFID channel (Reader ↔ PUF Tag; offline backend server for setup only).
- **Hardware / Platform**: Python 3.9.13 simulation (`hashlib`, `pypuf` ArbiterPUF, `cryptography` AES) on Raspberry Pi 5 (4 GB RAM, Linux 6.12); AVISPA (OFMC & CL-AtSe).
- **Crypto / OOB Mechanism**: Ideal PUF & Noisy PUF (Fuzzy Extractor `Gen`/`Rep`) AKA: dynamic `TIDj` and challenge `Cj` (+ helper data `HDj`); reader maintains dual credentials — old `(TIDo_j, RSo_j/Ko_j)` and new `(TIDn_j, RSn_j/Kn_j)` — updating after `AM3`, tag updates after `AM6`.
- **Threat Model & Attacks Mitigated**: DY & CK models + physical tag capture/tampering: mitigates eavesdropping, replay, MitM, impersonation, tracking, desynchronization, physical cloning (PUF), and gives perfect forward secrecy.
- **Key Experimental Metrics**: RPi 5 baselines: `Th ≈ 0.0045 ms`, `Tp ≈ 0.5002 ms`, `Tf = 0.0102 ms`, `Ts = 0.2102 ms`. Ideal PUF: tag `1.0229 ms`, reader `0.0180 ms`, total TCO `1.0409 ms`, full runtime `11.1027 ms`, comm `512/1024 bits` (tag/total), storage `256 / 768n bits`. Noisy PUF: tag `1.0433 ms`, reader `0.0180 ms`, total TCO `1.0613 ms`, full runtime `13.6533 ms`, comm `640/1280 bits`, storage `400 / 1168n bits` (`HamD ≤ 8`, 144-bit `HD`).
- **Limitations / Gaps**: Needs custom silicon PUF hardware on tags (not COTS MIFARE Classic); simulated on RPi 5 rather than physical ASIC/FPGA tags or ESP32.
- **Comparison to TriVault**: Validates TriVault's exact dual-slot state pattern (`activeKey`/`pendingKey` vs old/new credentials) for mid-session drop recovery, while contrasting custom PUF silicon against TriVault's COTS MIFARE Classic + tri-band cross-verification.

### 5. `ServerlessRFID2026` — A New Authentication Protocol for Serverless RFID in IoT
- **Channels / Bands**: Wireless RFID channel (portable Reader `Ri` ↔ Tag `Tj`; serverless).
- **Hardware / Platform**: Analytical protocol design (no physical prototype or runtime measurements).
- **Crypto / OOB Mechanism**: 3-round hash-based mutual authentication (`f(x,y) = h(x||y)`), random nonces `(nj, ni)`, dynamic secret rotation (`t_new_j -> t_new+1_j`), and dual-key synchronization (`t_new/t_old` on tag; `L_new/L_old` access lists on portable reader).
- **Threat Model & Attacks Mitigated**: Heuristic analysis for eavesdropping, cloning, privacy, tracking, physical compromise (per-tag independent secrets limit blast radius), DoS, desynchronization, and MitM.
- **Key Experimental Metrics**: Analytical only: `3` communication rounds; Tag `2*TH`; Reader `3*TH`; Tag storage `3*L`; Reader storage `2*n*L` (`n` tags, bit length `L`); Backend server required = No.
- **Limitations / Gaps**: Heuristic analysis only (no formal proof or empirical prototype); `O(2nL)` reader storage/search overhead; requires hash-capable tags (incompatible with passive MIFARE Classic).
- **Comparison to TriVault**: Closest conceptual sibling for air-gapped dual-key synchronization without a backend server, whereas TriVault adapts the pattern to memory-only COTS MIFARE Classic cards by keeping all hashing on the ESP32.

### 6. `Adrian2015` — Imperfect Forward Secrecy: How Diffie-Hellman Fails in Practice
- **Channels / Bands**: TLS/HTTPS, IPsec (IKEv1/IKEv2), SSH, Mail TLS (SMTP/IMAPS/POP3S).
- **Hardware / Platform**: Modified CADO-NFS on 2,000–3,000 Intel Sandy Bridge cores + 36-node Xeon E5-2650 cluster; dual 18-core Xeon E5-2699 (128 GB RAM) descent server; ZMap; GMP-ECM.
- **Crypto / OOB Mechanism**: Number Field Sieve (NFS) discrete log (two-stage: per-prime precomputation + per-session descent), active TLS Logjam downgrade to `DHE_EXPORT`, and Pohlig-Hellman + Pollard lambda on composite-order subgroups.
- **Threat Model & Attacks Mitigated**: Active MitM downgrade and passive eavesdropping on shared MODP DH primes (`512`, `768`, `1024` bits). Urges ≥2048-bit DH or ECDH (Curve25519).
- **Key Experimental Metrics**: **512-bit DH**: 7 days precomputation (`7,600 + 21,400 + 60,000` core-h, `2.5 GB` db), `70 s` median descent (`34–206 s`); breaks 8.4% of Alexa Top 1M HTTPS. **768-bit DH (Oakley Group 1)** estimate: `36,500` core-years precomputation (`8,000` sieving + `28,500` linear algebra, academic-feasible), `~2 core-days` per individual discrete log descent. **1024-bit DH** estimate: `~45M` core-years precomputation (`~$8M` sieving ASICs + hundreds of millions linear algebra), `~30 core-days` descent. **2048-bit DH**: `~10^9×` harder than 1024-bit.
- **Limitations / Gaps**: 768/1024-bit figures are extrapolations from 596-bit DLP / 768-bit RSA records; MODP DH only.
- **Comparison to TriVault**: Exposes a critical vulnerability in TriVault's RFC 2409 Oakley Group 1 (`768-bit` fixed prime) DH exchange: per Adrian2015, fixed 768-bit primes are breakable with academic-scale precomputation (`~2 core-days` per session key), strongly motivating migration to Curve25519 (X25519) or ≥2048-bit DH.

### 7. `Bernstein2006` — Curve25519: New Diffie-Hellman Speed Records
- **Channels / Bands**: Cryptographic key-agreement layer (ECDH over Curve25519).
- **Hardware / Platform**: x86 CPUs (Pentium III, 4, M, Athlon) using `qhasm` assembly and floating-point registers (10× 26-bit / radix-`2^25.5` limbs).
- **Crypto / OOB Mechanism**: Constant-time x-coordinate Montgomery ladder on `y^2 = x^3 + 486662x^2 + x` over `GF(2^255 - 19)`. 32-byte clamped secret keys, 32-byte public keys and shared secrets, free key compression and key validation (curve `8*p1`, twist `4*p2`), arithmetic selection immune to cache/branch timing attacks.
- **Threat Model & Attacks Mitigated**: Passive & active ECDH attackers (~`2^125` Pollard rho/kangaroo cost ≈ 128-bit security), small-subgroup/twist attacks, transfer/Weil-descent attacks, and cache/hyperthreading timing attacks (not quantum-resistant).
- **Key Experimental Metrics**: `832,457` cycles (Pentium III), `957,904` (Pentium 4), `640,838` (Pentium M; 92% fp ops), `624,786` (Athlon); `~16 KB` code+tables; `32-byte` keys/secret; `255` doublings + `255` additions (`1,918` fp ops/iter); `2^-90` success chance at `2^80` attacker additions.
- **Limitations / Gaps**: Benchmarked on x86 desktop FP pipelines in `qhasm` assembly (not ARM/Xtensa MCUs or browser JS); not post-quantum safe.
- **Comparison to TriVault**: Establishes Curve25519 as the canonical 128-bit upgrade over TriVault's 768-bit MODP DH with 3× smaller public keys (32 bytes vs 96 bytes) and no explicit subgroup validation cost.

### 8. `IoTST2023` — TLS Protocol Analysis Using IoTST—An IoT Benchmark Based on Scheduler Traces
- **Channels / Bands**: Wi-Fi 802.11b/g/n (TLS 1.3 handshake over lwIP TCP/IP).
- **Hardware / Platform**: COTS ESP32 (dual-core Xtensa LX6 at 80/160/240 MHz; AES/SHA-2/RSA/ECC hardware acceleration; ESP-IDF v4.1 FreeRTOS + lwIP `MSS=1440B`, `3.3V`).
- **Crypto / OOB Mechanism**: TLS 1.3 handshakes at 128-bit security (Curve25519 vs P-256 ECDHE; RSA-3072 vs ECDSA P-256) benchmarked via IoTST kernel-level scheduler traces removing wireless network wait/retransmission jitter.
- **Threat Model & Attacks Mitigated**: 128-bit NIST 2030+ TLS 1.3 cipher-suite evaluation and network-invariant benchmarking; exposes `95–100 ms` RTOS quantum violations during hardware crypto acceleration.
- **Key Experimental Metrics**: `4,800` traces (95% CI `≤ 0.60%` vs `±16.73%–47.54%` raw). At `240 MHz, 1 CPU`: `Curve25519+RSA = 0.58 s` (2 CPUs `0.68 s`), `P-256+RSA = 1.01 s` (`1.19 s`), `Curve25519+ECDSA = 1.40 s` (`1.70 s`), `P-256+ECDSA = 2.27 s` (`2.74 s`). At `160 MHz 1 CPU`: `0.87 / 1.30 / 2.08 / 2.99 s`; `80 MHz 1 CPU`: `1.76 / 2.04 / 4.20 / 4.96 s`. 1 CPU beat 2 CPUs (`<1%` IDLE vs `47–48%` IDLE). Minimum RTOS quantum = `100 ms` (`95–100 ms` uninterrupted task run). Radio active current: `180 mA` TX (50% duty), `95–100 mA` RX; `270 mJ` saved (`Curve25519+RSA` vs `ECDSA`).
- **Limitations / Gaps**: Evaluates TLS 1.3 client handshakes in ESP-IDF v4.1 (mbedTLS) with closed-source driver internals; mixes key exchange and signature verification timings.
- **Comparison to TriVault**: Directly validates 128-bit Curve25519 feasibility on TriVault's exact ESP32 MCU (`~1.7×` faster than P-256 in ESP-IDF mbedTLS), favors single-core crypto execution, and warns that `95–100 ms` crypto blocks can disrupt real-time Li-Fi LDR pulse sampling if not scheduled carefully.

### 9. `Gillot2026` — Testing TLS 1.3 PQC on Constrained Devices and Microcontrollers
- **Channels / Bands**: Wi-Fi (TLS 1.3 handshakes between MCU client and Ubuntu server).
- **Hardware / Platform**: ESP32 DevKitC V1 (Xtensa LX6 240 MHz, FreeRTOS/Arduino), Pico W (Cortex-M0+ 125 MHz, 264 KB SRAM), Pico 2 W (Cortex-M33 150 MHz, 520 KB SRAM), Pi Zero WH (1 GHz Linux), wolfSSL, FNIRSI FNB58 USB meter (`50 Hz`, `180 s` runs).
- **Crypto / OOB Mechanism**: 36-combination TLS 1.3 matrix: `{ECDHE P-256, X25519, ML-KEM-512/768/1024, Hybrid X25519+ML-KEM-768}` × `{RSA-PSS 2048, ECDSA P-256, Ed25519, ML-DSA-44/65/87}` in wolfSSL (`WOLFSSL_VERIFY_NONE`).
- **Threat Model & Attacks Mitigated**: Harvest-Now, Decrypt-Later (HNDL) quantum threats and "Harvest-Now-Attack-the-Certificate-Later" (hybrid KEM alone still needs ML-DSA to prevent quantum cert forgery); notes wolfSSL Ed25519 DPA risk (`4,000` traces).
- **Key Experimental Metrics**: `1,000` iterations/combo + `180 s` energy runs. ESP32 median latency / delta-energy (Table 4): `ECDHE P-256+RSA = 121.8 ms / 61.1 iter/J`, `ECDHE P-256+ECDSA = 126.3 ms / 52.1`, `X25519+RSA = 874.2 ms / 18.4`, `X25519+ECDSA = 999.4 ms / 16.2`, `X25519+Ed25519 = 1761.1 ms / 12.1`, `ML-KEM-512+RSA = 98.1 ms / 71.6`, `ML-KEM-512+ML-DSA-44 = 115.2 ms / 56.5` (`8.9×` faster than `X25519+ML-DSA-44` at `1007.3 ms`), `ML-KEM-768+ML-DSA-44 = 121.2 ms`, `ML-KEM-1024+ML-DSA-87 = 192.8 ms`, `Hybrid = 997.1–1744.6 ms`. ESP32 X25519 keygen = `379.65 ms` (vs `14.33 ms` cited on RISC-V ESP32-C6). Pico W: `ML-KEM-512+ML-DSA-44 = 197.4 ms / 141.9 iter/J` (41% faster than `X25519+RSA` `333.7 ms`); larger PQC combos OOM at 264 KB SRAM.
- **Limitations / Gaps**: wolfSSL lacks Xtensa assembly for Curve25519/Ed25519 (generic C fallback); uses `WOLFSSL_VERIFY_NONE`; consumer USB power meter rather than oscilloscope; no free-heap logging.
- **Comparison to TriVault**: Crucial implementation caveat for TriVault's ESP32 (Xtensa LX6, Arduino): unaccelerated C X25519 takes `~874–1007 ms` (`379.65 ms` keygen) in wolfSSL, whereas hardware-accelerated P-256 (`121.8 ms`) or pure-C `ML-KEM-512` (`98.1–115.2 ms`) are `~7–9×` faster. Upgrading TriVault's key exchange must account for Xtensa ISA optimization, and shows `ML-KEM-512` PQC is already practical on ESP32.

### 10. `RiveraDourado2024` — A Novel Protocol Using Captive Portals for FIDO2 Network Authentication
- **Channels / Bands**: Wi-Fi (WPA3 Open captive portal per RFC 8952 / RFC 8910) + FIDO CTAP1/2 (USB/NFC/platform).
- **Hardware / Platform**: ASUS RT-AC1200 (OpenWRT + OpenNDS / Authmon), NodeJS + SimpleWebAuthn (WAWA FAS server), YubiKeys; tested across Windows 10/11, macOS Monterey, Manjaro/Ubuntu, Android 8/12/13, iOS 16; 15-user study (13 Android, 2 iOS).
- **Crypto / OOB Mechanism**: FIDO2CAP integrating W3C WebAuthn (discoverable passkeys & non-discoverable security keys) with OpenNDS FAS (`AES-256-CBC` redirect parameters and `rhid = sha256(hid || k)` authorization tokens).
- **Threat Model & Attacks Mitigated**: Phishing, password cracking, keyloggers, and open-Wi-Fi sniffing (WPA3 OWE); documents OS Captive Portal Detection (CPD) mini-browser restrictions blocking WebAuthn across mobile and non-Windows OSs.
- **Key Experimental Metrics**: Compatibility: works in Windows 10/11 captive browser, fails (`WA-1 = NO`) in macOS Monterey, Manjaro KDE, Ubuntu GNOME, Android 8/12/13, iOS 16 mini-browsers. Usability (`n=15`; 13 compatible Android): Wi-Fi connect `100%`, follow OS instructions `92.31%`, browser redirect `84.62%`, auth completion `69.23%`; total error rate `1.93` (OS `0.73`, use `0.67`, connectivity `0.40`, compatibility `0.13`); TBE `6.18e-4` (try 1) → `1.571e-3 obj/s` (try 2); ORE `54.38%` → `35.95%`; `53.33%` found easy, `66.67%` willing to use keys (`0%` preferred).
- **Limitations / Gaps**: Captive portal mini-browsers break WebAuthn (and similarly WebCrypto over plain HTTP), forcing error-prone browser redirects; requires external server and pre-enrolled keys.
- **Comparison to TriVault**: Directly justifies TriVault's zero-dependency pure-JS `BigInt` DH + SHA-256 inside ESP32 `PROGMEM` (`web_ui.h`) so cryptography runs inside stripped HTTP captive-portal mini-browsers without `WebCrypto` or external redirects, while warning of captive-portal UX friction.

### 11. `U2Fi2019` — U2Fi: A Provisioning Scheme of IoT Devices with Universal Cryptographic Tokens
- **Channels / Bands**: Wi-Fi (IP) + Wi-Fi packet-length modulation side channel (modified SmartCfg) + USB-HID / BLE / NFC (U2F token).
- **Hardware / Platform**: Raspberry Pi (Linux) as Secure Gateway (`u2f-host` + `paho-mqtt`) and emulated IoT Camera (`picamera` + `paho-mqtt`), PC (U2F Server + IoT Cloud), COTS FIDO U2F token with Secure Element & Test of User Presence (TUP) button.
- **Crypto / OOB Mechanism**: Couples FIDO U2F ECDSA challenge-response (Secure Element + key-wrapping Key Handle + TUP physical button) with SmartCfg Wi-Fi packet-length modulation; gates critical IoT commands on U2F TUP signatures.
- **Threat Model & Attacks Mitigated**: Plaintext SmartCfg credential harvesting, stolen-password remote cloud commands, and U2F supply-chain/WebUSB risks. Assumes trusted U2F Server, IoT Cloud, and Secure Gateway.
- **Key Experimental Metrics**: N/A (theoretical/survey — qualitative functional PoC demo only).
- **Limitations / Gaps**: No quantitative benchmarks; requires continuous Internet/cloud servers (U2F Server + IoT Cloud + MQTT) and a Raspberry Pi gateway; explicitly criticizes smartphone-screen-to-photodiode VLC provisioning as unstable and costly.
- **Comparison to TriVault**: Precedent for physical-token IoT provisioning without vendor apps (including smart-hotel transient use), but requires cloud + Linux gateway. TriVault achieves 100% air-gapped single-ESP32 operation and solves U2Fi's VLC stability concern via debounced 8-bit PWM optical SAS on an LDR.

### 12. `ZeroTrustIoT2026` — Zero Trust in the Context of IoT: Industrial Literature Review, Trends, and Challenges
- **Channels / Bands**: Enterprise and IoT network architectures (Wi-Fi, 4G/5G cellular, edge/cloud gateways, portal-based ZTNA).
- **Hardware / Platform**: Industrial survey of 17 major cybersecurity/cloud vendors (5 offering ZT+IoT: Azure Sphere/Guardian, Palo Alto Networks, Fortinet, AWS IoT Core/Device Defender, NetFoundry/OpenZiti).
- **Crypto / OOB Mechanism**: NIST SP 800-207 ZTA (`PEP`, `PDP = PE + PA`, optional `TE`) for Smart Peripheral Devices (SPDs): reviews TPM/TEE hardware roots, private-PKI X.509 certs, agentless scanning/asset discovery, digital twins, isolation, and single-device Wi-Fi gateways.
- **Threat Model & Attacks Mitigated**: Perimeter breach/lateral movement; analyzes ZT gaps for userless/headless devices, low-capability MCUs, brownfield devices, short-lived volatile nodes, mobility, and heterogeneity. Finds 12 of 17 vendors lack true IoT ZT support.
- **Key Experimental Metrics**: N/A (theoretical/survey — 17 vendors reviewed as of early 2023; 5 support ZT+IoT, 12 do not).
- **Limitations / Gaps**: Non-academic industrial snapshot; all 5 ZT+IoT solutions assume cloud/enterprise infrastructure, central PDP/TE, or costly TPM/Guardian hardware unsuited for air-gapped/short-lived MCUs.
- **Comparison to TriVault**: Frames why standard cloud-PKI NIST ZTA fails for offline, low-capability IoT vaults and positions TriVault as a self-contained single-ESP32 local PEP+PDP enforcing physical-layer Zero Trust via three independent channels.
