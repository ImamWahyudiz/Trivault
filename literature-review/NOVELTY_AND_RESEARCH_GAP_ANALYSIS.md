# Analisis Novelty, Research Gap & Roadmap Upgrade — TriVault

Dokumen ini merupakan sintesis akhir dari **45 paper literatur** (27 PDF *open-access* yang diekstrak via `pixy` + 18 paper *paywall*), **audit kode sumber aktual** ([`trivault_esp32/`](../trivault_esp32/)), serta **meta-review atas kritik External Peer Reviewer (`pro`)** di [`PRO_REVIEWER_FEEDBACK.md`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/literature-review/PRO_REVIEWER_FEEDBACK.md).

---

## 1. Putusan Jujur: Apakah TriVault Saat Ini Sudah Punya Novelty Publishable?

**Untuk Tugas Akhir / Demo Kuliah (Semester 5):** Ya, integrasi *end-to-end* pada satu ESP32 + RC522 + LDR dengan antarmuka web *offline* + *packet sniffer* sudah sangat kuat secara rekayasa sistem.

**Untuk Publikasi Ilmiah (IEEE IoT-J, ACM WiSec, MobiSys Workshop, MDPI Sensors):** **Belum, jika menggunakan kode saat ini.** Dari hasil audit kode + tinjauan *reviewer pro*, klaim novelty awal perlu diluruskan:
1. **"Tri-Band Cryptographic Binding" belum terjadi di kode:** Di [`crypto_triband.h:160-167`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/crypto_triband.h#L160-L167) dan [`trivault_esp32.ino:430-431`](file:///c:/Users/Wahyu/Documents/Kuliah/Semester%205/komputasi%20bergerak/tugas-akhir-iot/trivault_esp32/trivault_esp32.ino#L430-L431), kunci enkripsi dokumen `kSession = SHA-256(kDh || "VAULT")` dan `computeOpticalSas8` **sama sekali tidak memasukkan `sessionCardKey` (`K_card`)**. Kartu RFID saat ini hanya bertindak sebagai gerbang *state machine* di RAM, bukan pengikat kriptografis sesi.
2. **Overlap dengan Prior Art 2015–2019:** Mengirim SAS optik dari layar HP ke fotodioda/LDR murah pada node RF terbatas sudah diteliti di `Kovacevic2015_FlashingDisplays` serta *Enlighten Me!* / *KeyLED* (`Fomichev2018_SDPSurvey`), sementara `Latvala2019_EvalOOB` dan `DeVincenzi2025_CARBUROS` sudah menggabungkan 13.56 MHz / RF + OOB optik.
3. **Istilah "Air-Gapped" dan "Zero-Trust" terlalu longgar:** SoftAP terbuka (`AP_PASS = ""`), HTTP polos tanpa otentikasi, `pin=1234` *cleartext* di URL `/api/state`, serta kunci sektor MIFARE default `0xFF..FF` bertentangan dengan prinsip NIST SP 800-207 (`ZeroTrustIoT2026`).

---

## 2. Celah Kritis & Bug Keamanan yang Ditemukan (Wajib Diperbaiki)

Audit silang antara kode TriVault dan literatur menemukan 6 celah kritis yang tidak boleh dibiarkan:

1. **MitM Deterministik `P = 1.0` (~100 ms) akibat SAS Tanpa Komitmen (`Vaudenay2005_SAS`, `Cagalj2006`):**
   - Di `trivault_esp32.ino:478-510` dan `web_ui.h:656-668`, ESP32 mengembalikan `(pkServer_E, uid)` sebelum HP berkomitmen. Penyerang Wi-Fi MitM cukup mencoba ~256 eksponen lokal pada laptop untuk menemukan `pkServer'` yang menghasilkan `sas8` identik dengan `sas8_E` — membuat HP korban memancarkan SAS yang tepat ke ESP32 (**peluang tembus 100%, bukan 1/256**). Bahkan upgrade ke 16-bit SAS tetap tembus tanpa *commit-before-reveal*.
2. **768-bit MODP DH Rentan & Bug Validasi Kunci (`Adrian2015`, `Bernstein2006`):**
   - `Adrian2015` membuktikan 768-bit Oakley Group 1 dapat diprekomputasi pada skala akademik (`36,500` core-years; `~2` core-days per sesi).
   - `esp32DhKeyExchange` (`crypto_triband.h:275`) tidak menolak `A == P - 1` (memaksa $S \in \{1, P-1\}$), `web_ui.h` tidak memvalidasi `pkServer`, eksponen 128-bit membatasi keamanan klasik menjadi ~64-bit, dan RNG browser jatuh ke `Math.random()` jika `crypto.getRandomValues` tidak tersedia.
3. **Kunci MIFARE `0xFF..FF`, Silent Write-Failure & Clone Lockout (`Courtois2009`, `Waqas2025`):**
   - `mifareDefaultKey` (`0xFF..FF`) membuat `Block 4` bisa dibaca/tulis aplikasi NFC HP apa saja dalam `< 10 ms`.
   - Jika kartu diangkat saat `mifareWriteBlock4(nextKey)` gagal (*tear-off*), kode tetap masuk `MODE_WAIT_DH` tanpa rotasi kunci. Sebaliknya, jika kloningan mengetap duluan lalu menggagalkan Li-Fi, kloningan bisa terus mencoba SAS hingga menang dan mengunci kartu asli selamanya.
4. **DoS Jarak Jauh & Kebocoran Admin/Vault:**
   - `POST /api/remote_attempt` (`trivault_esp32.ino:473-476`) mereset sesi DH/Li-Fi yang sedang aktif—siapa pun di jangkauan Wi-Fi bisa membatalkan sesi pengguna sah.
   - `GET /api/state?pin=1234` mengirim PIN admin *cleartext* tiap 500 ms dan mengembalikan `docBody` dalam JSON tanpa enkripsi; `docBody` dan `activeKey` juga tersimpan polos di NVS Flash.
5. **Bootstrap JS via HTTP Polos:**
   - Seluruh kode kripto JS di `web_ui.h` dikirim lewat Wi-Fi HTTP tanpa enkripsi (rentan injeksi JS oleh *Evil Twin* jika tanpa WPA2/HTTPS).
6. **Celah PHY & Side-Channel pada `LiFiDecoder` (`Elamrawy2025`, `IoTST2023`, `MarinGarcia2025`):**
   - Celah batas `bit0MaxMs = 310` vs `bit1MinMs = 315` hanya **5 ms**, padahal `loop()` berbagi waktu dengan HTTP LwIP (`IoTST2023`: blok kripto `95–100 ms`), `pollState()` 500 ms tetap berjalan saat transmisi optik, dan CdS LDR memiliki lag fotokonduktif asimetris (`Elamrawy2025`).
   - `playTick()` dan `PIN_LED_YEL` membocorkan durasi setiap bit (0 vs 1) secara akustik dan optik ke seluruh ruangan.

---

## 3. Research Gaps dari Korpus 45 Paper (Peluang Novelty Nyata)

Meskipun implementasi awal memiliki celah, **kombinasi kendala perangkat keras TriVault sendiri** — *(1) browser captive portal tanpa aplikasi/WebCrypto + (2) kartu MIFARE Classic pasif yang CRYPTO1-nya sudah runtuh + (3) sensor LDR 1-bit `LM393 DO` berlag lambat* — membentuk **irisan masalah (trilemma)** yang **belum terpecahkan** di 45 paper yang ditinjau:

| Research Gap di Literatur | Referensi Terkait | Peluang Kontribusi Baru TriVault |
|---|---|---|
| **Gap 1: RFID Anti-Clone Tanpa Silikon PUF / Hash Tag** | `Waqas2025` (PUF), `ServerlessRFID2026` (hash tag), `Courtois2009` (CRYPTO1 runtuh) | Bagaimana membangun *post-compromise containment* + *split-secret at-rest encryption* pada kartu pasif COTS MIFARE Classic tanpa modifikasi perangkat keras? |
| **Gap 2: Unidirectional Screen→LDR OOB + Commit-Before-Reveal** | `Kovacevic2015_FlashingDisplays`, `PasiniVaudenay2006`, `DeVincenzi2025` | Mengadaptasi protokol 3-move Commit-Before-Reveal `PasiniVaudenay2006` untuk kanal optik satu arah (HP→LDR) yang terikat ke token RFID dan diverifikasi formal di ProVerif (`Umarell` + broken-CRYPTO1). |
| **Gap 3: Transmisi SAS Kriptografis Andal pada 1-Bit CdS LDR + Layar Tak Tersinkronisasi** | `Elamrawy2025` (lag LDR), `Hu2013_LightSync`, `MarinGarcia2025` (DoS/Evil Twin), `U2Fi2019` | Protokol *Self-Calibrating Differential Manchester* dengan preambul 3-tepi + *GPIO Interrupt* untuk meniadakan lag CdS LDR, drift 60/120 Hz layar, dan *side-channel* akustik/LED tanpa mengganti sensor LDR. |

---

## 4. Roadmap Novelty Terkuat (100% Feasible di Hardware Saat Ini)

Berdasarkan meta-review terhadap masukan *reviewer pro* (dengan membuang ide yang tidak *feasible* seperti mencampur `K_card` langsung ke `kSession` sisi HP karena HP tidak mengetap kartu MIFARE), berikut **2 jalur novelty utama** yang dapat dijalankan secara bertahap pada hardware yang sama (`1× ESP32 + RC522 + LM393 LDR`):

### Fase 1 — Triage Keamanan Wajib (Prasyarat Sebelum Demo / Paper)
- Tambahkan *commit-before-reveal* sebelum `pkServer` dikirim; blokir `A == P - 1` dan kunci lemah.
- Ganti `SHA-256-CTR` polos dengan **Encrypt-then-MAC (`HMAC-SHA256`)** atau AES-GCM.
- Ganti kunci MIFARE `0xFF..FF` dengan kunci terdiversifikasi per-UID di Block 7 (`HMAC-SHA256(K_master, UID)`).
- Fail-closed jika `mifareWriteBlock4` gagal; batasi `/api/remote_attempt` (hapus reset sesi global); amankan `/api/state` (jangan kirim `docBody` plaintext atau PIN di query URL); matikan `playTick()` dan `PIN_LED_YEL` saat `MODE_WAIT_LIFI`.

### Fase 2 — Jalur Novelty A (Fokus Protokol & Keamanan — Target: *IEEE IoT-J / ACM WiSec*)
**"Post-Compromise Contained Tri-Band Vault for Legacy Broken-Crypto RFID and Unidirectional Optical OOB"**
1. **2-of-2 Split-Secret At-Rest Encryption:** Enkripsi `docBody` di NVS ESP32 menggunakan kunci gabungan `K_data = K_esp XOR K_tag_static` (disimpan di MIFARE Blocks 5–6, sedangkan Block 4 tetap memegang *rolling token*). Jika Flash ESP32 di-*dump* via UART, isi brankas tetap aman tanpa kartu fisik!
2. **Karantina Kloning 3-Percobaan:** Jika autentikasi optik SAS gagal 3× berturut-turut untuk kartu tertentu, kunci sesi dibekukan hingga verifikasi admin—membatasi tebakan SAS 16-bit menjadi maksimal $3 \times 2^{-16}$.
3. **X25519 + 3-Move Unidirectional Pasini-Vaudenay + ProVerif:** Ganti 768-bit DH dengan **X25519** (~40 baris *Montgomery ladder* `BigInt` di `web_ui.h` + validasi titik orde rendah); implementasikan *commitment* 256-bit dari HP sebelum ESP32 mengirim `pkServer` + 16-bit `R_S`; verifikasi formal di **ProVerif** (menggunakan pola `DeVincenzi2025` untuk model Wi-Fi Dolev-Yao + optik `Umarell` + MIFARE pasif).
4. **Cakupan Threat Model Jujur:** Aktifkan WPA2-PSK pada SoftAP (atau nyatakan secara eksplisit asumsi integritas bootstrap JS awal jika memakai captive portal HTTP terbuka).

### Fase 3 — Jalur Novelty B (Fokus Sistem & Physical-Layer — Target: *ACM MobiSys Workshop / MDPI Sensors*)
**"Self-Calibrating Differential Manchester 16-Bit Optical SAS on 1-Bit CdS LDR (`LM393`)"**
1. **Encoding Manchester Diferensial + Preambul Kalibrasi 3-Tepi:** Ganti PWM asimetris (`180 ms` vs `440 ms`) menjadi bit berdurasi seragam (`0 = Gelap→Terang`, `1 = Terang→Gelap`, `T_half ≈ 75 ms` → **16-bit SAS hanya `~2.4–3.2 s`**, lebih cepat dari 8-bit saat ini!). Durasi bit yang identik **menutup total *side-channel* akustik/LED** sekaligus kebal terhadap lag fotokonduktif CdS dan *jitter* 60/120 Hz layar.
2. **Isolasi ISR `GPIO 32`:** Pindahkan pembacaan LDR dari `loop()` ke **Hardware GPIO Interrupt + ring buffer** (`esp_timer_get_time()`) dan jeda `pollState()` JS selama transmisi optik agar bebas dari blokade LwIP/crypto `95–100 ms` (`IoTST2023`).
3. **Evaluasi Empiris Ketat:** Ukur *Bit Error Rate (BER)* & *Frame Decode Rate* lintas layar LCD vs OLED (kecerahan 100%/75%/50% untuk menguji efek PWM dimming), variasi lux ruangan (`50 lx` vs `500 lx` vs `>2000 lx`), sudut & jarak (`0.5–10 cm` dengan/tanpa pelindung kertas/heat-shrink terhadap kebocoran `143 cm` `Zhang2015`), serta di bawah beban trafik Wi-Fi paralel.

---

## 5. Ringkasan Meta-Review atas Masukan Reviewer `Pro`

| Masukan dari `PRO_REVIEWER_FEEDBACK.md` | Verifikasi Mandiri di Kode / PDF | Keputusan Akhir |
|---|---|---|
| MitM `P = 1.0` karena `computeOpticalSas8` tanpa *commit* | **Terverifikasi** (`trivault_esp32.ino:478-510`, `Vaudenay2005`) | **Diterima penuh** — wajib diperbaiki sebelum upgrade panjang SAS |
| `K_card` tidak masuk `kSession`; ide HKDF di HP tidak *feasible* | **Terverifikasi** (`crypto_triband.h:160-167`, HP tak baca RC522) | **Diterima penuh** — diganti menjadi *2-of-2 Split-Secret At-Rest* di ESP32+MIFARE |
| `Kovacevic2015_FlashingDisplays` & 17 paper paywall hilang dari matriks | **Terverifikasi** di `DRAFT_REVIEW.md` §2 | **Diterima penuh** — seluruh 18 paper paywall kini masuk matriks |
| Perbedaan TLS 1.3 vs raw ECDH & mbedTLS vs wolfSSL (`IoTST2023` vs `Gillot2026`) | **Terverifikasi** di `extracted/IoTST2023...` & `Gillot2026...` | **Diterima penuh** — dipisahkan jelas di `LITERATURE_REVIEW_MATRIX.md` |
| `RiveraDourado2024` menguji WebAuthn (bukan WebCrypto) & `ZeroTrustIoT2026` adalah edisi 2023 | **Terverifikasi** di `extracted/RiveraDourado2024...` & `ZeroTrustIoT2026...` | **Diterima penuh** — diperbaiki di matriks |
| Bug `A == P-1`, `handleRemoteAttempt` DoS, `pin=1234`, & `playTick()` side-channel | **Terverifikasi** (`crypto_triband.h:275`, `trivault_esp32.ino:473, 547, 677`) | **Diterima penuh** — masuk daftar *Security Triage* Fase 1 |
