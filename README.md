# Tugas Akhir IoT Komputasi Bergerak — TriVault (Jalur A): Post-Compromise Contained Tri-Band Zero-Trust Data Vault

Sistem keamanan pertukaran data & kunci lokal (*air-gapped*) pada **1 buah ESP32** yang menggabungkan **tiga spektrum gelombang elektromagnetik** dengan penguatan protokol formal **Jalur A (Target IEEE IoT-J / ACM WiSec)**:

1. **Kanal 1 — RFID `13.56 MHz` (MIFARE Sektor 1 Terdiversifikasi + Split-Secret + Karantina 3x)**
   - **Block 4**: *Single-Tap Dual-Slot Rolling Key* 128-bit (`activeKey` + `pendingKey`) dengan **Strict Write-Failure Abort** (jika kartu terangkat sebelum rotasi selesai, sesi langsung dibatalkan).
   - **Blocks 5–6**: Menyimpan bagian kedua rahasia **2-of-2 Split-Secret At-Rest (`M_card`)**, sementara Flash NVS ESP32 hanya menyimpan `M_nvs = K_master XOR M_card` dan `docCipherNvs`. Jika chip Flash ESP32 di-*dump*, penyerang tetap tidak memperoleh *plaintext* dokumen!
   - **Block 7**: Kunci Sektor 1 (`Key A / Key B`) terdiversifikasi unik per UID kartu menggunakan `masterSalt` (menolak kunci pabrik `0xFF..FF`).
   - **Karantina Kloning 3x**: 3 kali percobaan memakai kartu kloningan/basi otomatis mengunci kartu ke status **`KARANTINA`** di NVS hingga dibuka Admin.

2. **Kanal 2 — Wi-Fi `2.4 GHz` SoftAP (`TriVault-Node01`, `192.168.4.1`)**
   - **Tiga Halaman Terpisah**: Portal Pengguna (`http://192.168.4.1/`), Konsol Administrator (`http://192.168.4.1/admin`), dan Live Tracker & Packet Sniffer (`http://192.168.4.1/tracker`), dengan perutean pesan galat terisolasi ke laman masing-masing.
   - **RFC 7748 X25519 (Constant-Time Ladder)** menggantikan 768-bit MODP DH, lengkap dengan penolakan titik kurva berorde rendah (*all-zero shared secret*).
   - **3-Move Unidirectional Commit-Before-Reveal (Pasini–Vaudenay 2006)**: Client mengirim `Commit = SHA-256("COMMIT" || PK_C || R_C)` sebelum menerima `(PK_S, R_S)`, lalu membuka `R_C` sebelum `SAS_8` dihitung — menutup peluang MitM deterministik 256-percobaan.
   - **True Tri-Band Key Binding**: Kunci sesi transport mengikat ketiga kanal (`K_session = SHA-256("TRIBAND" || K_x25519 || cardBind || R_C || R_S)`).
   - **Anti-DoS & Challenge-Response Admin Auth**: Endpoint publik tidak bisa mereset sesi aktif, dan autentikasi Admin memakai *challenge-response* + header `X-Admin-Token` (tanpa PIN polos di URL maupun *plaintext* dokumen di `/api/state`).

3. **Kanal 3 — Li-Fi Cahaya Layar HP ke Sensor LDR (`GPIO 32`, 8-Bit Optical SAS)**
   - **170 ms PHY Guard Band**: `SYNC = 920 ms` (`780..1150 ms`), `Bit 0 = 160 ms` (`60..270 ms`), *dead-zone* `271–439 ms` ditolak sebagai `LIFI_ERR_SPOOF`, `Bit 1 = 560 ms` (`440..760 ms`), menyerap *jitter* Wi-Fi/kripto ESP32 dan lag CdS LDR.
   - **Side-Channel Muted**: Selama jendela baca optik aktif, bunyi `playTick()` per-bit dinonaktifkan dan LED Kuning tetap menyala stabil (tidak memantulkan status terang/gelap sensor).

---

## Navigasi Cepat File Proyek

| File / Dokumen | Fungsi |
| :--- | :--- |
| **[skema_rangkaian.html](./skema_rangkaian.html)** | **Penjelajah Kabel Interaktif & Checklist 17 Kabel** (filter sorotan per modul di browser) |
| **[skema_rangkaian.svg](./skema_rangkaian.svg)** | Gambar vektor skema pengkabelan ESP32 resolusi tinggi (siap untuk laporan/slide) |
| **[simulator/index.html](./simulator/index.html)** | **Simulator TriVault Jalur A** (X25519 3-Move CBR, Flash Dump ESP32, Karantina 3x, 170 ms Guard Band, & Live Wi-Fi Sniffer) |
| **[PANDUAN_RAKIT_DAN_DEMO.md](./PANDUAN_RAKIT_DAN_DEMO.md)** | Tabel pin-ke-pin, kalibrasi 30 detik LDR, setup `arduino-cli` / Arduino IDE, & naskah demo 4 adegan |
| **[trivault_esp32/trivault_esp32.ino](./trivault_esp32/trivault_esp32.ino)** | Firmware utama ESP32 (MIFARE Blocks 4–7 + X25519 3-Move CBR + Split-Secret + Captive Portal) |
| **[trivault_esp32/crypto_triband.h](./trivault_esp32/crypto_triband.h)** | Modul kriptografi RFC 7748 X25519, 3-Move CBR, SHA-256-CTR, Split-Secret XOR, & Diversified MIFARE Keys |
| **[trivault_esp32/lifi_protocol.h](./trivault_esp32/lifi_protocol.h)** | *State machine* dekoder pulsa optik PWM 8-bit SAS dengan 170 ms *guard band* |
| **[trivault_esp32/web_ui.h](./trivault_esp32/web_ui.h)** | Antarmuka web `PROGMEM` (*offline*) dengan Pure-JS X25519, CBR, Packet Sniffer, & Admin Challenge-Response |
| **[proverif/trivault_protocol.pv](./proverif/trivault_protocol.pv)** | Model verifikasi formal ProVerif (*secrecy* & *injective authentication*) |

---

## Skema Visual Rangkaian ESP32

> **Peringatan Tegangan:** Sambungkan daya **RFID RC522 (`3.3V`)** dan **Sensor LDR (`VCC`)** hanya ke pin **`3V3`** pada ESP32. **JANGAN** sambungkan ke `VIN` / `5V`!

![Skema Visual Rangkaian ESP32 TriVault](./skema_rangkaian.svg)

Buka **[skema_rangkaian.html](./skema_rangkaian.html)** di browser untuk menyorot jalur kabel per modul satu per satu sambil mencentang daftar kabel.
