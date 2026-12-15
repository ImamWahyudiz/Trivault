#ifndef LIFI_PROTOCOL_H
#define LIFI_PROTOCOL_H

#include <stdint.h>

// ============================================================================
// Protokol Visible Light Communication (Li-Fi PWM) — Layar HP ke Sensor LDR
// ----------------------------------------------------------------------------
// Urutan Frame Transmisi Layar HP (8-Bit Optical SAS Anti-MitM, 170 ms Guard Band):
//   1. PRE_DARK   : 450 ms Hitam (#000000) -> Menutup cahaya ruangan
//   2. SYNC_PULSE : 920 ms Putih (#FFFFFF) -> Penanda awal frame (valid: 780..1150 ms)
//   3. GAP        : 240 ms Hitam (#000000)
//   4. 8x BIT     : MSB ke LSB (bit 7..0), masing-masing diikuti GAP 240 ms Hitam:
//        - Bit 0  : 160 ms Putih (valid: 60..270 ms)
//        - Dead   : 271..439 ms (ditolak LIFI_ERR_SPOOF, guard band 170 ms)
//        - Bit 1  : 560 ms Putih (valid: 440..760 ms)
// ============================================================================

enum LiFiState : uint8_t {
  LIFI_IDLE = 0,
  LIFI_WAIT_DARK,
  LIFI_WAIT_SYNC,
  LIFI_IN_SYNC,
  LIFI_IN_GAP,
  LIFI_IN_BIT,
  LIFI_SUCCESS,
  LIFI_ERR_TIMEOUT,
  LIFI_ERR_MISMATCH,
  LIFI_ERR_SPOOF
};

enum LiFiEvent : uint8_t {
  LIFI_EVT_NONE = 0,
  LIFI_EVT_SYNC_OK,
  LIFI_EVT_BIT_READ,
  LIFI_EVT_VERIFIED,
  LIFI_EVT_FAILED
};

struct LiFiConfig {
  uint32_t debounceMs      = 18;
  uint32_t preDarkMinMs    = 90;
  uint32_t syncMinMs       = 780;
  uint32_t syncMaxMs       = 1150;
  uint32_t bit0MinMs       = 60;
  uint32_t bit0MaxMs       = 270;
  uint32_t bit1MinMs       = 440;
  uint32_t bit1MaxMs       = 760;
  uint32_t gapMaxMs        = 750;
  uint8_t  totalBits       = 8;
  uint8_t  maxNoiseGlints  = 6;
};

class LiFiDecoder {
public:
  LiFiConfig cfg;

  LiFiDecoder() { reset(); }

  void reset() {
    state_ = LIFI_IDLE;
    expectedToken_ = 0;
    receivedToken_ = 0;
    bitsRead_ = 0;
    noiseGlints_ = 0;
    armedAtMs_ = 0;
    deadlineMs_ = 0;
    stateEnteredMs_ = 0;
    rawBright_ = false;
    stableBright_ = false;
    lastRawChangeMs_ = 0;
    lastPulseMs_ = 0;
  }

  void arm(uint8_t expected8BitSas, uint32_t nowMs, uint32_t timeoutMs = 25000, bool currentBright = true) {
    reset();
    expectedToken_ = expected8BitSas;
    if (expectedToken_ == 0) expectedToken_ = 0xA5; // Hindari 00000000
    armedAtMs_ = nowMs;
    deadlineMs_ = nowMs + timeoutMs;
    rawBright_ = currentBright;
    stableBright_ = currentBright;
    lastRawChangeMs_ = nowMs;
    stateEnteredMs_ = nowMs;
    state_ = currentBright ? LIFI_WAIT_DARK : LIFI_WAIT_SYNC;
  }

  bool isActive() const {
    return state_ == LIFI_WAIT_DARK || state_ == LIFI_WAIT_SYNC ||
           state_ == LIFI_IN_SYNC   || state_ == LIFI_IN_GAP   ||
           state_ == LIFI_IN_BIT;
  }

  LiFiState state() const { return state_; }
  uint8_t expectedToken() const { return expectedToken_; }
  uint8_t receivedToken() const { return receivedToken_; }
  uint8_t bitsRead() const { return bitsRead_; }
  uint32_t lastPulseMs() const { return lastPulseMs_; }

  uint32_t remainingMs(uint32_t nowMs) const {
    if (!isActive() || nowMs >= deadlineMs_) return 0;
    return deadlineMs_ - nowMs;
  }

  // Dipanggil di setiap iterasi loop() dengan status terang/gelap sensor LDR
  LiFiEvent update(bool isBrightRaw, uint32_t nowMs) {
    if (!isActive()) return LIFI_EVT_NONE;

    // Cek batas waktu jendela optik sejak tap RFID
    if (nowMs >= deadlineMs_) {
      state_ = LIFI_ERR_TIMEOUT;
      return LIFI_EVT_FAILED;
    }

    // Filter debounce digital agar transisi komparator LM393 bersih
    if (isBrightRaw != rawBright_) {
      rawBright_ = isBrightRaw;
      lastRawChangeMs_ = nowMs;
    }

    bool prevBright = stableBright_;
    if ((nowMs - lastRawChangeMs_) >= cfg.debounceMs && stableBright_ != rawBright_) {
      stableBright_ = rawBright_;
    }

    bool risingBright = (!prevBright && stableBright_);
    bool fallingDark  = (prevBright && !stableBright_);
    uint32_t elapsed  = nowMs - stateEnteredMs_;

    switch (state_) {
      case LIFI_WAIT_DARK:
        if (!stableBright_) {
          // Mulai hitung durasi gelap stabil setelah layar HP menutup sensor
          if (fallingDark) {
            stateEnteredMs_ = nowMs;
          } else if (elapsed >= cfg.preDarkMinMs) {
            state_ = LIFI_WAIT_SYNC;
            stateEnteredMs_ = nowMs;
          }
        } else {
          stateEnteredMs_ = nowMs;
        }
        break;

      case LIFI_WAIT_SYNC:
        if (risingBright) {
          state_ = LIFI_IN_SYNC;
          stateEnteredMs_ = nowMs;
        }
        break;

      case LIFI_IN_SYNC:
        if (fallingDark) {
          lastPulseMs_ = elapsed;
          if (elapsed >= cfg.syncMinMs && elapsed <= cfg.syncMaxMs) {
            bitsRead_ = 0;
            receivedToken_ = 0;
            if (deadlineMs_ < nowMs + 10000) deadlineMs_ = nowMs + 10000;
            state_ = LIFI_IN_GAP;
            stateEnteredMs_ = nowMs;
            return LIFI_EVT_SYNC_OK;
          } else {
            // Abaikan bocor cahaya singkat saat memposisikan HP, tapi catat jika berulang (indikasi senter acak)
            noiseGlints_++;
            if (noiseGlints_ >= cfg.maxNoiseGlints) {
              state_ = LIFI_ERR_SPOOF;
              return LIFI_EVT_FAILED;
            }
            state_ = LIFI_WAIT_SYNC;
            stateEnteredMs_ = nowMs;
          }
        } else if (elapsed > cfg.syncMaxMs + 250) {
          // Layar diangkat kembali / terkena lampu terus-menerus -> tunggu gelap ulang
          noiseGlints_++;
          if (noiseGlints_ >= cfg.maxNoiseGlints) {
            state_ = LIFI_ERR_SPOOF;
            return LIFI_EVT_FAILED;
          }
          state_ = LIFI_WAIT_DARK;
          stateEnteredMs_ = nowMs;
        }
        break;

      case LIFI_IN_GAP:
        if (risingBright) {
          state_ = LIFI_IN_BIT;
          stateEnteredMs_ = nowMs;
        } else if (elapsed > cfg.gapMaxMs) {
          // Terputus di tengah frame setelah SYNC
          state_ = LIFI_ERR_SPOOF;
          return LIFI_EVT_FAILED;
        }
        break;

      case LIFI_IN_BIT:
        if (fallingDark) {
          lastPulseMs_ = elapsed;
          uint8_t bitVal = 0;
          if (elapsed >= cfg.bit0MinMs && elapsed <= cfg.bit0MaxMs) {
            bitVal = 0;
          } else if (elapsed >= cfg.bit1MinMs && elapsed <= cfg.bit1MaxMs) {
            bitVal = 1;
          } else {
            state_ = LIFI_ERR_SPOOF;
            return LIFI_EVT_FAILED;
          }

          receivedToken_ = (uint8_t)((receivedToken_ << 1) | bitVal);
          bitsRead_++;

          if (bitsRead_ >= cfg.totalBits) {
            if (receivedToken_ == expectedToken_) {
              state_ = LIFI_SUCCESS;
              return LIFI_EVT_VERIFIED;
            } else {
              state_ = LIFI_ERR_MISMATCH;
              return LIFI_EVT_FAILED;
            }
          } else {
            state_ = LIFI_IN_GAP;
            stateEnteredMs_ = nowMs;
            return LIFI_EVT_BIT_READ;
          }
        } else if (elapsed > cfg.bit1MaxMs + 150) {
          state_ = LIFI_ERR_SPOOF;
          return LIFI_EVT_FAILED;
        }
        break;

      default:
        break;
    }

    return LIFI_EVT_NONE;
  }

private:
  LiFiState state_;
  uint8_t   expectedToken_;
  uint8_t   receivedToken_;
  uint8_t   bitsRead_;
  uint8_t   noiseGlints_;
  uint32_t  armedAtMs_;
  uint32_t  deadlineMs_;
  uint32_t  stateEnteredMs_;
  uint32_t  lastRawChangeMs_;
  uint32_t  lastPulseMs_;
  bool      rawBright_;
  bool      stableBright_;
};

#endif // LIFI_PROTOCOL_H
