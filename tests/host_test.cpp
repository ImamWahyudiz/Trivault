// Host-side tests for crypto_triband.h and lifi_protocol.h
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include "crypto_triband.h"
#include "lifi_protocol.h"

static int fails = 0, passes = 0;
#define CHECK(name, cond) do { if (cond) { passes++; printf("PASS %s\n", name); } else { fails++; printf("FAIL %s\n", name); } } while (0)

static void hex(const char* h, uint8_t* o, size_t n) { hexToBytes(h, o, n); }
static bool eqHex(const uint8_t* b, size_t n, const char* h) {
  char buf[600]; bytesToHex(b, n, buf);
  for (size_t i = 0; h[i]; i++) if (toupper(h[i]) != buf[i]) return false;
  return strlen(h) == n * 2;
}

int main() {
  // ---- SHA-256 (FIPS 180-4 examples) ----
  uint8_t d[32]; Sha256Ctx c;
  sha256Init(c); sha256Update(c, (const uint8_t*)"abc", 3); sha256Final(c, d);
  CHECK("SHA256 abc", eqHex(d, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
  sha256Init(c); sha256Final(c, d);
  CHECK("SHA256 empty", eqHex(d, 32, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
  const char* m2 = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  sha256Init(c); sha256Update(c, (const uint8_t*)m2, strlen(m2)); sha256Final(c, d);
  CHECK("SHA256 448-bit", eqHex(d, 32, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
  sha256Init(c); for (int i = 0; i < 1000000; i++) sha256Update(c, (const uint8_t*)"a", 1); sha256Final(c, d);
  CHECK("SHA256 million a", eqHex(d, 32, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));

  // ---- HMAC-SHA256 (RFC 4231 TC2, key padded? key 'Jefe' is 4 bytes; impl takes 32-byte key) ----
  // Implementation fixes key length at 32 bytes, so use RFC 4231-style check with 32-byte key via independent reference:
  // key = 0x0b * 32? not an RFC vector -> check against Python-generated reference below.
  uint8_t k32[32]; memset(k32, 0x0b, 32);
  hmacSha256(k32, (const uint8_t*)"Hi There", 8, d);
  CHECK("HMAC 32B key (python ref)", eqHex(d, 32, "198a607eb44bfbc69903a0f1cf2bbdc5ba0aa3f3d9ae3c1c7a3b1696a0b68cf7"));

  // ---- X25519 (RFC 7748 §5.2 vectors) ----
  uint8_t s[32], u[32], o[32];
  hex("A546E36BF0527C9D3B16154B82465EDD62144C0AC1FC5A18506A2244BA449AC4", s, 32);
  hex("E6DB6867583030DB3594C1A424B15F7C726624EC26B3353B10A903A6D0AB1C4C", u, 32);
  x25519ScalarMult(o, s, u);
  CHECK("X25519 RFC7748 vec1", eqHex(o, 32, "C3DA55379DE9C6908E94EA4DF28D084F32ECCF03491C71F754B4075577A28552"));
  hex("4B66E9D4D1B4673C5AD22691957D6AF5C11B6421E0EA01D42CA4169E7918BA0D", s, 32);
  hex("E5210F12786811D3F4B7959D0538AE2C31DBE7106FC03C3EFC4CD549C715A493", u, 32);
  x25519ScalarMult(o, s, u);
  CHECK("X25519 RFC7748 vec2", eqHex(o, 32, "95CBDE9476E8907D7AADE45CB4B873F88B595A68799FA152E6F8F7647AAC7957"));
  // RFC 7748 §6.1 Alice/Bob
  uint8_t aPriv[32], bPriv[32], aPub[32], bPub[32], k1[32], k2[32];
  hex("77076D0A7318A57D3C16C17251B26645DF4C2F87EBC0992AB177FBA51DB92C2A", aPriv, 32);
  hex("5DAB087E624A8A4B79E17F8B83800EE66F3BB1292618B6FD1C2F8B27FF88E0EB", bPriv, 32);
  x25519PublicKey(aPub, aPriv); x25519PublicKey(bPub, bPriv);
  CHECK("X25519 Alice pub", eqHex(aPub, 32, "8520F0098930A754748B7DDCB43EF75A0DBF3A0D26381AF4EBA4A98EAA9B4E6A"));
  CHECK("X25519 Bob pub", eqHex(bPub, 32, "DE9EDB7D7B7DC1B4D35B61C2ECE435373F8343C85B78674DADFC7E146F882B4F"));
  x25519ScalarMult(k1, aPriv, bPub); x25519ScalarMult(k2, bPriv, aPub);
  CHECK("X25519 shared RFC", eqHex(k1, 32, "4A5D9D5BA4CE2DE1728E3BF480350F25E07E21C947D19E3376F09B3C1E161742") && memcmp(k1, k2, 32) == 0);
  // low-order point rejection
  uint8_t zero[32] = {0};
  CHECK("X25519 rejects u=0", !x25519ScalarMult(o, aPriv, zero));
  uint8_t one[32] = {1};
  CHECK("X25519 rejects u=1", !x25519ScalarMult(o, aPriv, one));

  // ---- ECIES sealed box roundtrip + tamper ----
  uint8_t ePriv[32], skCard[32], pkCard[32], pep[32], nonce[16], ePub[32], tag[32];
  for (int i = 0; i < 32; i++) { ePriv[i] = i * 7 + 1; skCard[i] = i * 13 + 5; pep[i] = 0xAA ^ i; }
  for (int i = 0; i < 16; i++) nonce[i] = i;
  x25519PublicKey(pkCard, skCard);
  const char* msg = "Rahasia dokumen TriVault 2026 - test vector panjang lebih dari tiga puluh dua byte.";
  size_t L = strlen(msg);
  uint8_t ct[256], pt[256];
  CHECK("ECIES seal", sealAtRestMessage(ePriv, pkCard, pep, "AA:BB:CC:DD", nonce, (const uint8_t*)msg, L, ePub, ct, tag));
  CHECK("ECIES open", openAtRestMessage(skCard, ePub, pep, "AA:BB:CC:DD", nonce, ct, L, tag, pt) && memcmp(pt, msg, L) == 0);
  ct[3] ^= 1;
  CHECK("ECIES tamper rejected", !openAtRestMessage(skCard, ePub, pep, "AA:BB:CC:DD", nonce, ct, L, tag, pt));
  ct[3] ^= 1;
  uint8_t wrongSk[32]; memcpy(wrongSk, skCard, 32); wrongSk[5] ^= 0x40;
  CHECK("ECIES wrong card rejected", !openAtRestMessage(wrongSk, ePub, pep, "AA:BB:CC:DD", nonce, ct, L, tag, pt));
  CHECK("ECIES wrong UID rejected", !openAtRestMessage(skCard, ePub, pep, "AA:BB:CC:DE", nonce, ct, L, tag, pt));

  // ---- Rolling key / quarantine ----
  DualSlotKeyState st; memset(st.activeKey, 1, 16); st.hasPending = false;
  uint8_t sk[16], bad[16], nxt[16]; memset(bad, 9, 16); memset(nxt, 2, 16);
  CHECK("Roll active ok", verifyDualSlotKey(st, st.activeKey, sk) == ROLL_OK_ACTIVE);
  stagePendingRollingKey(st, nxt);
  CHECK("Roll pending promoted", verifyDualSlotKey(st, nxt, sk) == ROLL_OK_PROMOTED_PENDING && st.generation == 2);
  CHECK("Roll strike1", verifyDualSlotKey(st, bad, sk) == ROLL_ERR_CLONE_STRIKE);
  CHECK("Roll strike2", verifyDualSlotKey(st, bad, sk) == ROLL_ERR_CLONE_STRIKE);
  CHECK("Roll strike3 quarantine", verifyDualSlotKey(st, bad, sk) == ROLL_ERR_QUARANTINED && st.quarantined);
  CHECK("Roll quarantined blocks valid key", verifyDualSlotKey(st, nxt, sk) == ROLL_ERR_QUARANTINED);

  // ---- Li-Fi decoder: simulate frames at 1 ms resolution with jitter ----
  auto runFrame = [](uint8_t token, int jitterMs, int bit0, int bit1, int sync, unsigned seed) -> LiFiState {
    srand(seed);
    LiFiDecoder dec; uint32_t t = 1000; dec.arm(token, t, 25000, true);
    auto hold = [&](bool bright, int ms) {
      int j = jitterMs ? (rand() % (2 * jitterMs + 1)) - jitterMs : 0;
      int dur = ms + j; if (dur < 1) dur = 1;
      for (int i = 0; i < dur; i++) { dec.update(bright, t); t++; if (!dec.isActive()) return; }
    };
    hold(true, 300); hold(false, 450); hold(true, sync); hold(false, 240);
    for (int b = 7; b >= 0; b--) { hold(true, ((token >> b) & 1) ? bit1 : bit0); hold(false, 240); }
    hold(false, 100);
    return dec.state();
  };
  int okNoJit = 0, okJit60 = 0, okJit110 = 0;
  for (int tk = 1; tk < 256; tk++) {
    if (runFrame(tk, 0, 160, 560, 920, tk) == LIFI_SUCCESS) okNoJit++;
    if (runFrame(tk, 60, 160, 560, 920, tk) == LIFI_SUCCESS) okJit60++;
    if (runFrame(tk, 110, 160, 560, 920, tk) == LIFI_SUCCESS) okJit110++;
  }
  printf("INFO LiFi success no-jitter %d/255, +-60ms %d/255, +-110ms %d/255\n", okNoJit, okJit60, okJit110);
  CHECK("LiFi all tokens decode w/o jitter", okNoJit == 255);
  CHECK("LiFi all tokens decode +-60ms jitter", okJit60 == 255);
  CHECK("LiFi dead-zone pulse 350ms rejected", runFrame(0x5A, 0, 350, 560, 920, 1) == LIFI_ERR_SPOOF);
  { // wrong token: send 0x3C while expecting 0x5A
    srand(1); LiFiDecoder dec; uint32_t t = 1000; dec.arm(0x5A, t, 25000, true);
    auto hold = [&](bool b, int ms) { for (int i = 0; i < ms; i++) { dec.update(b, t); t++; if (!dec.isActive()) return; } };
    hold(true, 300); hold(false, 450); hold(true, 920); hold(false, 240);
    for (int b = 7; b >= 0; b--) { hold(true, ((0x3C >> b) & 1) ? 560 : 160); hold(false, 240); }
    CHECK("LiFi wrong token -> mismatch", dec.state() == LIFI_ERR_MISMATCH);
  }

  // ---- PIN proof is keyed by K_x25519: transcript alone no longer allows offline brute force ----
  {
    uint8_t salt[8] = {1,2,3,4,5,6,7,8}, ph[32], tapN[16], rc[16], rs[16], proof[32], proof2[32];
    for (int i = 0; i < 16; i++) { tapN[i] = 0x10 + i; rc[i] = 0x20 + i; rs[i] = 0x30 + i; }
    computeCardPinHash(salt, "482915", ph);
    computeCardPinProof(k1, rc, rs, ph, tapN, aPub, bPub, proof);
    char hx[65]; bytesToHex(proof, 32, hx); printf("VEC pinProof %s\n", hx);
    // Same PIN, but attacker guesses K_x25519 wrong (it only sees the public transcript)
    uint8_t kGuess[32]; memcpy(kGuess, k1, 32); kGuess[0] ^= 1;
    computeCardPinProof(kGuess, rc, rs, ph, tapN, aPub, bPub, proof2);
    CHECK("PIN proof depends on K_x25519", memcmp(proof, proof2, 32) != 0);
    computeCardPinHash(salt, "482916", ph);
    computeCardPinProof(k1, rc, rs, ph, tapN, aPub, bPub, proof2);
    CHECK("PIN proof rejects wrong PIN", memcmp(proof, proof2, 32) != 0);

    uint8_t ks[32], tn[16], ctb[40], tg[32];
    for (int i = 0; i < 32; i++) ks[i] = 0x40 + i;
    for (int i = 0; i < 16; i++) tn[i] = 0x50 + i;
    for (int i = 0; i < 40; i++) ctb[i] = 0x60 + i;
    computeTransportTag(ks, tn, ctb, 40, tg);
    bytesToHex(tg, 32, hx); printf("VEC transportTag %s\n", hx);
    uint8_t tg2[32]; ctb[7] ^= 1; computeTransportTag(ks, tn, ctb, 40, tg2);
    CHECK("Transport tag detects bit flip", memcmp(tg, tg2, 32) != 0);
  }

  printf("\n%d passed, %d failed\n", passes, fails);
  return fails ? 1 : 0;
}
