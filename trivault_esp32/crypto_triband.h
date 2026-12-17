#ifndef CRYPTO_TRIBAND_H
#define CRYPTO_TRIBAND_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// ============================================================================
// Post-Compromise Contained Tri-Band Cryptography Module (Jalur A)
// - RFC 7748 X25519 Elliptic Curve Diffie-Hellman (Constant-Time Ladder)
// - Pasini-Vaudenay (2006) 3-Move Unidirectional Commit-Before-Reveal SAS_8
// - FIPS 180-4 SHA-256 + SHA-256-CTR + Challenge-Response Admin Proof
// - 2-of-2 Split-Secret At-Rest (NVS Flash XOR MIFARE Blocks 5-6)
// - Diversified MIFARE Classic Sector 1 Key A/B Derivation (Block 7)
// - Single-Tap Dual-Slot Rolling Key + 3-Strike Clone Quarantine
// ============================================================================

static constexpr size_t X25519_BYTES = 32;
static constexpr uint8_t MAX_CLONE_STRIKES = 3;

// -------------------- UTILITAS KONSTAN-WAKTU & HEX --------------------
inline bool ctEqual(const uint8_t* a, const uint8_t* b, size_t len) {
  uint8_t diff = 0;
  for (size_t i = 0; i < len; i++) diff |= (uint8_t)(a[i] ^ b[i]);
  return diff == 0;
}

inline bool ctIsAllZero(const uint8_t* a, size_t len) {
  uint8_t acc = 0;
  for (size_t i = 0; i < len; i++) acc |= a[i];
  return acc == 0;
}

inline void secureZero(void* ptr, size_t len) {
  volatile uint8_t* p = (volatile uint8_t*)ptr;
  while (len--) *p++ = 0;
}

inline void bytesToHex(const uint8_t* in, size_t len, char* outHex) {
  static const char lut[] = "0123456789ABCDEF";
  for (size_t i = 0; i < len; i++) {
    outHex[i * 2]     = lut[(in[i] >> 4) & 0x0F];
    outHex[i * 2 + 1] = lut[in[i] & 0x0F];
  }
  outHex[len * 2] = '\0';
}

inline int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

inline bool hexToBytes(const char* hex, uint8_t* out, size_t expectedBytes) {
  if (!hex || strlen(hex) != expectedBytes * 2) return false;
  for (size_t i = 0; i < expectedBytes; i++) {
    int hi = hexVal(hex[i * 2]);
    int lo = hexVal(hex[i * 2 + 1]);
    if (hi < 0 || lo < 0) return false;
    out[i] = (uint8_t)((hi << 4) | lo);
  }
  return true;
}

// -------------------- FIPS 180-4 SHA-256 --------------------
struct Sha256Ctx {
  uint32_t state[8];
  uint64_t bitLen;
  uint8_t  buf[64];
  size_t   bufLen;
};

inline uint32_t shaRoR(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

inline void sha256Transform(Sha256Ctx& ctx, const uint8_t block[64]) {
  static const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
  };
  uint32_t w[64];
  for (int i = 0; i < 16; i++) {
    w[i] = ((uint32_t)block[i * 4] << 24) | ((uint32_t)block[i * 4 + 1] << 16) |
           ((uint32_t)block[i * 4 + 2] << 8) | ((uint32_t)block[i * 4 + 3]);
  }
  for (int i = 16; i < 64; i++) {
    uint32_t s0 = shaRoR(w[i - 15], 7) ^ shaRoR(w[i - 15], 18) ^ (w[i - 15] >> 3);
    uint32_t s1 = shaRoR(w[i - 2], 17) ^ shaRoR(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  uint32_t a = ctx.state[0], b = ctx.state[1], c = ctx.state[2], d = ctx.state[3];
  uint32_t e = ctx.state[4], f = ctx.state[5], g = ctx.state[6], h = ctx.state[7];
  for (int i = 0; i < 64; i++) {
    uint32_t S1 = shaRoR(e, 6) ^ shaRoR(e, 11) ^ shaRoR(e, 25);
    uint32_t ch = (e & f) ^ ((~e) & g);
    uint32_t t1 = h + S1 + ch + K[i] + w[i];
    uint32_t S0 = shaRoR(a, 2) ^ shaRoR(a, 13) ^ shaRoR(a, 22);
    uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
    uint32_t t2 = S0 + maj;
    h = g; g = f; f = e; e = d + t1;
    d = c; c = b; b = a; a = t1 + t2;
  }
  ctx.state[0] += a; ctx.state[1] += b; ctx.state[2] += c; ctx.state[3] += d;
  ctx.state[4] += e; ctx.state[5] += f; ctx.state[6] += g; ctx.state[7] += h;
}

inline void sha256Init(Sha256Ctx& ctx) {
  ctx.state[0] = 0x6a09e667; ctx.state[1] = 0xbb67ae85; ctx.state[2] = 0x3c6ef372; ctx.state[3] = 0xa54ff53a;
  ctx.state[4] = 0x510e527f; ctx.state[5] = 0x9b05688c; ctx.state[6] = 0x1f83d9ab; ctx.state[7] = 0x5be0cd19;
  ctx.bitLen = 0;
  ctx.bufLen = 0;
}

inline void sha256Update(Sha256Ctx& ctx, const uint8_t* data, size_t len) {
  for (size_t i = 0; i < len; i++) {
    ctx.buf[ctx.bufLen++] = data[i];
    if (ctx.bufLen == 64) {
      sha256Transform(ctx, ctx.buf);
      ctx.bitLen += 512;
      ctx.bufLen = 0;
    }
  }
}

inline void sha256Final(Sha256Ctx& ctx, uint8_t out[32]) {
  ctx.bitLen += (uint64_t)ctx.bufLen * 8;
  ctx.buf[ctx.bufLen++] = 0x80;
  if (ctx.bufLen > 56) {
    while (ctx.bufLen < 64) ctx.buf[ctx.bufLen++] = 0;
    sha256Transform(ctx, ctx.buf);
    ctx.bufLen = 0;
  }
  while (ctx.bufLen < 56) ctx.buf[ctx.bufLen++] = 0;
  for (int i = 7; i >= 0; i--) ctx.buf[ctx.bufLen++] = (uint8_t)(ctx.bitLen >> (i * 8));
  sha256Transform(ctx, ctx.buf);
  for (int i = 0; i < 8; i++) {
    out[i * 4]     = (uint8_t)(ctx.state[i] >> 24);
    out[i * 4 + 1] = (uint8_t)(ctx.state[i] >> 16);
    out[i * 4 + 2] = (uint8_t)(ctx.state[i] >> 8);
    out[i * 4 + 3] = (uint8_t)(ctx.state[i]);
  }
}

// -------------------- RFC 7748 X25519 (CONSTANT-TIME TWEETNACL-STYLE) --------------------
typedef int64_t fe25519[16];

inline void feCarry(fe25519 o) {
  for (int i = 0; i < 16; i++) {
    o[i] += (1LL << 16);
    int64_t c = o[i] >> 16;
    o[(i + 1) * (i < 15)] += c - 1 + 37 * (c - 1) * (i == 15);
    o[i] -= c << 16;
  }
}

inline void feSel(fe25519 p, fe25519 q, int b) {
  int64_t c = ~(b - 1);
  for (int i = 0; i < 16; i++) {
    int64_t t = c & (p[i] ^ q[i]);
    p[i] ^= t;
    q[i] ^= t;
  }
}

inline void feUnpack(fe25519 o, const uint8_t n[32]) {
  for (int i = 0; i < 16; i++) o[i] = n[2 * i] + ((int64_t)n[2 * i + 1] << 8);
  o[15] &= 0x7FFF;
}

inline void fePack(uint8_t o[32], const fe25519 n) {
  fe25519 t, m;
  for (int i = 0; i < 16; i++) t[i] = n[i];
  feCarry(t); feCarry(t); feCarry(t);
  for (int j = 0; j < 2; j++) {
    m[0] = t[0] - 0xFFED;
    for (int i = 1; i < 15; i++) {
      m[i] = t[i] - 0xFFFF - ((m[i - 1] >> 16) & 1);
      m[i - 1] &= 0xFFFF;
    }
    m[15] = t[15] - 0x7FFF - ((m[14] >> 16) & 1);
    int b = (int)((m[15] >> 16) & 1);
    m[14] &= 0xFFFF;
    feSel(t, m, 1 - b);
  }
  for (int i = 0; i < 16; i++) {
    o[2 * i]     = (uint8_t)(t[i] & 0xFF);
    o[2 * i + 1] = (uint8_t)(t[i] >> 8);
  }
}

inline void feAdd(fe25519 o, const fe25519 a, const fe25519 b) { for (int i = 0; i < 16; i++) o[i] = a[i] + b[i]; }
inline void feSub(fe25519 o, const fe25519 a, const fe25519 b) { for (int i = 0; i < 16; i++) o[i] = a[i] - b[i]; }

inline void feMul(fe25519 o, const fe25519 a, const fe25519 b) {
  int64_t t[31] = {0};
  for (int i = 0; i < 16; i++)
    for (int j = 0; j < 16; j++) t[i + j] += a[i] * b[j];
  for (int i = 0; i < 15; i++) t[i] += 38 * t[i + 16];
  for (int i = 0; i < 16; i++) o[i] = t[i];
  feCarry(o); feCarry(o);
}

inline void feSqr(fe25519 o, const fe25519 a) { feMul(o, a, a); }

inline void feInv(fe25519 o, const fe25519 i) {
  fe25519 c;
  for (int a = 0; a < 16; a++) c[a] = i[a];
  for (int a = 253; a >= 0; a--) {
    feSqr(c, c);
    if (a != 2 && a != 4) feMul(c, c, i);
  }
  for (int a = 0; a < 16; a++) o[a] = c[a];
}

// Mengembalikan false jika shared secret all-zero (penolakan low-order point RFC 7748)
inline bool x25519ScalarMult(uint8_t out[32], const uint8_t scalar[32], const uint8_t uIn[32]) {
  static const fe25519 k121665 = { 0xDB41, 1, 0,0,0,0,0,0,0,0,0,0,0,0,0,0 };
  uint8_t z[32];
  memcpy(z, scalar, 32);
  z[0]  &= 248;
  z[31] &= 127;
  z[31] |= 64;

  fe25519 x, a, b, c, d, e, f;
  feUnpack(x, uIn);
  for (int i = 0; i < 16; i++) { a[i] = 0; b[i] = x[i]; c[i] = 0; d[i] = 0; }
  a[0] = 1; d[0] = 1;

  for (int i = 254; i >= 0; i--) {
    int r = (z[i >> 3] >> (i & 7)) & 1;
    feSel(a, b, r); feSel(c, d, r);
    feAdd(e, a, c); feSub(a, a, c);
    feAdd(c, b, d); feSub(b, b, d);
    feSqr(d, e);    feSqr(f, a);
    feMul(a, c, a); feMul(c, b, e);
    feAdd(e, a, c); feSub(a, a, c);
    feSqr(b, a);    feSub(c, d, f);
    feMul(a, c, k121665); feAdd(a, a, d);
    feMul(c, c, a); feMul(a, d, f);
    feMul(d, b, x); feSqr(b, e);
    feSel(a, b, r); feSel(c, d, r);
  }
  feInv(c, c);
  feMul(a, a, c);
  fePack(out, a);
  secureZero(z, sizeof(z));
  return !ctIsAllZero(out, 32);
}

inline bool x25519PublicKey(uint8_t pubOut[32], const uint8_t priv[32]) {
  static const uint8_t base9[32] = { 9 };
  return x25519ScalarMult(pubOut, priv, base9);
}

// -------------------- 3-MOVE COMMIT-BEFORE-REVEAL & TRI-BAND KDF --------------------
inline void computeClientCommitment(const uint8_t pkClient[32], const uint8_t rc[16], uint8_t outCommit[32]) {
  Sha256Ctx ctx;
  sha256Init(ctx);
  const char* tag = "COMMIT";
  sha256Update(ctx, (const uint8_t*)tag, 6);
  sha256Update(ctx, pkClient, 32);
  sha256Update(ctx, rc, 16);
  sha256Final(ctx, outCommit);
}

// SAS_8 terikat pada pasangan kunci X25519 + Nonce Commit-Before-Reveal (R_C, R_S) + UID kartu
inline uint8_t computeCommittedSas8(
  const uint8_t pkClient[32],
  const uint8_t pkServer[32],
  const uint8_t rc[16],
  const uint8_t rs[16],
  const char* uidStr
) {
  Sha256Ctx ctx;
  sha256Init(ctx);
  const char* tag = "SAS8";
  sha256Update(ctx, (const uint8_t*)tag, 4);
  sha256Update(ctx, pkClient, 32);
  sha256Update(ctx, pkServer, 32);
  sha256Update(ctx, rc, 16);
  sha256Update(ctx, rs, 16);
  sha256Update(ctx, (const uint8_t*)uidStr, strlen(uidStr));
  uint8_t digest[32];
  sha256Final(ctx, digest);
  return (digest[0] == 0x00) ? 0xA5 : digest[0];
}

// Komitmen kartu (mengikat K_card Block 4 + M_card Blocks 5-6 ke dalam kunci transport!)
inline void computeCardBinding(const uint8_t kCard[16], const uint8_t mCard[32], uint8_t outCardBind[32]) {
  Sha256Ctx ctx;
  sha256Init(ctx);
  const char* tag = "CARD";
  sha256Update(ctx, (const uint8_t*)tag, 4);
  sha256Update(ctx, kCard, 16);
  sha256Update(ctx, mCard, 32);
  sha256Final(ctx, outCardBind);
}

// Kunci sesi Tri-Band sejati: K_session = SHA-256("TRIBAND" || K_x25519 || cardBind || R_C || R_S)
inline void deriveTriBandSessionKey(
  const uint8_t kX25519[32],
  const uint8_t cardBind[32],
  const uint8_t rc[16],
  const uint8_t rs[16],
  uint8_t outKey[32]
) {
  Sha256Ctx ctx;
  sha256Init(ctx);
  const char* tag = "TRIBAND";
  sha256Update(ctx, (const uint8_t*)tag, 7);
  sha256Update(ctx, kX25519, 32);
  sha256Update(ctx, cardBind, 32);
  sha256Update(ctx, rc, 16);
  sha256Update(ctx, rs, 16);
  sha256Final(ctx, outKey);
}

// -------------------- 2-OF-2 SPLIT-SECRET AT-REST (NVS XOR MIFARE BLOCKS 5-6) --------------------
inline void xor32(const uint8_t a[32], const uint8_t b[32], uint8_t out[32]) {
  for (int i = 0; i < 32; i++) out[i] = (uint8_t)(a[i] ^ b[i]);
}

// Diversifikasi Kunci Sektor 1 MIFARE Classic (Block 7): KeyA & KeyB unik per kartu!
inline void deriveDiversifiedMifareKeys(
  const uint8_t masterSalt[16],
  const char* uidStr,
  uint8_t outKeyA[6],
  uint8_t outKeyB[6]
) {
  Sha256Ctx ctx;
  sha256Init(ctx);
  const char* tag = "MF_SEC1";
  sha256Update(ctx, (const uint8_t*)tag, 7);
  sha256Update(ctx, masterSalt, 16);
  sha256Update(ctx, (const uint8_t*)uidStr, strlen(uidStr));
  uint8_t dig[32];
  sha256Final(ctx, dig);
  memcpy(outKeyA, dig, 6);
  memcpy(outKeyB, dig + 6, 6);
}

// -------------------- HMAC-SHA256 & PER-CARD ECIES SEALED BOX AT-REST --------------------
inline void hmacSha256(
  const uint8_t key[32],
  const uint8_t* data,
  size_t len,
  uint8_t outTag[32]
) {
  uint8_t ipad[64], opad[64];
  for (int i = 0; i < 32; i++) {
    ipad[i] = (uint8_t)(key[i] ^ 0x36);
    opad[i] = (uint8_t)(key[i] ^ 0x5C);
  }
  for (int i = 32; i < 64; i++) {
    ipad[i] = 0x36;
    opad[i] = 0x5C;
  }
  Sha256Ctx inner;
  sha256Init(inner);
  sha256Update(inner, ipad, 64);
  sha256Update(inner, data, len);
  uint8_t innerHash[32];
  sha256Final(inner, innerHash);

  Sha256Ctx outer;
  sha256Init(outer);
  sha256Update(outer, opad, 64);
  sha256Update(outer, innerHash, 32);
  sha256Final(outer, outTag);
  secureZero(ipad, sizeof(ipad));
  secureZero(opad, sizeof(opad));
  secureZero(innerHash, sizeof(innerHash));
}

// K_atrest = SHA-256("ATREST" || X25519(e_priv, PK_card) || K_nvs_pepper || UID)
// Lalu dipisah menjadi K_enc = SHA-256("ENC" || K_atrest) dan K_mac = SHA-256("MAC" || K_atrest)
inline void deriveAtRestEciesKeys(
  const uint8_t shared[32],
  const uint8_t nvsPepper[32],
  const char* uidStr,
  uint8_t outEncKey[32],
  uint8_t outMacKey[32]
) {
  Sha256Ctx ctx;
  sha256Init(ctx);
  const char* tag = "ATREST";
  sha256Update(ctx, (const uint8_t*)tag, 6);
  sha256Update(ctx, shared, 32);
  sha256Update(ctx, nvsPepper, 32);
  sha256Update(ctx, (const uint8_t*)uidStr, strlen(uidStr));
  uint8_t kAtRest[32];
  sha256Final(ctx, kAtRest);

  Sha256Ctx cEnc;
  sha256Init(cEnc);
  const char* tEnc = "ENC";
  sha256Update(cEnc, (const uint8_t*)tEnc, 3);
  sha256Update(cEnc, kAtRest, 32);
  sha256Final(cEnc, outEncKey);

  Sha256Ctx cMac;
  sha256Init(cMac);
  const char* tMac = "MAC";
  sha256Update(cMac, (const uint8_t*)tMac, 3);
  sha256Update(cMac, kAtRest, 32);
  sha256Final(cMac, outMacKey);

  secureZero(kAtRest, sizeof(kAtRest));
}

inline void computeSealedBoxMac(
  const uint8_t macKey[32],
  const uint8_t ePub[32],
  const uint8_t nonce[16],
  const uint8_t* cipher,
  size_t len,
  uint8_t outTag[32]
) {
  uint8_t ipad[64], opad[64];
  for (int i = 0; i < 32; i++) { ipad[i] = macKey[i] ^ 0x36; opad[i] = macKey[i] ^ 0x5C; }
  for (int i = 32; i < 64; i++) { ipad[i] = 0x36; opad[i] = 0x5C; }

  Sha256Ctx inner;
  sha256Init(inner);
  sha256Update(inner, ipad, 64);
  sha256Update(inner, ePub, 32);
  sha256Update(inner, nonce, 16);
  sha256Update(inner, cipher, len);
  uint8_t innerHash[32];
  sha256Final(inner, innerHash);

  Sha256Ctx outer;
  sha256Init(outer);
  sha256Update(outer, opad, 64);
  sha256Update(outer, innerHash, 32);
  sha256Final(outer, outTag);
  secureZero(ipad, sizeof(ipad));
  secureZero(opad, sizeof(opad));
  secureZero(innerHash, sizeof(innerHash));
}

inline void sha256CtrXor(
  const uint8_t key[32],
  const uint8_t nonce[16],
  const uint8_t* in,
  uint8_t* out,
  size_t len
);

inline bool sealAtRestMessage(
  const uint8_t ePriv[32],
  const uint8_t pkCard[32],
  const uint8_t nvsPepper[32],
  const char* uidStr,
  const uint8_t nonce[16],
  const uint8_t* plain,
  size_t len,
  uint8_t outEPub[32],
  uint8_t* outCipher,
  uint8_t outTag[32]
) {
  uint8_t shared[32], encKey[32], macKey[32];
  if (!x25519PublicKey(outEPub, ePriv) || !x25519ScalarMult(shared, ePriv, pkCard)) {
    secureZero(shared, sizeof(shared));
    return false;
  }
  deriveAtRestEciesKeys(shared, nvsPepper, uidStr, encKey, macKey);
  sha256CtrXor(encKey, nonce, plain, outCipher, len);
  computeSealedBoxMac(macKey, outEPub, nonce, outCipher, len, outTag);
  secureZero(shared, sizeof(shared));
  secureZero(encKey, sizeof(encKey));
  secureZero(macKey, sizeof(macKey));
  return true;
}

inline bool openAtRestMessage(
  const uint8_t skCard[32],
  const uint8_t ePub[32],
  const uint8_t nvsPepper[32],
  const char* uidStr,
  const uint8_t nonce[16],
  const uint8_t* cipher,
  size_t len,
  const uint8_t expectedTag[32],
  uint8_t* outPlain
) {
  uint8_t shared[32], encKey[32], macKey[32], actualTag[32];
  if (!x25519ScalarMult(shared, skCard, ePub)) {
    secureZero(shared, sizeof(shared));
    return false;
  }
  deriveAtRestEciesKeys(shared, nvsPepper, uidStr, encKey, macKey);
  computeSealedBoxMac(macKey, ePub, nonce, cipher, len, actualTag);
  bool macOk = ctEqual(actualTag, expectedTag, 32);
  if (macOk) {
    sha256CtrXor(encKey, nonce, cipher, outPlain, len);
  }
  secureZero(shared, sizeof(shared));
  secureZero(encKey, sizeof(encKey));
  secureZero(macKey, sizeof(macKey));
  secureZero(actualTag, sizeof(actualTag));
  return macOk;
}

// SHA-256-CTR Stream Cipher (At-Rest & Transport)
inline void sha256CtrXor(
  const uint8_t key[32],
  const uint8_t nonce[16],
  const uint8_t* in,
  uint8_t* out,
  size_t len
) {
  uint32_t counter = 0;
  size_t pos = 0;
  while (pos < len) {
    uint8_t ctrBytes[4] = {
      (uint8_t)(counter >> 24), (uint8_t)(counter >> 16),
      (uint8_t)(counter >> 8),  (uint8_t)(counter)
    };
    Sha256Ctx ctx;
    sha256Init(ctx);
    sha256Update(ctx, key, 32);
    sha256Update(ctx, nonce, 16);
    sha256Update(ctx, ctrBytes, 4);
    uint8_t ks[32];
    sha256Final(ctx, ks);

    size_t chunk = (len - pos < 32) ? (len - pos) : 32;
    for (size_t i = 0; i < chunk; i++) out[pos + i] = (uint8_t)(in[pos + i] ^ ks[i]);
    pos += chunk;
    counter++;
  }
}

static constexpr size_t MAX_CARD_DOC_BYTES = 240;

// -------------------- DUAL-SLOT ROLLING KEY + 3-STRIKE CLONE QUARANTINE --------------------
struct DualSlotKeyState {
  uint8_t  activeKey[16];
  uint8_t  pendingKey[16];
  uint8_t  pkCard[32];      // X25519_Pub(sk_card di MIFARE Blocks 5-6)
  uint8_t  ePub[32];        // Ephemeral X25519 pubkey untuk ECIES Sealed Box
  uint8_t  docNonce[16];    // Nonce SHA-256-CTR per-kartu
  uint8_t  hmacTag[32];     // HMAC-SHA256 tag atas (ePub || docNonce || docCipher)
  uint8_t  docCipher[MAX_CARD_DOC_BYTES];
  uint16_t docLen       = 0;
  bool     hasPending   = false;
  bool     quarantined  = false;
  uint8_t  cloneStrikes = 0;
  uint32_t generation   = 1;
};

enum RollingVerifyResult : uint8_t {
  ROLL_OK_ACTIVE = 0,
  ROLL_OK_PROMOTED_PENDING,
  ROLL_ERR_CLONE_STRIKE,
  ROLL_ERR_QUARANTINED
};

inline RollingVerifyResult verifyDualSlotKey(
  DualSlotKeyState& slot,
  const uint8_t cardBlock4[16],
  uint8_t outSessionCardKey[16]
) {
  if (slot.quarantined) return ROLL_ERR_QUARANTINED;

  if (ctEqual(cardBlock4, slot.activeKey, 16)) {
    slot.cloneStrikes = 0;
    memcpy(outSessionCardKey, slot.activeKey, 16);
    return ROLL_OK_ACTIVE;
  }
  if (slot.hasPending && ctEqual(cardBlock4, slot.pendingKey, 16)) {
    slot.cloneStrikes = 0;
    memcpy(slot.activeKey, slot.pendingKey, 16);
    slot.hasPending = false;
    slot.generation++;
    memcpy(outSessionCardKey, slot.activeKey, 16);
    return ROLL_OK_PROMOTED_PENDING;
  }

  // Kloning / kunci basi -> hitung strike karantina 3x
  if (slot.cloneStrikes < 255) slot.cloneStrikes++;
  if (slot.cloneStrikes >= MAX_CLONE_STRIKES) {
    slot.quarantined = true;
    return ROLL_ERR_QUARANTINED;
  }
  return ROLL_ERR_CLONE_STRIKE;
}

inline void stagePendingRollingKey(DualSlotKeyState& slot, const uint8_t nextKey[16]) {
  memcpy(slot.pendingKey, nextKey, 16);
  slot.hasPending = true;
}

inline void commitPendingRollingKey(DualSlotKeyState& slot) {
  if (slot.hasPending) {
    memcpy(slot.activeKey, slot.pendingKey, 16);
    slot.hasPending = false;
    slot.generation++;
  }
}

// Challenge-Response Admin Auth Hash: SHA-256("ADM" || pin || challengeNonceHex)
inline void computeAdminProof(const char* pin, const char* nonceHex, char outProofHex[65]) {
  Sha256Ctx ctx;
  sha256Init(ctx);
  const char* tag = "ADM";
  sha256Update(ctx, (const uint8_t*)tag, 3);
  sha256Update(ctx, (const uint8_t*)pin, strlen(pin));
  sha256Update(ctx, (const uint8_t*)nonceHex, strlen(nonceHex));
  uint8_t dig[32];
  sha256Final(ctx, dig);
  bytesToHex(dig, 32, outProofHex);
}

// Per-Card User PIN Verifier (disimpan di NVS tanpa PIN polos):
// pinHash = SHA-256("CARDPIN" || pinSalt[8] || pin)
inline void computeCardPinHash(const uint8_t pinSalt[8], const char* pin, uint8_t outPinHash[32]) {
  Sha256Ctx ctx;
  sha256Init(ctx);
  const char* tag = "CARDPIN";
  sha256Update(ctx, (const uint8_t*)tag, 7);
  sha256Update(ctx, pinSalt, 8);
  sha256Update(ctx, (const uint8_t*)pin, strlen(pin));
  sha256Final(ctx, outPinHash);
}

// Per-Tap PIN Proof, sent in Move 3 and keyed by the X25519 shared secret.
// A passive Wi-Fi eavesdropper never learns K_x25519, so it cannot brute-force
// the 4-6 digit PIN offline from a captured transcript.
//   K_pin    = SHA-256("PINKEY" || K_x25519 || R_C || R_S)
//   pinProof = HMAC-SHA256(K_pin, "PINPROOF" || pinHash || tapNonce || PK_C || PK_S)
inline void computeCardPinProof(
  const uint8_t kX25519[32],
  const uint8_t rc[16],
  const uint8_t rs[16],
  const uint8_t pinHash[32],
  const uint8_t tapNonce[16],
  const uint8_t pkClient[32],
  const uint8_t pkServer[32],
  uint8_t outProof[32]
) {
  uint8_t kPin[32];
  Sha256Ctx ctx;
  sha256Init(ctx);
  sha256Update(ctx, (const uint8_t*)"PINKEY", 6);
  sha256Update(ctx, kX25519, 32);
  sha256Update(ctx, rc, 16);
  sha256Update(ctx, rs, 16);
  sha256Final(ctx, kPin);

  uint8_t msg[8 + 32 + 16 + 32 + 32];
  memcpy(msg, "PINPROOF", 8);
  memcpy(msg + 8, pinHash, 32);
  memcpy(msg + 40, tapNonce, 16);
  memcpy(msg + 56, pkClient, 32);
  memcpy(msg + 88, pkServer, 32);
  hmacSha256(kPin, msg, sizeof(msg), outProof);
  secureZero(kPin, sizeof(kPin));
  secureZero(msg, sizeof(msg));
}

// Transport integrity (encrypt-then-MAC):
//   tag = HMAC-SHA256(SHA-256("TMAC" || K_session), nonce || cipher)
inline void computeTransportTag(
  const uint8_t kSession[32],
  const uint8_t nonce[16],
  const uint8_t* cipher,
  size_t len,
  uint8_t outTag[32]
) {
  uint8_t kMac[32];
  Sha256Ctx ctx;
  sha256Init(ctx);
  sha256Update(ctx, (const uint8_t*)"TMAC", 4);
  sha256Update(ctx, kSession, 32);
  sha256Final(ctx, kMac);
  uint8_t ipad[64], opad[64];
  for (int i = 0; i < 32; i++) { ipad[i] = kMac[i] ^ 0x36; opad[i] = kMac[i] ^ 0x5C; }
  for (int i = 32; i < 64; i++) { ipad[i] = 0x36; opad[i] = 0x5C; }
  Sha256Ctx inner;
  sha256Init(inner);
  sha256Update(inner, ipad, 64);
  sha256Update(inner, nonce, 16);
  sha256Update(inner, cipher, len);
  uint8_t innerHash[32];
  sha256Final(inner, innerHash);
  Sha256Ctx outer;
  sha256Init(outer);
  sha256Update(outer, opad, 64);
  sha256Update(outer, innerHash, 32);
  sha256Final(outer, outTag);
  secureZero(kMac, sizeof(kMac));
  secureZero(ipad, sizeof(ipad));
  secureZero(opad, sizeof(opad));
  secureZero(innerHash, sizeof(innerHash));
}

#endif // CRYPTO_TRIBAND_H
