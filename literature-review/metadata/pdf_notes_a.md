# Cluster A — Pixy PDF Reading & Extraction Notes (`A_Optical_OOB_and_MultiBand`)

- **Source metadata**: [`cluster_a_papers.json`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/literature-review/metadata/cluster_a_papers.json)
- **Structured JSON**: [`pdf_notes_a.json`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/literature-review/metadata/pdf_notes_a.json)
- **Extraction status**: **15 / 15** open-access PDFs extracted cleanly with `pixy doc pdf-info` + `pixy doc pdf-extract` (**0 scanned pages** across all 250 total pages).

---

## Extraction Inventory

| # | ID | PDF Filename | Pages | Scanned | Extracted Text |
|---:|---|---|---:|---:|---|
| 1 | `Vaudenay2005_SAS` | `Vaudenay2005_SAS_InsecureChannels.pdf` | 18 | 0 | `extracted/Vaudenay2005_SAS_InsecureChannels.txt` |
| 2 | `PasiniVaudenay2006_SAS_AKE` | `PasiniVaudenay2006_SAS_AKE.pdf` | 15 | 0 | `extracted/PasiniVaudenay2006_SAS_AKE.txt` |
| 3 | `Cagalj2006_KeyAgreementP2P` | `Cagalj2006_KeyAgreementP2PWireless.pdf` | 12 | 0 | `extracted/Cagalj2006_KeyAgreementP2PWireless.txt` |
| 4 | `Zhang2015_SBVLC` | `Zhang2015_SBVLC_TMC.pdf` | 14 | 0 | `extracted/Zhang2015_SBVLC_TMC.txt` |
| 5 | `Liu2018_RetroVLC` | `arXiv2018_LowPowerDuplexVLC.pdf` | 15 | 0 | `extracted/arXiv2018_LowPowerDuplexVLC.txt` |
| 6 | `Fomichev2018_SDPSurvey` | `Fomichev2018_SurveySecureDevicePairing.pdf` | 34 | 0 | `extracted/Fomichev2018_SurveySecureDevicePairing.txt` |
| 7 | `Latvala2019_EvalOOB` | `SNCS2019_EvalOOBChannelsIoT.pdf` | 17 | 0 | `extracted/SNCS2019_EvalOOBChannelsIoT.txt` |
| 8 | `Wang2022_CamShield` | `Wang2022_CamShield_USENIX.pdf` | 19 | 0 | `extracted/Wang2022_CamShield_USENIX.txt` |
| 9 | `Hasan2024_IoTKASurvey` | `IEEEAccess2024_IoTKeyAgreementSurvey.pdf` | 25 | 0 | `extracted/IEEEAccess2024_IoTKeyAgreementSurvey.txt` |
| 10 | `Vela2025_CRIS_VLC_PLA` | `arXiv2025_VLC_PhysicalLayerAuth.pdf` | 6 | 0 | `extracted/arXiv2025_VLC_PhysicalLayerAuth.txt` |
| 11 | `Jayaweera2025_HybridNFCVLC` | `HybridNFCVLC2025_Network.pdf` | 15 | 0 | `extracted/HybridNFCVLC2025_Network.txt` |
| 12 | `MarinGarcia2025_VLCvsOCC` | `VLC_OCC_Security2025_Photonics.pdf` | 21 | 0 | `extracted/VLC_OCC_Security2025_Photonics.txt` |
| 13 | `Elamrawy2025_VLCPhotodetectors` | `Elamrawy2025_VLC_Photodetectors_LDR.pdf` | 11 | 0 | `extracted/Elamrawy2025_VLC_Photodetectors_LDR.txt` |
| 14 | `DeVincenzi2025_CARBUROS` | `DeVincenzi2025_CARBUROS_IEEEAccess.pdf` | 22 | 0 | `extracted/DeVincenzi2025_CARBUROS_IEEEAccess.txt` |
| 15 | `Javaid2026_NFCOOB_PQ` | `arXiv2026_NFC_OOB_Pairing.pdf` | 6 | 0 | `extracted/arXiv2026_NFC_OOB_Pairing.txt` |

---

## Per-Paper Summary & Comparison to TriVault

### 1. `Vaudenay2005_SAS` — *Secure Communications over Insecure Channels Based on Short Authenticated Strings* (18p, 0 scanned)
- **Channels/Bands**: Broadband insecure channel + narrowband weak-authentication OOB channel (cannot be forged/modified, can be stalled/canceled/replayed; non-confidential).
- **Crypto/OOB**: 3-move SAS message authentication (`commit(m||R_A)->c`, `R_B`, `d`, `SAS = R_A XOR R_B`) & 4-move cross-authentication (`0||`, `1||` tags) with extractable (`c = H(m||r||e)`) or equivocable/SSTC commitments.
- **Threat Model**: Bellare-Rogaway active adversary (`launch`, `send`). Mitigates MitM substitution without PKI/passwords and reflection attacks.
- **Metrics**: `N/A (theoretical)` — One-shot success `<= 2^-k + epsilon`; multiparty `Q_A * Q_B * (2^-k + epsilon)`; `k = 15` bits (3-shot ATM, `N=2, R=3, p=3e-4`), `50` bits (targeted), `68` bits (network-wide).
- **Limitations**: No DoS modeling; multiparty high-run scenarios need 50–68 bits; strict commit-before-reveal required.
- **vs. TriVault**: TriVault's 8-bit Visible Light SAS (`2^-8 = 1/256`) strictly depends on committing to the 768-bit DH keys *before* optical SAS reveal and rate-limiting repeated sessions.

### 2. `PasiniVaudenay2006_SAS_AKE` — *SAS-Based Authenticated Key Agreement* (15p, 0 scanned)
- **Channels/Bands**: Insecure broadband + bidirectional narrowband authenticated OOB (symmetric SAS).
- **Crypto/OOB**: Reduces DH AKA to 3-move MMA (4-move Standard Model AKA) or 3-move MCA (3-move ROM AKA using `c = H(e,r,m)` + almost strongly universal hash `h_K(x) = trunc(hash(K||x))`, `SAS = R XOR h_K(m)`).
- **Threat Model**: Bellare-Rogaway (`launch, send, test, remove, reveal, corrupt`). Mitigates MitM, reflection (`Alice != Bob`), and concurrent interleaving.
- **Metrics**: `N/A (theoretical)` — 3-move MCA bound `(Q*(Q-1)/2)*(2^-rho + epsilon + epsilon_h)`; `rho = 15` bits (ATM), `20` bits (small community), `49` bits (large network).
- **Limitations**: 3-move version requires ROM; symmetric SAS assumes bidirectional OOB.
- **vs. TriVault**: Blueprint for binding TriVault's Wi-Fi DH exchange in 3 moves and shows why unidirectional screen-to-LDR SAS must pair with a reverse factor (13.56 MHz RFID / key confirmation).

### 3. `Cagalj2006_KeyAgreementP2P` — *Key Agreement in Peer-to-Peer Wireless Networks* (12p, 0 scanned)
- **Channels/Bands**: 802.11 RF + visual/verbal OOB (`DH-SC`), UWB/ultrasound distance bounding (`DH-DB`), or OOK RF Integrity Codes (`DH-IC`).
- **Crypto/OOB**: Ephemeral DH in `Z_p^*` subgroup + commit/open (`0/1||ID||g^x||N`) + XOR string `N_A XOR N_B` (Bellare-Canetti-Krawczyk MT-authenticators); Brands-Chaum DB; fixed-weight OOK I-codes.
- **Threat Model**: Dolev-Yao RF attacker (plus `dsniff` ARP-spoofing PoC on 802.11). Mitigates MitM, reflection, and Maher's short-hash collision attack.
- **Metrics**: `N/A (theoretical + ARP-spoofing PoC)` — `k = 50` bits (`N=2^20, R=2^10`); UWB DB error `<= 15 cm`; I-codes `1–10 ms/symbol` (`0.05–0.5 s` for 50 bits).
- **Limitations**: Human string comparison burden in DH-SC; UWB/ultrasound hardware for DH-DB; physical-layer non-cancellation + sync assumptions in DH-IC.
- **vs. TriVault**: Explains why uncommitted truncated-hash checks (Maher's scheme) fail against MitM search — reinforcing commit-before-SAS in TriVault.

### 4. `Zhang2015_SBVLC` — *SBVLC: Secure Barcode-Based Visible Light Communication for Smartphones* (14p, 0 scanned)
- **Channels/Bands**: Full-duplex smartphone screen-to-front-camera VLC (400–800 THz, red/blue QR streams).
- **Hardware**: Galaxy S3, Nexus S, iPhone 4/4S/5, optional 3M privacy filter (`epsilon = 30 deg`).
- **Crypto/OOB**: Red/Blue QR filtering (80-pixel sampler, `<0.1 ms`), Two-phase XOR transfer, Smartphone Handshake (post-quantum universal hash extractor), All-or-nothing AES-128 + SHA-1 streaming.
- **Threat Model**: 2D/3D geometric single/multi-receiver optical eavesdropping (`Vist` vs `ct`); countermeasures: visual angle blocking, privacy filter, proactive rotation.
- **Metrics**: Screen refresh `20–22 ms`; front camera `8.3 / 25.4 / 30.3 FPS`; QR filter `100%` accuracy (`<0.1 ms`); peak 1-way `70 kbps` (Galaxy S3, QR v19); duplex `>10 kbps`; `d_save approx 143 cm` (`epsilon=2 deg` AMOLED) / `8.66 cm` (`epsilon=30 deg` filter); alignment `2–3 s` trained (`5–14 s` first try).
- **Limitations**: Needs camera+screen on both ends; 2+ optimal cameras defeat rotation; high QR versions hit CPU/alignment limits.
- **vs. TriVault**: Quantifies wide-angle smartphone screen optical leakage (`~1.43 m` for AMOLED) and motivates shrouding/contact-aligning the smartphone screen to TriVault's ESP32 LDR.

### 5. `Liu2018_RetroVLC` — *Enabling Low-power Duplex Visible Light Communication* (15p, 0 scanned)
- **Channels/Bands**: Full-duplex VLC (`1 MHz` OOK Manchester downlink, `0.5 kHz` LCD retro-reflective backscatter uplink).
- **Hardware**: ViReader (12 W LED lamp / 3 W flashlight, SFH213 PD, LPC4357 MCU); battery-free ViTag (BPW34 PD, MSP430G RC-oscillator, 3M Scotchlite, LCD shutter, solar cell, BQ25504 energy reuse).
- **Crypto/OOB**: Directional retro-reflective confinement; analog envelope/comparator demodulation; clock-period coding; sliding-window 3-bit template match filter with linear-regression clock recovery.
- **Threat Model**: Eavesdropping, 50/60 Hz AC flicker, 1 MHz FM interference, human-motion reflections, `+30 dBm` Tx / `-80 dBm` Rx self-interference.
- **Metrics**: Downlink `10 kbps`, uplink `0.5 kbps`; power `183.8 uW @ 2.0 V` / `234.0 uW @ 2.6 V` (LCD reuse `84->46 uA`); working range `2.4 m` (lamp, PLR `<80%`) / `1.4 m` (`<0.7%` PLR dark) / `10.6 m` (flashlight, blind `<0.5 m`); charging `50–100 ms @ 10–20 cm`; sniffer area `+-15 deg` up to `~2 m` behind reader.
- **Limitations**: Slow LCD uplink (`0.5 kbps`); close-range saturation (`<0.5 m`); dispersion permits back-cone sniffing; no crypto.
- **vs. TriVault**: Practical lessons for unsynchronized embedded VLC receivers: ambient-light DC drift, AGC saturation, and RC clock-drift mitigation via preambles/Manchester coding.

### 6. `Fomichev2018_SDPSurvey` — *Survey and Systematization of Secure Device Pairing* (34p, 0 scanned)
- **Channels/Bands**: 12 PHY channels (Wi-Fi, BT, mm-Wave, RFID, NFC, VLC, Visual, IrDA, Audio, Ultrasound, Haptic, Sensing) + 4 HCI channels + 4 Application Classes.
- **Crypto/OOB**: Unified 3-step SDP model (Discovery, Secret Exchange, Verification) classifying ~40+ academic and standardized schemes.
- **Threat Model**: PHY attacks (MitM, eavesdropping, relay, DoS, side channels) and HCI attacks (inattentive/rushing user, consent tampering, observation, honest-but-curious).
- **Metrics**: `N/A (survey)`.
- **Limitations**: Highlights broken PHY confidentiality assumptions (side channels, extended NFC sniffing), neglected user privacy, and transient vs permanent pairing gaps.
- **vs. TriVault**: Establishes the formal SDP taxonomy for TriVault and warns against assuming confidentiality on RFID or VLC OOB channels or neglecting rushing-user errors.

### 7. `Latvala2019_EvalOOB` — *Evaluation of Out-of-Band Channels for IoT Security* (17p, 0 scanned)
- **Channels/Bands**: 13.56 MHz NFC (SNEP/NDEF), QR codes, Chirp.io Audio (1.8–13 kHz, 16 kHz, 18–20 kHz).
- **Hardware**: Laptop + ACR122U-A9 (NXP PN531; MIFARE Classic 1k, DESFire EV1, MIFARE Plus) + Android EAP-NOOB app + iPhone.
- **Crypto/OOB**: EAP-NOOB (in-band DH + OOB URL with `PeerId`, 16 B `Noob`, 16 B `Hoob`, `3600 s` lifetime); plain-text first NDEF record defeats browser auto-open.
- **Threat Model**: MitM, impersonation, phishing/IDN Cyrillic homograph attacks, physical NFC tag-overlay misbinding.
- **Metrics**: Chirp audio `15.7–88.2 bps` (`~20 s` for 126-char URL); NFC observed range `3 cm` passive / `8 cm` active; QR min size `1.1–2.5 cm` (single URL) / `2.3–4.4 cm` (6 URLs).
- **Limitations**: Physical MIFARE tag placed on ACR122U hijacks smartphone tap (misbinding/hangs SNEP); LEDs/buzzers are programmable (not true trusted paths); slow audio UX.
- **vs. TriVault**: Exposes MIFARE/NFC overlay misbinding and Android NDEF URI handling issues; validates fast optical/NFC OOB over slow audio.

### 8. `Wang2022_CamShield` — *CamShield: Securing Smart Cameras through Physical Replication and Isolation* (19p, 0 scanned)
- **Channels/Bands**: Unidirectional 8-color screen-to-camera VLC + bidirectional QR/VLC config + untrusted sink-camera Wi-Fi/cloud.
- **Hardware**: NVIDIA Jetson Nano (`$100`), RPi Cam V2.1, SHARP `1440x1440@60fps` LCD (`$50`), 60 mm lens, Alarming/Msg LEDs; Xiaomi Mi Mix 2S; 4 COTS cameras.
- **Crypto/OOB**: Pre-shared key + AES-GCM tile-level HEVC ROI encryption + per-frame hash; 3-step QR/VLC challenge-response (`HELLO`/`REQ`/`RES`) for policies; RS + interleaving FEC; chessboard/palette preambles; 1/3 frame interpolation.
- **Threat Model**: Compromised sink camera/cloud, video manipulation/replay, colluding display replay, user error (Msg LED).
- **Metrics**: `300–500 kbps` (3 cameras) and `757 kbps @ 99.5%` decode rate (Hikvision); PSNR `34.4–35.7 -> 9.0–11.4 dB`, SSIM `0.90–0.91 -> 0.29–0.32`; SSD+MobileNet FN `<1%`; motion emulation `100%` (YI `54%`, 0 FA).
- **Limitations**: `~$150` BOM + physical bulk; RTC drift; `<1%` CV misses; slow QR firmware updates.
- **vs. TriVault**: Strong precedent for physical isolation and zero-trust boundaries over an untrusted RF host via an optical link + physical trusted-status Msg LED.

### 9. `Hasan2024_IoTKASurvey` — *A Survey on Key Agreement and Authentication Protocol for Internet of Things Application* (25p, 0 scanned)
- **Channels/Bands**: Survey of HTTP/HTTPS, MQTT/TLS, CoAP/DTLS, AMQP, XMPP, DDS, WebSocket, STOMP across IoMT, IIoT, UAV, Smart Home, Fog.
- **Crypto/OOB**: Taxonomizes 4 AKA phases, primitives (AES, ECC/ECDH, Bilinear Pairing, Fuzzy Extractors, Hash, XOR; Curve25519+RSA TLS 1.3 vs P-256+ECDSA), and formal tools (ProVerif, AVISPA, BAN, Scyther, ROM, ROR).
- **Threat Model**: 11 IoT attack classes (stolen device, smart card loss, MitM, replay, de-synchronization, impersonation, privileged insider, known ephemeral/session key, password guessing, DoS, modification).
- **Metrics**: `N/A (survey)` — Cites `4x` battery consumption for MQTT with SSL/TLS vs without.
- **Limitations**: Stateful key-updating risks de-synchronization; biometrics add privacy issues; full TLS/PKI strains constrained nodes.
- **vs. TriVault**: Highlights de-synchronization protection for TriVault's rolling RFID keys and the expectation of ProVerif/ROR verification + anonymity/un-traceability.

### 10. `Vela2025_CRIS_VLC_PLA` — *Physical Layer Authentication With Colored RIS in Visible Light Communications* (6p, 0 scanned)
- **Channels/Bands**: Indoor NLoS multicolor VLC (R/A/G/B: 632.5 / 600 / 517.7 / 453 nm) via wall-mounted Colored RIS.
- **Hardware**: Simulation (`5x5x3 m` room, LUXEON C QLED `25 W/color`, 4 filtered PDs, `N=960` or `1500` dichroic mirror CRIS).
- **Crypto/OOB**: Challenge-Response PLA (`L(P) = sum_c (P_c - E_hat_c)^2`) comparing fixed cyclic, static random `U[0,1]`, dynamic random `U[0,1]`, and dynamic 4-profile permutation.
- **Threat Model**: Passive spatial impersonation and active LoS impersonation matching aggregate expected power.
- **Metrics**: 20,000-trial Monte Carlo DET curves (`P_FA` vs `P_MD` down to `10^-5` at `SNR=10 dB`): Dynamic random `U[0,1]` best, Static random second, Fixed and Permuted worst/near-identical.
- **Limitations**: Simulation-only; static topology assumption; complex 960–1500 mirror hardware; 4-pattern permutation lacks diversity.
- **vs. TriVault**: Shows why static or low-diversity optical signals fail against LoS injection, validating per-session randomized optical challenges (TriVault's fresh 8-bit SAS).

### 11. `Jayaweera2025_HybridNFCVLC` — *Hybrid NFC-VLC Systems: Integration Strategies, Applications, and Future Directions* (15p, 0 scanned)
- **Channels/Bands**: 13.56 MHz NFC (`106–424 kbps, <=10 cm`) + VLC/LiFi (`400–800 THz`, IEEE 802.15.7 `11.67 kbps–96 Mbps`, up to `10 Gbps`).
- **Hardware**: Review of smart street poles (NXP PN532 + 80 W LiFi), healthcare (MIFARE Ultralight 48 B + LiFi), retail ESLs, classroom attendance (Galaxy S10, iPhone XR, Oledcomm GEOLiFi).
- **Crypto/OOB**: NFC proximity handshaking/SE attestation + VLC/LiFi high-speed data (OOK, OFDM, CSK, MIMO, EA-CSMA/CA).
- **Threat Model**: Addresses VLC lack of native authentication and NFC bandwidth/range limits; notes NFC eavesdropping/relay/forgery and VLC ambient noise/LoS blockage.
- **Metrics**: `N/A (survey)` — Cites streetlamp SNR `>40 dB` within `3.86 m` daylight; classroom detection `>90.7%`; medication error rates `26–32%` adult / `4–60%` pediatric.
- **Limitations**: No unified ISO/IEC 18092 + IEEE 802.15.7 standard; ambient light interference; LiFi handover delays.
- **vs. TriVault**: Validates hybridizing 13.56 MHz NFC/RFID + optical VLC, while contrasting TriVault's RF-for-payload / RFID+VLC-for-OOB-auth split against typical NFC-for-auth / LiFi-for-payload designs.

### 12. `MarinGarcia2025_VLCvsOCC` — *Visible Light Communication vs. Optical Camera Communication: A Security Comparison Using the Risk Matrix Methodology* (21p, 0 scanned)
- **Channels/Bands**: Photodiode VLC (IM/DD, 380–750 nm) vs CMOS-camera OCC (0.2–240 fps).
- **Crypto/OOB**: Extended ISO/IEC 27005 Risk Matrix with Risk Rank (`RR`) & Normalized Risk Rank (`NRR`) across Wardriving, Evil Twin, Queensland-alike DoS, and PSK Cracking.
- **Threat Model**: Optical leakage/eavesdropping, rogue LED/display impersonation, optical flooding DoS, PSK cracking.
- **Metrics**: `NRR` (`varrho1=varrho2=1.00`): Queensland DoS `1.41` (VLC) / `1.32` (OCC); Evil Twin `1.36` (VLC) / `1.15` (OCC); PSK Cracking `0.73` (both); Wardriving `0.67` (VLC) / `0.63` (OCC).
- **Limitations**: Expert-elicited scoring (3 specialists); cell-based luminaire model (excludes distributed MIMO/RIS).
- **vs. TriVault**: Pinpoints **Optical DoS (NRR 1.41)** and **Evil Twin (NRR 1.36)** as primary risks for photodiode/LDR receivers, reinforcing mechanical LDR shrouding and cryptographic binding.

### 13. `Elamrawy2025_VLCPhotodetectors` — *Performance analysis of an indoor visible light communication system using LED configurations and diverse photodetectors* (11p, 0 scanned)
- **Channels/Bands**: Indoor OOK VLC (380–750 nm white LEDs: Single, 2x2, 4x4 arrays).
- **Hardware**: Arduino Uno Tx & Rx + BPW34 PIN photodiode (`7.5 mm^2, +-65 deg`), solar cell, and **CdS LDR**.
- **Crypto/OOB**: Unencrypted OOK ASCII binary pulses with start-bit sync and fixed thresholding (10 trials/point).
- **Threat Model**: None (physical link characterization).
- **Metrics**: BPW34 outperformed solar cell and LDR across 10–100 cm (`%SD_R = 0.7–3.2%`); **LDR had lowest error-free data rates** due to slow photoconductive lag. BPW34 max distance at `0 deg` (`%SD_d = 1.3–4.5%`): Single LED `9.15 m @ 1 kbps` / `1.24 m @ 4 kbps`; 2x2 `14.20 m` / `2.30 m`; 4x4 `16.30 m` / `3.25 m`; links up to `60 deg`.
- **Limitations**: LDR/solar cell exact bps only plotted (not tabulated); angular test BPW34-only; fixed threshold; no security.
- **vs. TriVault**: Direct empirical validation/warning for TriVault's CdS LDR: viable for ultra-low-cost slow OOB SAS signaling, but CdS lag imposes a tight bit-rate ceiling vs BPW34.

### 14. `DeVincenzi2025_CARBUROS` — *CARBUROS: A Formally Verified Authentication Protocol for V2X Communications* (22p, 0 scanned)
- **Channels/Bands**: Remote TLS channel + physical LoS optical proximity channel (headlights -> RSU camera).
- **Hardware**: ProVerif (i9-11900K, 16 GB RAM); companion testbed [13] (Jetson Orin + SlowFast CNN).
- **Crypto/OOB**: 8-message MFA with `squawk` pseudonym, `pk_RSU`, XOR-masked challenge `chall XOR bitmask`, optical `chall`, dual RA verification, signed token `[token]_kRA`, and `2–3 s` timeout against desynchronization.
- **Threat Model**: ProVerif with DY + **Umarell** (proximity eavesdrop-or-destroy) + **AitD** (compromised vehicle/RSU). Proves token secrecy & `event(success)` reachability across S1–S4.
- **Metrics**: ProVerif runtime `60–70 ms` (`67 ms` S1); companion physical testbed [13]: `1–3 s` at `8.3–16.6 m/s` up to `50 m` (`0.15 s/flash`), Jetson Orin `1.6 ms`, SlowFast CNN `96.6%` accuracy.
- **Limitations**: Symbolic perfect-crypto & asymmetric `xor`/`rox` abstraction; no quantitative bounds; AitD needs TPM/HSM + attestation.
- **vs. TriVault**: Directly transferable ProVerif verification pattern (DY for Wi-Fi + `Umarell` proximity agent for optical VLC / 13.56 MHz RFID).

### 15. `Javaid2026_NFCOOB_PQ` — *Plug-and-Play Quantum-Resistant BLE Pairing for Medical Implants via NFC Out-of-Band* (6p, 0 scanned)
- **Channels/Bands**: 13.56 MHz NFC OOB (ISO-DEP short APDUs <= 255 B) + 2.4 GHz BLE GATT (unmodified Bluedroid).
- **Hardware**: **ESP32-S3 (80 MHz)** + **NXP PN532** (SPI) + Samsung Galaxy A54 (Android 14); 1 Ohm shunt + oscilloscope; 1.5 Ah / 3.3 V battery model.
- **Crypto/OOB**: Kyber-512/768/1024 (`liboqs`) and LightSABER/SABER/FireSABER (`COSIC`) run wholly over NFC via stop-and-wait fragmentation (`34 B` header + `<=200 B` payload); ESP32-S3 only encapsulates; BLE disabled until NFC KEM completes.
- **Threat Model**: DY on BLE + proximity NFC (passive sniffing `~10 m` assumed possible; active injection/relay `<0.5 m` excluded). Mitigates NFC secret sniffing, BLE MitM, quantum store-now-decrypt-later, and remote RF battery DoS.
- **Metrics**: ESP32-S3 Key ex. `11.42 / 16.06 / 20.71 s` (Kyber) and `11.79 / 15.52 / 20.34 s` (SABER); Encaps `10.0–47.2 ms` (`<0.25%` of total); Image `~930–957 KB`, DRAM `42.66–44.94%`; current `25 mA` NFC / `35 mA` BLE; battery-life impact `<0.57%` (Kyber-1024) / `<0.56%` (FireSABER) vs Just Works.
- **Limitations**: `11.4–20.7 s` latency from 200 B APDU stop-and-wait; assumes no `<0.5 m` active NFC injection; uses app-layer GATT AEAD instead of BLE SMP.
- **vs. TriVault**: Benchmark on ESP32-S3 + 13.56 MHz PN532 proves PQC/heavy crypto fits comfortably in `<45%` DRAM, warns never to send plaintext/static secrets over 13.56 MHz RF (`~10 m` sniffing), and validates gating 2.4 GHz RF behind physical OOB triggers.
