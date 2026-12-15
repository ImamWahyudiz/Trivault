# Panduan Rakit Kabel, Kalibrasi LDR & Naskah Demo TriVault (Jalur A)

**Judul Proyek:** Post-Compromise Contained Tri-Band Physical-Layer Zero-Trust Data Vault (X25519 + 3-Move Commit-Before-Reveal + MIFARE Split-Secret + 8-Bit Li-Fi SAS)

---

## 1. Daftar Komponen (Cukup 1 Breadboard)

1. **ESP32 DevKit V1** (1 buah) + Kabel USB Data
2. **RFID RC522** + Kartu Putih MIFARE Classic 1K & Gantungan Kunci Biru (1 set)
3. **Sensor LDR 3-Pin (LM393 dengan kotak biru potensiometer)** (1 buah)
4. **Active Buzzer** (1 buah)
5. **LED Merah, Kuning, Hijau** (3 buah) + **3 buah Resistor (220 Ω – 330 Ω)**
6. Breadboard & Kabel Jumper

---

## 2. Skema Visual & Tabel Sambungan Kabel

![Skema Visual Rangkaian ESP32](./skema_rangkaian.svg)

> **Tips Merakit:** Buka **[skema_rangkaian.html](./skema_rangkaian.html)** di browser untuk menyorot kabel per modul beserta *checklist* interaktif, atau lihat arsitektur & verifikasi formal di **[README.md](./README.md)**.

> **PERINGATAN TEGANGAN:** Sambungkan **`3.3V` RFID RC522** dan **`VCC` LDR** hanya ke pin **`3V3`** ESP32. **JANGAN ke `5V` / `VIN`!**

| Modul | Pin Modul | Pin ESP32 |
| :--- | :--- | :--- |
| **RFID RC522** | `3.3V`, `GND`, `SDA (SS)`, `SCK`, `MOSI`, `MISO`, `RST` | `3V3`, `GND`, **`GPIO 5`**, **`GPIO 18`**, **`GPIO 23`**, **`GPIO 19`**, **`GPIO 22`** (`IRQ` kosong) |
| **LDR 3-Pin (LM393)** | `VCC`, `GND`, `DO` | `3V3`, `GND`, **`GPIO 32`** |
| **Active Buzzer** | `+` (atau `S`), `-` | **`GPIO 25`**, `GND` *(jika 3-pin KY-012: pin tengah ke `3V3`)* |
| **LED Merah + Resistor** | Kaki Panjang (`+`) via Resistor, Kaki Pendek (`-`) | **`GPIO 26`**, `GND` |
| **LED Kuning + Resistor** | Kaki Panjang (`+`) via Resistor, Kaki Pendek (`-`) | **`GPIO 27`**, `GND` |
| **LED Hijau + Resistor** | Kaki Panjang (`+`) via Resistor, Kaki Pendek (`-`) | **`GPIO 14`**, `GND` |

---

## 3. Cara Compile & Upload Firmware (`trivault_esp32/trivault_esp32.ino`)

### Via `arduino-cli` (PowerShell)
1. Instal core ESP32 & library `MFRC522` (cukup sekali):
   ```powershell
   arduino-cli core update-index
   arduino-cli core install esp32:esp32
   arduino-cli lib install "MFRC522"
   ```
2. Compile & Upload ke port COM ESP32 (cek port dengan `arduino-cli board list`):
   ```powershell
   arduino-cli compile --fqbn esp32:esp32:esp32 ".\trivault_esp32"
   arduino-cli upload -p COM5 --fqbn esp32:esp32:esp32 ".\trivault_esp32"
   ```

### Via Arduino IDE
1. Pasang Board **`esp32`** (*by Espressif Systems*) & Library **`MFRC522`** (*by GithubCommunity*).
2. Buka **`tugas-akhir-iot/trivault_esp32/trivault_esp32.ino`** -> pilih **ESP32 Dev Module** -> klik **Upload (->)**.

---

## 4. Alamat Akses & Kalibrasi 30 Detik Sensor LDR

Setelah tersambung ke Wi-Fi **`TriVault-Node01`**, sistem memisahkan 3 laman berikut (pesan galat dikirim khusus ke laman masing-masing):
- **Portal Pengguna:** `http://192.168.4.1/`
- **Konsol Administrator (`PIN: 1234`):** `http://192.168.4.1/admin`
- **Live Tracker & Packet Sniffer:** `http://192.168.4.1/tracker`

1. Buka **`http://192.168.4.1/admin`**, masuk dengan `PIN: 1234` (otomatis memakai *challenge-response*) -> sub-tab **Kartu & Sensor**.
2. Naikkan kecerahan layar HP ke **100%**.
3. Tutup sensor LDR dengan layar HP warna **Hitam** (jarak 1–2 cm) -> putar baut kotak biru hingga status tertulis **`Gelap`**.
4. Arahkan layar warna **Putih** -> pastikan status langsung berubah menjadi **`Terang`**.

---

## 5. Naskah Demo 4 Adegan di Depan Dosen

### Persiapan (1 Menit)
- Buka **`http://192.168.4.1/admin`** (`PIN: 1234`) -> sub-tab **Kartu & Sensor** -> isi nama pemegang (plus judul & pesan awal opsional) -> klik **`Daftarkan & Segel ke Kartu`** lalu tempel **Kartu Putih MIFARE Classic 1K** dalam 45 detik (ESP32 menulis Block 4 *rolling key*, Blocks 5–6 kunci privat ECIES `sk_card`, dan Block 7 *diversified Key A/B*).
- Buka **`http://192.168.4.1/tracker`** di laptop agar dosen melihat status perangkat, tangkapan paket **X25519 3-Move Commit-Before-Reveal**, *ciphertext*, dan audit keamanan secara langsung.
- Buka **`http://192.168.4.1/`** di HP pengguna untuk demo pembukaan arsip.

### Urutan Presentasi
1. **Adegan 1 — Serangan Sadap & Anti-DoS Jarak Jauh**
   - Klik **`Buka Isi Dokumen`** di HP tanpa tap kartu fisik -> ditolak (HTTP 403), tercatat di Log Audit, dan tidak mengganggu sesi perangkat lain yang sedang berjalan.
2. **Adegan 2 — Serangan Kartu Kloningan & Karantina 3x**
   - Tempel kartu asing atau kartu kloningan lama (kunci Block 4 basi / kunci pabrik `FF..FF`) -> Alarm berbunyi! Pada percobaan kloning ke-3, kartu otomatis masuk **`KARANTINA`** permanen hingga dibuka Admin.
3. **Adegan 3 — Serangan Dead-Zone / MitM Optik**
   - Tap kartu asli -> jalankan **`Mulai Handshake X25519`** -> sorot LDR dengan senter acak / pulsa *dead-zone* (`271–439 ms`) -> ditolak **`Pola Cahaya Tidak Valid` / `Optical SAS Mismatch`** (LED Kuning tetap stabil tanpa membocorkan bit).
4. **Adegan 4 — Pembukaan Sah Tri-Band + Split-Secret**
   - Tap **Kartu Putih** -> **`Mulai Handshake X25519`** (3-Move Commit-Before-Reveal) -> **`Pindai 8-Bit SAS Layar`** (`920 ms SYNC` + 8 bit `160/560 ms`) -> **LED Hijau + Nada Sukses** -> dokumen terdekripsi lokal di HP dengan kode unik sesi **`TV-XXXX-XXXX`**, sementara tab **Packet Sniffer** hanya menampilkan *ciphertext* SHA-256-CTR.
