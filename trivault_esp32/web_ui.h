#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

// ============================================================================
// 1. USER ACCESS PORTAL — http://192.168.4.1/
//    4-Factor Flow: RFID Card -> Card PIN Proof + X25519 CBR -> 8-Bit Optical SAS
// ============================================================================
const char USER_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>TriVault · User Access Portal</title>
<style>
:root {
  --bg: #F4F6F9; --surface: #FFFFFF; --surface-subtle: #F8FAFC;
  --ink: #0F172A; --ink-secondary: #475569; --ink-muted: #64748B;
  --line: #E2E8F0; --line-strong: #CBD5E1; --navy: #0B1F3A;
  --emerald: #047857; --emerald-bg: #ECFDF5; --emerald-line: #A7F3D0;
  --amber: #B45309; --amber-bg: #FFFBEB; --amber-line: #FDE68A;
  --crimson: #B91C1C; --crimson-bg: #FEF2F2; --crimson-line: #FECACA;
  --mono: ui-monospace, 'Cascadia Mono', Consolas, monospace;
  --sans: system-ui, -apple-system, 'Segoe UI', Roboto, sans-serif;
}
* { box-sizing: border-box; margin: 0; padding: 0; }
body { font-family: var(--sans); background: var(--bg); color: var(--ink); line-height: 1.5; padding-bottom: 48px; }
.app-header { background: var(--surface); border-bottom: 1px solid var(--line); position: sticky; top: 0; z-index: 20; }
.header-inner { max-width: 680px; margin: 0 auto; padding: 13px 18px; display: flex; align-items: center; justify-content: space-between; gap: 12px; }
.brand { display: flex; align-items: center; gap: 10px; }
.brand-mark { width: 32px; height: 32px; border-radius: 8px; background: var(--navy); color: #FFF; display: grid; place-items: center; flex-shrink: 0; }
.brand-name { font-size: 15px; font-weight: 700; letter-spacing: -0.015em; line-height: 1.2; }
.brand-sub { font-size: 12px; color: var(--ink-muted); }
.conn-pill { display: inline-flex; align-items: center; gap: 6px; font-size: 12px; font-weight: 600; padding: 4px 10px; border-radius: 999px; background: var(--emerald-bg); border: 1px solid var(--emerald-line); color: var(--emerald); }
.conn-pill.off { background: var(--surface-subtle); border-color: var(--line); color: var(--ink-muted); }
.conn-dot { width: 7px; height: 7px; border-radius: 50%; background: #10B981; }
.conn-pill.off .conn-dot { background: #94A3B8; }
.wrap { max-width: 680px; margin: 0 auto; padding: 18px 18px 0; }
.panel { background: var(--surface); border: 1px solid var(--line); border-radius: 14px; overflow: hidden; margin-bottom: 16px; }
.panel-section { padding: 18px 20px; }
h2 { font-size: 16.5px; font-weight: 700; letter-spacing: -0.02em; margin-bottom: 5px; }
.desc { font-size: 13.5px; color: var(--ink-secondary); margin-bottom: 14px; }
.notice { display: flex; align-items: flex-start; justify-content: space-between; gap: 10px; padding: 11px 14px; border-radius: 10px; font-size: 13px; font-weight: 500; margin-bottom: 14px; border: 1px solid var(--line); background: var(--surface-subtle); }
.notice.warn { background: var(--amber-bg); border-color: var(--amber-line); color: #78350F; }
.notice.ok { background: var(--emerald-bg); border-color: var(--emerald-line); color: #064E3B; }
.notice.err { background: var(--crimson-bg); border-color: var(--crimson-line); color: #7F1D1D; }
.notice-x { background: transparent; border: none; color: inherit; font-size: 16px; line-height: 1; cursor: pointer; opacity: 0.65; padding: 0 2px; flex-shrink: 0; }
.field { margin-bottom: 13px; }
.field label { display: block; font-size: 13px; font-weight: 600; margin-bottom: 5px; }
input[type="password"] { width: 100%; padding: 10px 12px; border: 1px solid var(--line-strong); border-radius: 9px; font-family: var(--mono); font-size: 16px; letter-spacing: 0.14em; color: var(--ink); background: var(--surface); }
.mono-num { font-family: var(--mono) !important; font-variant-numeric: tabular-nums; }
.btn { display: inline-flex; align-items: center; justify-content: center; gap: 8px; width: 100%; min-height: 45px; padding: 10px 16px; border: 1px solid transparent; border-radius: 10px; font-family: var(--sans); font-size: 14px; font-weight: 600; cursor: pointer; }
.btn:disabled { opacity: 0.45; cursor: not-allowed; }
.btn-primary { background: var(--navy); color: #FFF; }
.btn-amber { background: #B45309; color: #FFF; }
.btn-secondary { background: var(--surface); color: var(--ink); border-color: var(--line-strong); }
.btn-xs { min-height: 28px; width: auto; padding: 4px 10px; font-size: 12px; border-radius: 7px; }
.band-grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; margin-bottom: 16px; }
.band-item { padding: 10px 11px; border-radius: 10px; border: 1px solid var(--line); background: var(--surface-subtle); font-size: 12px; }
.band-item .b-name { font-weight: 700; color: var(--ink); }
.band-item .b-sub { font-size: 11px; color: var(--ink-muted); margin-top: 2px; }
.band-item.active { background: var(--amber-bg); border-color: var(--amber-line); }
.band-item.active .b-name, .band-item.active .b-sub { color: var(--amber); }
.band-item.done { background: var(--emerald-bg); border-color: var(--emerald-line); }
.band-item.done .b-name, .band-item.done .b-sub { color: var(--emerald); }
.vault-pass { background: var(--surface); border: 1px solid var(--emerald-line); border-radius: 14px; overflow: hidden; margin-bottom: 16px; }
.pass-top { background: var(--emerald-bg); padding: 14px 18px; display: flex; align-items: center; justify-content: space-between; gap: 10px; }
.pass-badge { display: inline-flex; align-items: center; gap: 7px; font-size: 13.5px; font-weight: 700; color: var(--emerald); }
.pass-body { padding: 18px; border-top: 1px dashed var(--emerald-line); }
.token-row { display: flex; align-items: center; justify-content: space-between; gap: 10px; background: var(--navy); color: #FFF; padding: 13px 15px; border-radius: 10px; margin: 8px 0 12px; }
.token-code { font-family: var(--mono); font-size: 18px; font-weight: 700; letter-spacing: 0.06em; user-select: all; }
.copy-btn { background: rgba(255,255,255,0.14); color: #FFF; border: 1px solid rgba(255,255,255,0.22); border-radius: 7px; padding: 6px 11px; font-size: 12px; font-weight: 600; cursor: pointer; }
.secret-doc { background: var(--surface-subtle); border: 1px solid var(--line); border-radius: 9px; padding: 13px 14px; font-size: 13.5px; color: var(--ink); white-space: pre-wrap; }
#lifiOverlay { position: fixed; inset: 0; background: #000000; color: #FFFFFF; z-index: 9999; display: none; flex-direction: column; justify-content: space-between; padding: 24px 18px; touch-action: manipulation; }
#lifiOverlay.flashing-white { background: #FFFFFF !important; color: #000000 !important; }
.aperture-ring { width: 224px; height: 224px; margin: auto; border-radius: 50%; border: 2px solid rgba(255,255,255,0.42); display: flex; flex-direction: column; align-items: center; justify-content: center; text-align: center; padding: 18px; cursor: pointer; }
#lifiOverlay.flashing-white .aperture-ring { border-color: rgba(0,0,0,0.22); }
.wf-bar { display: grid; grid-template-columns: 1.4fr repeat(8, 1fr); gap: 4px; max-width: 380px; width: 100%; margin: 0 auto 14px; }
.wf-cell { font-family: var(--mono); font-size: 10px; text-align: center; padding: 6px 2px; border-radius: 5px; border: 1px solid rgba(255,255,255,0.28); color: rgba(255,255,255,0.75); }
.wf-cell.sent { background: #10B981; border-color: #10B981; color: #000; font-weight: 700; }
.hidden { display: none !important; }
</style>
</head>
<body>

<header class="app-header">
  <div class="header-inner">
    <div class="brand">
      <div class="brand-mark" aria-hidden="true">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
          <path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"/><path d="m9 12 2 2 4-4"/>
        </svg>
      </div>
      <div>
        <div class="brand-name">TriVault Access</div>
        <div class="brand-sub">User Portal · Encrypted Air-Gapped Vault</div>
      </div>
    </div>
    <div id="connPill" class="conn-pill"><span class="conn-dot"></span><span id="connText">Connected</span></div>
  </div>
</header>

<main class="wrap">
  <div id="userAlert" class="notice hidden">
    <span id="userAlertText"></span>
    <button class="notice-x" onclick="dismissUserAlert()" aria-label="Close">&times;</button>
  </div>

  <div class="panel">
    <div class="panel-section">
      <div class="band-grid">
        <div id="bStep1" class="band-item active"><div class="b-name">1. RFID Card</div><div class="b-sub">Sector 1</div></div>
        <div id="bStep2" class="band-item"><div class="b-name">2. PIN &amp; X25519</div><div class="b-sub">3-Move CBR</div></div>
        <div id="bStep3" class="band-item"><div class="b-name">3. Optical SAS</div><div class="b-sub">8-Bit Light</div></div>
      </div>

      <div id="stWaitCard">
        <h2>Tap Access Card on Reader</h2>
        <p class="desc">Touch your registered MIFARE card once on the reader to verify diversified Sector 1 keys and initiate a vault session.</p>
        <button class="btn btn-secondary" onclick="attemptRemoteUnlock()">Open Vault Archive</button>
      </div>

      <div id="stReadyDh" class="hidden">
        <div class="notice ok" style="margin-bottom:12px;">
          <span>Access card verified (Key generation #<span id="lblCardGen" class="mono-num">1</span> · <span id="lblDhRemSec" class="mono-num">45</span>s left).</span>
        </div>
        <h2>Card PIN &amp; X25519 Handshake</h2>
        <p class="desc">Enter your personal card PIN to prove possession and establish an ephemeral X25519 key. A single wrong PIN aborts the session.</p>
        <div id="cardPinWrap" class="field">
          <label for="cardPinInput">Card PIN (4–6 Digits)</label>
          <input id="cardPinInput" type="password" inputmode="numeric" maxlength="6" autocomplete="off" oninput="clearLocalUserAlert()">
        </div>
        <button id="btnStartDh" class="btn btn-primary" onclick="startX25519Cbr()">Verify PIN &amp; Start Handshake</button>
      </div>

      <div id="stReadyLifi" class="hidden">
        <div class="notice warn" style="margin-bottom:12px;">
          <span>PIN &amp; X25519 commitment verified. Complete optical verification within <strong class="mono-num"><span id="lblRemSec">25</span> seconds</strong>.</span>
        </div>
        <h2>Anti-MitM Optical Verification (8-Bit SAS)</h2>
        <p class="desc">Set screen brightness to maximum and hold your screen 1–2 cm directly above the light sensor.</p>
        <button class="btn btn-amber" onclick="openLiFiTransmitter()">Transmit 8-Bit Optical SAS</button>
      </div>
    </div>
  </div>

  <div id="decryptedCard" class="vault-pass hidden">
    <div class="pass-top">
      <div class="pass-badge">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2"><path d="M22 11.08V12a10 10 0 1 1-5.93-9.14"/><path d="m9 11 3 3L22 4"/></svg>
        <span>Decrypted Locally on Your Device</span>
      </div>
      <div style="display:flex;align-items:center;gap:8px;">
        <span class="mono-num" style="font-size:12px;font-weight:600;color:#065F46;" id="lblDecTime"></span>
        <button class="btn btn-secondary btn-xs" onclick="closeDecryptedCard()">Close</button>
      </div>
    </div>
    <div class="pass-body">
      <div style="font-size:12.5px;font-weight:600;color:var(--ink-secondary);">Unique Tri-Band Verification Code</div>
      <div class="token-row">
        <div class="token-code" id="lblUniqueCode"></div>
        <button id="btnCopyCode" class="copy-btn" onclick="copyUniqueCode()">Copy</button>
      </div>
      <div style="font-size:12.5px;font-weight:600;color:var(--ink-secondary);margin-bottom:6px;" id="lblDocTitle">Encrypted Archive</div>
      <div class="secret-doc" id="lblDecSecret"></div>
      <div style="font-size:12px;color:var(--ink-muted);margin-top:10px;" id="lblRollingInfo"></div>
    </div>
  </div>
</main>

<div id="lifiOverlay">
  <div style="text-align:center;">
    <div style="font-size:15px;font-weight:700;">8-Bit Optical SAS Verification</div>
    <div style="font-size:13px;opacity:0.8;margin-top:2px;">Hold the aperture ring 1–2 cm above the light sensor</div>
  </div>
  <div class="aperture-ring" onclick="fireOpticalSas8()">
    <div id="apertureTitle" style="font-size:18px;font-weight:700;">Tap to Begin</div>
    <div id="apertureSub" style="font-size:12.5px;opacity:0.82;margin-top:6px;">Hold steady for 5 seconds until all 8 bits complete</div>
  </div>
  <div>
    <div class="wf-bar">
      <div class="wf-cell" id="wf0">SYNC</div><div class="wf-cell" id="wf1">7</div><div class="wf-cell" id="wf2">6</div>
      <div class="wf-cell" id="wf3">5</div><div class="wf-cell" id="wf4">4</div><div class="wf-cell" id="wf5">3</div>
      <div class="wf-cell" id="wf6">2</div><div class="wf-cell" id="wf7">1</div><div class="wf-cell" id="wf8">0</div>
    </div>
    <button id="btnCancelLifi" class="btn" style="background:rgba(255,255,255,0.14);color:#FFF;border-color:rgba(255,255,255,0.25);" onclick="closeLiFiTransmitter()">Cancel</button>
  </div>
</div>

<script>
const P25519 = (1n << 255n) - 19n, A24 = 121665n;
function mod255(n) { const r = n % P25519; return r >= 0n ? r : r + P25519; }
function inv255(z) {
  let r = 1n, b = mod255(z), e = P25519 - 2n;
  while (e > 0n) { if (e & 1n) r = mod255(r * b); e >>= 1n; b = mod255(b * b); }
  return r;
}
function decodeLe255(b) { let r = 0n; for (let i = 31; i >= 0; i--) r = (r << 8n) | BigInt(b[i]); return r; }
function encodeLe255(n) { const out = new Uint8Array(32); let v = mod255(n); for (let i = 0; i < 32; i++) { out[i] = Number(v & 255n); v >>= 8n; } return out; }
function x25519(kBytes, uBytes) {
  const k = new Uint8Array(kBytes); k[0] &= 248; k[31] &= 127; k[31] |= 64;
  const u = new Uint8Array(uBytes); u[31] &= 127;
  const x1 = decodeLe255(u);
  let x2 = 1n, z2 = 0n, x3 = x1, z3 = 1n, swap = 0n;
  for (let t = 254; t >= 0; t--) {
    const kt = BigInt((k[t >> 3] >> (t & 7)) & 1);
    swap ^= kt;
    if (swap) { [x2, x3] = [x3, x2]; [z2, z3] = [z3, z2]; }
    swap = kt;
    const A = mod255(x2 + z2), AA = mod255(A * A), B = mod255(x2 - z2), BB = mod255(B * B);
    const E = mod255(AA - BB), C = mod255(x3 + z3), D = mod255(x3 - z3);
    const DA = mod255(D * A), CB = mod255(C * B);
    x3 = mod255((DA + CB) * (DA + CB));
    z3 = mod255(x1 * mod255((DA - CB) * (DA - CB)));
    x2 = mod255(AA * BB);
    z2 = mod255(E * mod255(AA + mod255(A24 * E)));
  }
  if (swap) { [x2, x3] = [x3, x2]; [z2, z3] = [z3, z2]; }
  return encodeLe255(mod255(x2 * inv255(z2)));
}
function x25519Pub(priv) { const b = new Uint8Array(32); b[0] = 9; return x25519(priv, b); }
function bytesToHex(arr) { return Array.from(arr).map(b => b.toString(16).padStart(2, '0')).join('').toUpperCase(); }
function hexToBytes(hex) { const out = new Uint8Array(hex.length / 2); for (let i = 0; i < out.length; i++) out[i] = parseInt(hex.slice(i * 2, i * 2 + 2), 16); return out; }
function concatBytes(...arrays) { let t = 0; for (const a of arrays) t += a.length; const o = new Uint8Array(t); let off = 0; for (const a of arrays) { o.set(a, off); off += a.length; } return o; }
const encUtf8 = s => new TextEncoder().encode(s);

function sha256(bytes) {
  const K = [
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
  ];
  const H = [0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19];
  const bitLen = bytes.length * 8, padLen = ((bytes.length + 9 + 63) >> 6) << 6;
  const msg = new Uint8Array(padLen); msg.set(bytes); msg[bytes.length] = 0x80;
  const dv = new DataView(msg.buffer);
  dv.setUint32(padLen - 8, Math.floor(bitLen / 0x100000000), false);
  dv.setUint32(padLen - 4, bitLen >>> 0, false);
  const w = new Uint32Array(64), ror = (x, n) => (x >>> n) | (x << (32 - n));
  for (let off = 0; off < padLen; off += 64) {
    for (let i = 0; i < 16; i++) w[i] = dv.getUint32(off + i * 4, false);
    for (let i = 16; i < 64; i++) {
      const s0 = ror(w[i-15],7)^ror(w[i-15],18)^(w[i-15]>>>3);
      const s1 = ror(w[i-2],17)^ror(w[i-2],19)^(w[i-2]>>>10);
      w[i] = (w[i-16]+s0+w[i-7]+s1)>>>0;
    }
    let [a,b,c,d,e,f,g,h] = H;
    for (let i = 0; i < 64; i++) {
      const S1 = ror(e,6)^ror(e,11)^ror(e,25), ch = (e&f)^(~e&g), t1 = (h+S1+ch+K[i]+w[i])>>>0;
      const S0 = ror(a,2)^ror(a,13)^ror(a,22), maj = (a&b)^(a&c)^(b&c), t2 = (S0+maj)>>>0;
      h=g; g=f; f=e; e=(d+t1)>>>0; d=c; c=b; b=a; a=(t1+t2)>>>0;
    }
    H[0]=(H[0]+a)>>>0; H[1]=(H[1]+b)>>>0; H[2]=(H[2]+c)>>>0; H[3]=(H[3]+d)>>>0;
    H[4]=(H[4]+e)>>>0; H[5]=(H[5]+f)>>>0; H[6]=(H[6]+g)>>>0; H[7]=(H[7]+h)>>>0;
  }
  const out = new Uint8Array(32), odv = new DataView(out.buffer);
  for (let i = 0; i < 8; i++) odv.setUint32(i * 4, H[i], false);
  return out;
}
function sha256CtrXor(key, nonce, inputBytes) {
  const out = new Uint8Array(inputBytes.length);
  let ctr = 0, pos = 0;
  while (pos < inputBytes.length) {
    const cBuf = new Uint8Array([(ctr>>>24)&255,(ctr>>>16)&255,(ctr>>>8)&255,ctr&255]);
    const ks = sha256(concatBytes(key, nonce, cBuf));
    const chunk = Math.min(32, inputBytes.length - pos);
    for (let i = 0; i < chunk; i++) out[pos + i] = inputBytes[pos + i] ^ ks[i];
    pos += chunk; ctr++;
  }
  return out;
}
function randBytes(n) {
  const a = new Uint8Array(n);
  if (!(window.crypto && crypto.getRandomValues)) throw new Error('Secure random generator unavailable');
  crypto.getRandomValues(a);
  return a;
}
function hmacSha256(key, data) {
  const ipad = new Uint8Array(64).fill(0x36), opad = new Uint8Array(64).fill(0x5c);
  for (let i = 0; i < key.length; i++) { ipad[i] ^= key[i]; opad[i] ^= key[i]; }
  return sha256(concatBytes(opad, sha256(concatBytes(ipad, data))));
}
function ctEqualBytes(a, b) {
  if (a.length !== b.length) return false;
  let d = 0;
  for (let i = 0; i < a.length; i++) d |= a[i] ^ b[i];
  return d === 0;
}

let isTransmitting = false, abortLifiTx = false, pollInFlight = false, pollTimer = null;
let localKx25519 = null, localRc = null, localRs = null, localSas8 = 0, lastCipherShown = '';
let curTapNonce = '', curTapSalt = '', curRequirePin = true, lastMode = '';
let localAlert = { msg: '', type: '', timer: null };
let activeServerSeq = 0, dismissedServerSeq = 0;

async function fetchTimeout(url, opts = {}, ms = 4000) {
  const ac = typeof AbortController !== 'undefined' ? new AbortController() : null;
  const t = ac ? setTimeout(() => ac.abort(), ms) : null;
  try {
    return await fetch(url, ac ? { ...opts, signal: ac.signal } : opts);
  } finally {
    if (t) clearTimeout(t);
  }
}

function renderUserAlert(msg, type) {
  const el = document.getElementById('userAlert');
  if (!msg) { el.classList.add('hidden'); return; }
  document.getElementById('userAlertText').textContent = msg;
  el.className = 'notice ' + (type || '');
  el.classList.remove('hidden');
}
function setLocalUserAlert(msg, type, ttlMs = 8000) {
  if (localAlert.timer) clearTimeout(localAlert.timer);
  localAlert = { msg, type, timer: null };
  renderUserAlert(msg, type);
  if (msg && ttlMs > 0) {
    localAlert.timer = setTimeout(() => { localAlert.msg = ''; renderUserAlert('', ''); }, ttlMs);
  }
}
function clearLocalUserAlert() {
  if (localAlert.timer) clearTimeout(localAlert.timer);
  localAlert = { msg: '', type: '', timer: null };
  if (!activeServerSeq || dismissedServerSeq === activeServerSeq) renderUserAlert('', '');
}
function dismissUserAlert() {
  if (activeServerSeq) dismissedServerSeq = activeServerSeq;
  clearLocalUserAlert();
  renderUserAlert('', '');
}
function closeDecryptedCard() {
  document.getElementById('decryptedCard').classList.add('hidden');
}

async function apiPost(path, obj) {
  const p = new URLSearchParams();
  for (const k in obj) p.append(k, obj[k]);
  const res = await fetchTimeout(path, { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' }, body: p.toString() }, 5000);
  return res.json();
}

async function attemptRemoteUnlock() {
  try {
    const res = await apiPost('/api/remote_attempt', {});
    setLocalUserAlert(res.msg || 'Access denied.', 'err', 8000);
  } catch (e) {
    setLocalUserAlert('Unable to reach device.', 'err', 6000);
  }
}

async function startX25519Cbr() {
  const pin = document.getElementById('cardPinInput').value.trim();
  if (curRequirePin && !/^\d{4,6}$/.test(pin)) {
    setLocalUserAlert('Enter your 4–6 digit card PIN first.', 'warn', 6000);
    document.getElementById('cardPinInput').focus();
    return;
  }
  const btn = document.getElementById('btnStartDh');
  btn.disabled = true; btn.textContent = 'Verifying & Handshaking...';
  try {
    const skC = randBytes(32), pkC = x25519Pub(skC), rc = randBytes(16);
    const commit = sha256(concatBytes(encUtf8('COMMIT'), pkC, rc));
    const m2 = await apiPost('/api/dh/commit', { pkClient: bytesToHex(pkC), commit: bytesToHex(commit) });
    if (!m2.ok) {
      setLocalUserAlert(m2.msg || 'Commit rejected.', 'err', 8000);
      document.getElementById('cardPinInput').value = '';
      return;
    }
    const pkS = hexToBytes(m2.pkServer), rs = hexToBytes(m2.rs), kX = x25519(skC, pkS);
    if (kX.every(b => b === 0)) { setLocalUserAlert('Invalid X25519 shared key.', 'err', 8000); return; }

    // PIN proof is keyed by the X25519 secret, so a passive sniffer cannot brute-force it offline.
    const reveal = { rc: bytesToHex(rc) };
    if (curRequirePin && curTapSalt && curTapNonce) {
      const pinHash = sha256(concatBytes(encUtf8('CARDPIN'), hexToBytes(curTapSalt), encUtf8(pin)));
      const kPin = sha256(concatBytes(encUtf8('PINKEY'), kX, rc, rs));
      const pinProof = hmacSha256(kPin, concatBytes(encUtf8('PINPROOF'), pinHash, hexToBytes(curTapNonce), pkC, pkS));
      reveal.pinProof = bytesToHex(pinProof);
    }
    const m3 = await apiPost('/api/dh/reveal', reveal);
    if (!m3.ok) {
      setLocalUserAlert(m3.msg || 'PIN verification or commitment reveal failed.', 'err', 8000);
      document.getElementById('cardPinInput').value = '';
      return;
    }

    localKx25519 = kX; localRc = rc; localRs = rs;
    const sasDig = sha256(concatBytes(encUtf8('SAS8'), pkC, pkS, rc, rs, encUtf8(m2.uid)));
    localSas8 = sasDig[0] === 0 ? 0xA5 : sasDig[0];
    document.getElementById('cardPinInput').value = '';
    clearLocalUserAlert();
    pollState();
  } catch (e) {
    setLocalUserAlert('Unable to reach device.', 'err', 6000);
  } finally {
    btn.disabled = false; btn.textContent = 'Verify PIN & Start Handshake';
  }
}

function openLiFiTransmitter() {
  if (!localSas8) { setLocalUserAlert('Complete PIN & X25519 verification first.', 'warn', 6000); return; }
  const ov = document.getElementById('lifiOverlay');
  ov.classList.remove('flashing-white'); ov.style.display = 'flex';
  document.getElementById('apertureTitle').textContent = 'Tap to Begin';
  document.getElementById('apertureSub').textContent = 'Hold steady for 5 seconds until all 8 bits complete';
  for (let i = 0; i < 9; i++) document.getElementById('wf' + i).classList.remove('sent');
}
function closeLiFiTransmitter(force = false) {
  if (isTransmitting && !force) return;
  if (force) abortLifiTx = true;
  isTransmitting = false;
  document.getElementById('btnCancelLifi').disabled = false;
  const ov = document.getElementById('lifiOverlay');
  ov.classList.remove('flashing-white'); ov.style.display = 'none';
}
const sleepMs = ms => new Promise(r => setTimeout(r, ms));

async function fireOpticalSas8() {
  if (isTransmitting || !localSas8) return;
  isTransmitting = true;
  abortLifiTx = false;
  const ov = document.getElementById('lifiOverlay');
  const ttl = document.getElementById('apertureTitle'), sub = document.getElementById('apertureSub');
  document.getElementById('btnCancelLifi').disabled = true;
  for (let i = 0; i < 9; i++) document.getElementById('wf' + i).classList.remove('sent');
  ov.classList.remove('flashing-white'); ttl.textContent = 'Hold steady...'; sub.textContent = 'Calibrating dark baseline';
  await sleepMs(450);
  if (abortLifiTx) { closeLiFiTransmitter(true); return; }
  ttl.textContent = 'SYNC'; sub.textContent = 'Optical frame sync';
  ov.classList.add('flashing-white'); await sleepMs(920);
  ov.classList.remove('flashing-white'); document.getElementById('wf0').classList.add('sent');
  await sleepMs(240);
  for (let b = 7; b >= 0; b--) {
    if (abortLifiTx) { closeLiFiTransmitter(true); return; }
    const bit = (localSas8 >> b) & 1, pulseMs = bit ? 560 : 160, cell = 8 - b;
    ttl.textContent = 'SAS ' + cell + '/8'; sub.textContent = 'Keep screen over sensor';
    ov.classList.add('flashing-white'); await sleepMs(pulseMs);
    ov.classList.remove('flashing-white'); document.getElementById('wf' + cell).classList.add('sent');
    await sleepMs(240);
  }
  await sleepMs(200);
  isTransmitting = false; document.getElementById('btnCancelLifi').disabled = false;
  closeLiFiTransmitter(true); pollState();
}

function copyUniqueCode() {
  const c = document.getElementById('lblUniqueCode').textContent, btn = document.getElementById('btnCopyCode');
  if (navigator.clipboard && c) navigator.clipboard.writeText(c).catch(() => {});
  btn.textContent = 'Copied'; setTimeout(() => { btn.textContent = 'Copy'; }, 1600);
}

async function pollState() {
  if (pollInFlight) return;
  pollInFlight = true;
  if (pollTimer) { clearTimeout(pollTimer); pollTimer = null; }
  try {
    const res = await fetchTimeout('/api/state', { cache: 'no-store' }, 2500);
    const s = await res.json();
    document.getElementById('connPill').classList.remove('off');
    document.getElementById('connText').textContent = 'Connected';

    if (s.mode !== 'WAIT_LIFI' && document.getElementById('lifiOverlay').style.display === 'flex') {
      closeLiFiTransmitter(true);
    }

    if (s.userAlert && s.userAlertSeq && s.userAlertSeq !== dismissedServerSeq) {
      activeServerSeq = s.userAlertSeq;
      renderUserAlert(s.userAlert, 'err');
    } else if (!s.userAlert) {
      activeServerSeq = 0;
      if (localAlert.msg) renderUserAlert(localAlert.msg, localAlert.type);
      else renderUserAlert('', '');
    }

    const b1 = document.getElementById('bStep1'), b2 = document.getElementById('bStep2'), b3 = document.getElementById('bStep3');

    if (s.mode === 'WAIT_COMMIT') {
      if (lastMode !== 'WAIT_COMMIT') {
        document.getElementById('cardPinInput').value = '';
        document.getElementById('decryptedCard').classList.add('hidden');
        clearLocalUserAlert();
      }
      curTapNonce = s.tapNonce || '';
      curTapSalt = s.tapSalt || '';
      curRequirePin = !!s.requirePin;
      document.getElementById('cardPinWrap').classList.toggle('hidden', !curRequirePin);
      document.getElementById('lblCardGen').textContent = s.cardGen || 1;
      document.getElementById('lblDhRemSec').textContent = s.remSec || 0;
      b1.className = 'band-item done'; b2.className = 'band-item active'; b3.className = 'band-item';
      document.getElementById('stWaitCard').classList.add('hidden');
      document.getElementById('stReadyDh').classList.remove('hidden');
      document.getElementById('stReadyLifi').classList.add('hidden');
      lastCipherShown = '';
    } else if (s.mode === 'WAIT_LIFI' && localKx25519) {
      b1.className = 'band-item done'; b2.className = 'band-item done'; b3.className = 'band-item active';
      document.getElementById('stWaitCard').classList.add('hidden');
      document.getElementById('stReadyDh').classList.add('hidden');
      document.getElementById('stReadyLifi').classList.remove('hidden');
      document.getElementById('lblRemSec').textContent = s.remSec;
    } else if (s.mode === 'UNLOCKED' && s.enc && localKx25519) {
      b1.className = 'band-item done'; b2.className = 'band-item done'; b3.className = 'band-item done';
      document.getElementById('stWaitCard').classList.add('hidden');
      document.getElementById('stReadyDh').classList.add('hidden');
      document.getElementById('stReadyLifi').classList.add('hidden');
      if (s.enc.cipher !== lastCipherShown) {
        lastCipherShown = s.enc.cipher;
        const cardBind = hexToBytes(s.enc.cardBind);
        const kSess = sha256(concatBytes(encUtf8('TRIBAND'), localKx25519, cardBind, localRc, localRs));
        const encNonce = hexToBytes(s.enc.nonce), encCipher = hexToBytes(s.enc.cipher);
        const kMac = sha256(concatBytes(encUtf8('TMAC'), kSess));
        if (!s.enc.tag || !ctEqualBytes(hmacSha256(kMac, concatBytes(encNonce, encCipher)), hexToBytes(s.enc.tag))) {
          b3.className = 'band-item';
          setLocalUserAlert('Payload integrity check failed. Ciphertext was modified in transit.', 'err', 10000);
        } else {
        const plainBytes = sha256CtrXor(kSess, encNonce, encCipher);
        const decoded = JSON.parse(new TextDecoder().decode(plainBytes));
        document.getElementById('lblDocTitle').textContent = decoded.title;
        document.getElementById('lblDecSecret').textContent = decoded.body;
        document.getElementById('lblUniqueCode').textContent = decoded.code;
        document.getElementById('lblDecTime').textContent = decoded.time;
        document.getElementById('lblRollingInfo').textContent =
          'Cardholder: ' + decoded.owner + ' · EEPROM key rotated to generation #' + decoded.gen + '.';
        document.getElementById('decryptedCard').classList.remove('hidden');
        clearLocalUserAlert();
        }
      }
    } else {
      b1.className = 'band-item active'; b2.className = 'band-item'; b3.className = 'band-item';
      document.getElementById('stWaitCard').classList.remove('hidden');
      document.getElementById('stReadyDh').classList.add('hidden');
      document.getElementById('stReadyLifi').classList.add('hidden');
      if (s.mode === 'IDLE' || s.mode === 'ALARM') {
        localKx25519 = null; localSas8 = 0;
      }
    }
    lastMode = s.mode;
  } catch (e) {
    document.getElementById('connPill').classList.add('off');
    document.getElementById('connText').textContent = 'Disconnected';
  } finally {
    pollInFlight = false;
    pollTimer = setTimeout(pollState, 500);
  }
}

pollState();
</script>
</body>
</html>
)rawliteral";

// ============================================================================
// 2. ADMINISTRATOR CONSOLE — http://192.168.4.1/admin
//    Challenge-Response auth, card + PIN provisioning, per-card ECIES updates,
//    LDR/buzzer calibration, and audit logs.
// ============================================================================
const char ADMIN_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>TriVault · Admin Console</title>
<style>
:root {
  --bg: #F4F6F9; --surface: #FFFFFF; --surface-subtle: #F8FAFC;
  --ink: #0F172A; --ink-secondary: #475569; --ink-muted: #64748B;
  --line: #E2E8F0; --line-strong: #CBD5E1; --navy: #0B1F3A;
  --emerald: #047857; --emerald-bg: #ECFDF5; --emerald-line: #A7F3D0;
  --amber: #B45309; --amber-bg: #FFFBEB; --amber-line: #FDE68A;
  --crimson: #B91C1C; --crimson-bg: #FEF2F2; --crimson-line: #FECACA;
  --mono: ui-monospace, 'Cascadia Mono', Consolas, monospace;
  --sans: system-ui, -apple-system, 'Segoe UI', Roboto, sans-serif;
}
* { box-sizing: border-box; margin: 0; padding: 0; }
body { font-family: var(--sans); background: var(--bg); color: var(--ink); line-height: 1.5; padding-bottom: 48px; }
.app-header { background: var(--surface); border-bottom: 1px solid var(--line); position: sticky; top: 0; z-index: 20; }
.header-inner { max-width: 720px; margin: 0 auto; padding: 13px 18px; display: flex; align-items: center; justify-content: space-between; gap: 12px; }
.brand { display: flex; align-items: center; gap: 10px; }
.brand-mark { width: 32px; height: 32px; border-radius: 8px; background: var(--navy); color: #FFF; display: grid; place-items: center; flex-shrink: 0; }
.brand-name { font-size: 15px; font-weight: 700; letter-spacing: -0.015em; line-height: 1.2; }
.brand-sub { font-size: 12px; color: var(--ink-muted); }
.conn-pill { display: inline-flex; align-items: center; gap: 6px; font-size: 12px; font-weight: 600; padding: 4px 10px; border-radius: 999px; background: var(--emerald-bg); border: 1px solid var(--emerald-line); color: var(--emerald); }
.conn-pill.off { background: var(--surface-subtle); border-color: var(--line); color: var(--ink-muted); }
.conn-dot { width: 7px; height: 7px; border-radius: 50%; background: #10B981; }
.conn-pill.off .conn-dot { background: #94A3B8; }
.wrap { max-width: 720px; margin: 0 auto; padding: 18px 18px 0; }
.panel { background: var(--surface); border: 1px solid var(--line); border-radius: 14px; overflow: hidden; margin-bottom: 16px; }
.panel-section { padding: 18px 20px; }
.panel-section + .panel-section { border-top: 1px solid var(--line); }
h2 { font-size: 16.5px; font-weight: 700; letter-spacing: -0.02em; margin-bottom: 5px; }
.desc { font-size: 13.5px; color: var(--ink-secondary); margin-bottom: 14px; }
.notice { display: flex; align-items: flex-start; justify-content: space-between; gap: 10px; padding: 11px 14px; border-radius: 10px; font-size: 13px; font-weight: 500; margin-bottom: 14px; border: 1px solid var(--line); background: var(--surface-subtle); }
.notice.warn { background: var(--amber-bg); border-color: var(--amber-line); color: #78350F; }
.notice.ok { background: var(--emerald-bg); border-color: var(--emerald-line); color: #064E3B; }
.notice.err { background: var(--crimson-bg); border-color: var(--crimson-line); color: #7F1D1D; }
.notice-x { background: transparent; border: none; color: inherit; font-size: 16px; line-height: 1; cursor: pointer; opacity: 0.65; padding: 0 2px; flex-shrink: 0; }
.field { margin-bottom: 13px; }
.field label { display: block; font-size: 13px; font-weight: 600; margin-bottom: 5px; }
.grid-2 { display: grid; grid-template-columns: 1.4fr 1fr; gap: 10px; }
input[type="text"], input[type="password"], textarea, select { width: 100%; padding: 10px 12px; border: 1px solid var(--line-strong); border-radius: 9px; font-family: var(--sans); font-size: 14px; color: var(--ink); background: var(--surface); }
.mono-num { font-family: var(--mono) !important; font-variant-numeric: tabular-nums; }
.btn { display: inline-flex; align-items: center; justify-content: center; gap: 8px; width: 100%; min-height: 45px; padding: 10px 16px; border: 1px solid transparent; border-radius: 10px; font-family: var(--sans); font-size: 14px; font-weight: 600; cursor: pointer; }
.btn:disabled { opacity: 0.45; cursor: not-allowed; }
.btn-primary { background: var(--navy); color: #FFF; }
.btn-secondary { background: var(--surface); color: var(--ink); border-color: var(--line-strong); }
.btn-sm { min-height: 32px; width: auto; padding: 5px 11px; font-size: 12px; border-radius: 7px; }
.subtabs { display: flex; gap: 4px; border-bottom: 1px solid var(--line); margin-bottom: 16px; }
.subtab-btn { border: none; background: transparent; padding: 10px 14px; font-size: 13px; font-weight: 600; color: var(--ink-muted); border-bottom: 2px solid transparent; cursor: pointer; margin-bottom: -1px; }
.subtab-btn.active { color: var(--navy); border-bottom-color: var(--navy); }
.table-wrap { overflow-x: auto; }
table { width: 100%; border-collapse: collapse; font-size: 13px; }
th, td { text-align: left; padding: 10px 9px; border-bottom: 1px solid var(--line); vertical-align: middle; }
th { font-size: 12px; font-weight: 600; color: var(--ink-muted); background: var(--surface-subtle); }
tr:last-child td { border-bottom: none; }
.pill { display: inline-flex; align-items: center; font-size: 11.5px; font-weight: 600; padding: 3px 8px; border-radius: 999px; white-space: nowrap; }
.pill-ok { background: var(--emerald-bg); color: var(--emerald); }
.pill-wait { background: #F1F5F9; color: var(--ink-secondary); }
.pill-err { background: var(--crimson-bg); color: var(--crimson); }
.hidden { display: none !important; }
</style>
</head>
<body>

<header class="app-header">
  <div class="header-inner">
    <div class="brand">
      <div class="brand-mark" aria-hidden="true">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
          <rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0 1 10 0v4"/>
        </svg>
      </div>
      <div>
        <div class="brand-name">TriVault Admin</div>
        <div class="brand-sub">Card Provisioning &amp; Device Console</div>
      </div>
    </div>
    <div id="connPill" class="conn-pill"><span class="conn-dot"></span><span id="connText">Connected</span></div>
  </div>
</header>

<main class="wrap">
  <div id="adminAlert" class="notice hidden">
    <span id="adminAlertText"></span>
    <button class="notice-x" onclick="dismissAdminAlert()" aria-label="Close">&times;</button>
  </div>

  <div id="adminLoginBox" class="panel">
    <div class="panel-section">
      <h2>Administrator Sign-In (Challenge-Response)</h2>
      <p class="desc">Administrator PIN is verified using a single-use cryptographic challenge hash without transmitting plaintext.</p>
      <div class="field">
        <label for="pinInput">Administrator PIN</label>
        <input id="pinInput" type="password" inputmode="numeric" class="mono-num" oninput="clearLocalAdminNotice()">
      </div>
      <button class="btn btn-primary" onclick="unlockAdmin()">Sign In</button>
    </div>
  </div>

  <div id="adminMainWrap" class="hidden">
    <div class="subtabs">
      <button id="subCards" class="subtab-btn active" onclick="switchAdminSub('cards')">Cards &amp; Sensors</button>
      <button id="subDoc" class="subtab-btn" onclick="switchAdminSub('doc')">Per-Card Archive</button>
      <button id="subAudit" class="subtab-btn" onclick="switchAdminSub('audit')">Audit Log</button>
    </div>

    <div id="admSubCards">
      <div class="panel">
        <div class="panel-section">
          <h2>Provision New Access Card</h2>
          <p class="desc">Writes diversified Sector 1 keys, ECIES private key, cardholder PIN verifier, and seals the initial encrypted payload.</p>
          <div class="grid-2">
            <div class="field"><label for="regLabel">Cardholder Name</label><input id="regLabel" type="text" maxlength="40" oninput="clearLocalAdminNotice()"></div>
            <div class="field"><label for="regPin">Card PIN (4–6 Digits)</label><input id="regPin" type="password" inputmode="numeric" maxlength="6" class="mono-num" oninput="clearLocalAdminNotice()"></div>
          </div>
          <div class="field"><label for="regTitle">Archive Title (Optional)</label><input id="regTitle" type="text" maxlength="60"></div>
          <div class="field"><label for="regBody">Confidential Message (Optional, max 240 chars)</label><textarea id="regBody" rows="2" maxlength="240"></textarea></div>
          <button class="btn btn-primary" onclick="startProvisionCard()">Provision &amp; Seal Card</button>
          <div id="provBanner" class="notice warn hidden" style="margin-top:12px;margin-bottom:0;"></div>
        </div>
        <div class="panel-section">
          <h2>Registered Access Cards</h2>
          <div class="table-wrap">
            <table><thead><tr><th>Cardholder</th><th>UID</th><th>Status</th><th></th></tr></thead><tbody id="tblCards"></tbody></table>
          </div>
        </div>
        <div class="panel-section">
          <h2>Optical Sensor Calibration (LDR)</h2>
          <div style="display:flex;align-items:center;justify-content:space-between;gap:12px;">
            <div><div style="font-size:13.5px;font-weight:600;">DO Pin Reading</div><div style="font-size:12px;color:var(--ink-muted);">Cover LDR with a black screen until status reads Dark.</div></div>
            <span id="ldrBadge" class="pill pill-wait">Dark</span>
          </div>
          <button class="btn btn-secondary btn-sm" style="margin-top:10px;" onclick="toggleLdrPolarity()">Invert DO Polarity</button>
        </div>
        <div class="panel-section">
          <h2>Buzzer Driver &amp; Test (GPIO 25)</h2>
          <div style="display:flex;align-items:center;justify-content:space-between;gap:12px;">
            <div><div style="font-size:13.5px;font-weight:600;">Driver Mode</div><div style="font-size:12px;color:var(--ink-muted);">Switch mode for passive or active-LOW buzzer modules.</div></div>
            <span id="buzBadge" class="pill pill-wait">Tone 2.4 kHz</span>
          </div>
          <div style="display:flex;gap:8px;margin-top:10px;">
            <button class="btn btn-secondary btn-sm" onclick="testBuzzer()">Test Buzzer</button>
            <button class="btn btn-secondary btn-sm" onclick="cycleBuzzerMode()">Switch Mode</button>
          </div>
        </div>
      </div>
    </div>

    <div id="admSubDoc" class="hidden">
      <div class="panel">
        <div class="panel-section">
          <h2>Update Per-Card Encrypted Archive</h2>
          <p class="desc">Messages are sealed immediately using the card's public key (ECIES Sealed Box) without requiring the physical card.</p>
          <div class="field"><label for="admCardSelect">Target Card</label><select id="admCardSelect" onchange="onCardSelectChange()"></select></div>
          <div class="field"><label for="admDocTitle">Archive Title</label><input id="admDocTitle" type="text" maxlength="60"></div>
          <div class="field"><label for="admDocBody">New Confidential Message (max 240 chars)</label><textarea id="admDocBody" rows="4" maxlength="240"></textarea></div>
          <button class="btn btn-primary" onclick="saveVaultDoc()">Encrypt &amp; Seal Message</button>
        </div>
      </div>
    </div>

    <div id="admSubAudit" class="hidden">
      <div class="panel">
        <div class="panel-section" style="display:flex;justify-content:space-between;align-items:center;">
          <h2 style="margin-bottom:0;">Security &amp; Access Audit</h2>
          <button class="btn btn-secondary btn-sm" onclick="resetAuditLogs()">Clear Logs</button>
        </div>
        <div class="table-wrap"><table><thead><tr><th>Time</th><th>Category</th><th>Detail</th></tr></thead><tbody id="tblAudit"></tbody></table></div>
      </div>
    </div>
  </div>
</main>

<script>
const encUtf8 = s => new TextEncoder().encode(s);
function bytesToHex(arr) { return Array.from(arr).map(b => b.toString(16).padStart(2, '0')).join('').toUpperCase(); }
function concatBytes(...arrays) { let t = 0; for (const a of arrays) t += a.length; const o = new Uint8Array(t); let off = 0; for (const a of arrays) { o.set(a, off); off += a.length; } return o; }
function sha256(bytes) {
  const K = [
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
  ];
  const H = [0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19];
  const bitLen = bytes.length * 8, padLen = ((bytes.length + 9 + 63) >> 6) << 6;
  const msg = new Uint8Array(padLen); msg.set(bytes); msg[bytes.length] = 0x80;
  const dv = new DataView(msg.buffer);
  dv.setUint32(padLen - 8, Math.floor(bitLen / 0x100000000), false);
  dv.setUint32(padLen - 4, bitLen >>> 0, false);
  const w = new Uint32Array(64), ror = (x, n) => (x >>> n) | (x << (32 - n));
  for (let off = 0; off < padLen; off += 64) {
    for (let i = 0; i < 16; i++) w[i] = dv.getUint32(off + i * 4, false);
    for (let i = 16; i < 64; i++) {
      const s0 = ror(w[i-15],7)^ror(w[i-15],18)^(w[i-15]>>>3);
      const s1 = ror(w[i-2],17)^ror(w[i-2],19)^(w[i-2]>>>10);
      w[i] = (w[i-16]+s0+w[i-7]+s1)>>>0;
    }
    let [a,b,c,d,e,f,g,h] = H;
    for (let i = 0; i < 64; i++) {
      const S1 = ror(e,6)^ror(e,11)^ror(e,25), ch = (e&f)^(~e&g), t1 = (h+S1+ch+K[i]+w[i])>>>0;
      const S0 = ror(a,2)^ror(a,13)^ror(a,22), maj = (a&b)^(a&c)^(b&c), t2 = (S0+maj)>>>0;
      h=g; g=f; f=e; e=(d+t1)>>>0; d=c; c=b; b=a; a=(t1+t2)>>>0;
    }
    H[0]=(H[0]+a)>>>0; H[1]=(H[1]+b)>>>0; H[2]=(H[2]+c)>>>0; H[3]=(H[3]+d)>>>0;
    H[4]=(H[4]+e)>>>0; H[5]=(H[5]+f)>>>0; H[6]=(H[6]+g)>>>0; H[7]=(H[7]+h)>>>0;
  }
  const out = new Uint8Array(32), odv = new DataView(out.buffer);
  for (let i = 0; i < 8; i++) odv.setUint32(i * 4, H[i], false);
  return out;
}

let adminToken = '', docFormLoaded = false, cachedCards = [], wasProvisioning = false;
let pollInFlight = false, pollTimer = null;
let localNotice = { msg: '', type: '', timer: null };
let activeErrSeq = 0, dismissedErrSeq = 0, activeOkSeq = 0, dismissedOkSeq = 0;

async function fetchTimeout(url, opts = {}, ms = 4000) {
  const ac = typeof AbortController !== 'undefined' ? new AbortController() : null;
  const t = ac ? setTimeout(() => ac.abort(), ms) : null;
  try {
    return await fetch(url, ac ? { ...opts, signal: ac.signal } : opts);
  } finally {
    if (t) clearTimeout(t);
  }
}

function renderAdminAlert(msg, type) {
  const el = document.getElementById('adminAlert');
  if (!msg) { el.classList.add('hidden'); return; }
  document.getElementById('adminAlertText').textContent = msg;
  el.className = 'notice ' + (type || '');
  el.classList.remove('hidden');
}
function setLocalAdminNotice(msg, type, ttlMs = 7000) {
  if (localNotice.timer) clearTimeout(localNotice.timer);
  localNotice = { msg, type, timer: null };
  renderAdminAlert(msg, type);
  if (msg && ttlMs > 0) {
    localNotice.timer = setTimeout(() => { localNotice.msg = ''; renderAdminAlert('', ''); }, ttlMs);
  }
}
function clearLocalAdminNotice() {
  if (localNotice.timer) clearTimeout(localNotice.timer);
  localNotice = { msg: '', type: '', timer: null };
  if ((!activeErrSeq || dismissedErrSeq === activeErrSeq) && (!activeOkSeq || dismissedOkSeq === activeOkSeq)) {
    renderAdminAlert('', '');
  }
}
function dismissAdminAlert() {
  if (activeErrSeq) dismissedErrSeq = activeErrSeq;
  if (activeOkSeq) dismissedOkSeq = activeOkSeq;
  clearLocalAdminNotice();
  renderAdminAlert('', '');
}
function switchAdminSub(s) {
  document.getElementById('subCards').classList.toggle('active', s === 'cards');
  document.getElementById('subDoc').classList.toggle('active', s === 'doc');
  document.getElementById('subAudit').classList.toggle('active', s === 'audit');
  document.getElementById('admSubCards').classList.toggle('hidden', s !== 'cards');
  document.getElementById('admSubDoc').classList.toggle('hidden', s !== 'doc');
  document.getElementById('admSubAudit').classList.toggle('hidden', s !== 'audit');
}
function onCardSelectChange() {
  const uid = document.getElementById('admCardSelect').value;
  const cur = cachedCards.find(c => c.uid === uid);
  if (cur) document.getElementById('admDocTitle').value = cur.docTitle || '';
}
async function apiPost(path, obj) {
  const p = new URLSearchParams();
  for (const k in obj) p.append(k, obj[k]);
  const hdrs = { 'Content-Type': 'application/x-www-form-urlencoded' };
  if (adminToken) hdrs['X-Admin-Token'] = adminToken;
  const res = await fetchTimeout(path, { method: 'POST', headers: hdrs, body: p.toString() }, 5000);
  const data = await res.json();
  if (res.status === 403 && adminToken && path !== '/api/admin/login') {
    adminToken = '';
    document.getElementById('adminLoginBox').classList.remove('hidden');
    document.getElementById('adminMainWrap').classList.add('hidden');
    setLocalAdminNotice('Administrator session expired. Please sign in again.', 'warn', 9000);
  }
  return data;
}

async function unlockAdmin() {
  const pin = document.getElementById('pinInput').value.trim();
  if (!pin) { setLocalAdminNotice('Enter the Administrator PIN first.', 'warn', 6000); return; }
  try {
    const ch = await (await fetchTimeout('/api/admin/challenge', { cache: 'no-store' }, 3000)).json();
    const proof = bytesToHex(sha256(concatBytes(encUtf8('ADM'), encUtf8(pin), encUtf8(ch.nonce))));
    const res = await apiPost('/api/admin/login', { proof });
    if (!res.ok) { setLocalAdminNotice(res.msg || 'Incorrect Administrator PIN.', 'err', 7000); return; }
    adminToken = res.token;
    document.getElementById('pinInput').value = '';
    clearLocalAdminNotice();
    docFormLoaded = false;
    pollState();
  } catch (e) {
    setLocalAdminNotice('Unable to reach device.', 'err', 6000);
  }
}

async function startProvisionCard() {
  const label = document.getElementById('regLabel').value.trim();
  const pin = document.getElementById('regPin').value.trim();
  const title = document.getElementById('regTitle').value.trim();
  const body = document.getElementById('regBody').value.trim();
  if (!label) { setLocalAdminNotice('Enter a cardholder name first.', 'warn', 6000); return; }
  if (!/^\d{4,6}$/.test(pin)) { setLocalAdminNotice('Card PIN must be 4 to 6 numeric digits.', 'warn', 6000); return; }
  const res = await apiPost('/api/admin/provision', { label, pin, title, body });
  if (!res.ok) setLocalAdminNotice(res.msg || 'Failed to start provisioning.', 'err', 7000);
  else clearLocalAdminNotice();
  pollState();
}
async function unquarantineCard(uid) { await apiPost('/api/admin/unquarantine', { uid }); pollState(); }
async function deleteCard(uid) { if (!confirm('Remove card ' + uid + '?')) return; await apiPost('/api/admin/delete_card', { uid }); pollState(); }
async function saveVaultDoc() {
  const uid = document.getElementById('admCardSelect').value;
  const title = document.getElementById('admDocTitle').value.trim();
  const body = document.getElementById('admDocBody').value.trim();
  if (!uid) { setLocalAdminNotice('No registered cards available.', 'warn', 6000); return; }
  const res = await apiPost('/api/admin/doc', { uid, title, body });
  if (!res.ok) setLocalAdminNotice(res.msg || 'Failed to seal message.', 'err', 7000);
  else { document.getElementById('admDocBody').value = ''; clearLocalAdminNotice(); }
  pollState();
}
async function resetAuditLogs() { clearLocalAdminNotice(); await apiPost('/api/admin/clear_audit', {}); pollState(); }
async function toggleLdrPolarity() { await apiPost('/api/admin/ldr_polarity', {}); pollState(); }
async function testBuzzer() { await apiPost('/api/admin/buzzer_test', {}); }
async function cycleBuzzerMode() { await apiPost('/api/admin/buzzer_mode', {}); pollState(); }

async function pollState() {
  if (pollInFlight) return;
  pollInFlight = true;
  if (pollTimer) { clearTimeout(pollTimer); pollTimer = null; }
  try {
    const hdrs = adminToken ? { 'X-Admin-Token': adminToken } : {};
    const res = await fetchTimeout('/api/state', { cache: 'no-store', headers: hdrs }, 2500);
    const s = await res.json();
    document.getElementById('connPill').classList.remove('off');
    document.getElementById('connText').textContent = 'Connected';

    if (s.admin) {
      document.getElementById('adminLoginBox').classList.add('hidden');
      document.getElementById('adminMainWrap').classList.remove('hidden');

      if (s.admin.adminAlert && s.admin.adminAlertSeq && s.admin.adminAlertSeq !== dismissedErrSeq) {
        activeErrSeq = s.admin.adminAlertSeq; activeOkSeq = 0;
        renderAdminAlert(s.admin.adminAlert, 'err');
      } else if (s.admin.adminOk && s.admin.adminOkSeq && s.admin.adminOkSeq !== dismissedOkSeq) {
        if (wasProvisioning && s.mode !== 'PROVISION') {
          document.getElementById('regLabel').value = '';
          document.getElementById('regPin').value = '';
          document.getElementById('regTitle').value = '';
          document.getElementById('regBody').value = '';
        }
        activeOkSeq = s.admin.adminOkSeq; activeErrSeq = 0;
        renderAdminAlert(s.admin.adminOk, 'ok');
      } else if (!s.admin.adminAlert && !s.admin.adminOk) {
        activeErrSeq = 0; activeOkSeq = 0;
        if (localNotice.msg) renderAdminAlert(localNotice.msg, localNotice.type);
        else renderAdminAlert('', '');
      }
      wasProvisioning = (s.mode === 'PROVISION');

      const lb = document.getElementById('ldrBadge');
      lb.textContent = s.ldrBright ? 'Bright' : 'Dark';
      lb.className = 'pill ' + (s.ldrBright ? 'pill-ok' : 'pill-wait');
      const bmNames = ['Tone 2.4 kHz', 'DC Active-HIGH', 'DC Active-LOW'];
      document.getElementById('buzBadge').textContent = bmNames[s.admin.buzzerMode || 0];

      cachedCards = s.admin.cards || [];
      const sel = document.getElementById('admCardSelect');
      const prevSel = sel.value;
      sel.innerHTML = cachedCards.length === 0
        ? '<option value="">No registered cards</option>'
        : cachedCards.map(c => `<option value="${esc(c.uid)}">${esc(c.label)} (${esc(c.uid)})</option>`).join('');
      if (prevSel && cachedCards.some(c => c.uid === prevSel)) sel.value = prevSel;
      if (!docFormLoaded && cachedCards.length > 0) {
        const cur = cachedCards.find(c => c.uid === sel.value) || cachedCards[0];
        document.getElementById('admDocTitle').value = cur.docTitle || '';
        docFormLoaded = true;
      }

      const pb = document.getElementById('provBanner');
      if (s.mode === 'PROVISION') {
        pb.classList.remove('hidden');
        pb.textContent = 'Tap MIFARE Classic card for ' + s.provLabel + ' (' + s.remSec + 's)...';
      } else pb.classList.add('hidden');

      const tc = document.getElementById('tblCards');
      tc.innerHTML = cachedCards.length === 0
        ? '<tr><td colspan="4" style="text-align:center;color:var(--ink-muted);padding:16px;">No registered cards yet.</td></tr>'
        : cachedCards.map(c => `
          <tr>
            <td><strong>${esc(c.label)}</strong></td>
            <td class="mono-num">${esc(c.uid)}</td>
            <td>${c.quarantined ? '<span class="pill pill-err">QUARANTINED</span>' : '<span class="pill pill-ok">Gen #' + c.gen + (c.hasPin ? ' · PIN' : '') + '</span>'}</td>
            <td style="text-align:right;white-space:nowrap;">
              ${c.quarantined ? `<button class="btn btn-secondary btn-sm" onclick="unquarantineCard('${esc(c.uid)}')">Unlock</button> ` : ''}
              <button class="btn btn-secondary btn-sm" onclick="deleteCard('${esc(c.uid)}')">Remove</button>
            </td>
          </tr>`).join('');

      const ta = document.getElementById('tblAudit');
      ta.innerHTML = (!s.audits || s.audits.length === 0)
        ? '<tr><td colspan="3" style="text-align:center;color:var(--ink-muted);padding:16px;">No audit events recorded.</td></tr>'
        : s.audits.map(a => `<tr><td class="mono-num" style="white-space:nowrap;color:var(--ink-muted);">${esc(a.time)}</td><td><span class="pill ${a.ok?'pill-ok':'pill-err'}">${esc(a.type)}</span></td><td>${esc(a.detail)}</td></tr>`).join('');
    } else if (adminToken) {
      adminToken = '';
      document.getElementById('adminLoginBox').classList.remove('hidden');
      document.getElementById('adminMainWrap').classList.add('hidden');
      setLocalAdminNotice('Administrator session expired. Please sign in again.', 'warn', 9000);
    }
  } catch (e) {
    document.getElementById('connPill').classList.add('off');
    document.getElementById('connText').textContent = 'Disconnected';
  } finally {
    pollInFlight = false;
    pollTimer = setTimeout(pollState, 500);
  }
}

function esc(s) { return String(s || '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c])); }
pollState();
</script>
</body>
</html>
)rawliteral";

// ============================================================================
// 3. LIVE TRACKER & WI-FI TRAFFIC MIRROR — http://192.168.4.1/tracker
//    Real-time node state, LDR telemetry, 2.4 GHz payload mirror, & audit feed.
// ============================================================================
const char TRACKER_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>TriVault · Live Tracker &amp; Traffic Mirror</title>
<style>
:root {
  --bg: #F4F6F9; --surface: #FFFFFF; --surface-subtle: #F8FAFC;
  --ink: #0F172A; --ink-secondary: #475569; --ink-muted: #64748B;
  --line: #E2E8F0; --navy: #0B1F3A;
  --emerald: #047857; --emerald-bg: #ECFDF5; --emerald-line: #A7F3D0;
  --amber: #B45309; --amber-bg: #FFFBEB; --amber-line: #FDE68A;
  --crimson: #B91C1C; --crimson-bg: #FEF2F2; --crimson-line: #FECACA;
  --mono: ui-monospace, 'Cascadia Mono', Consolas, monospace;
  --sans: system-ui, -apple-system, 'Segoe UI', Roboto, sans-serif;
}
* { box-sizing: border-box; margin: 0; padding: 0; }
body { font-family: var(--sans); background: var(--bg); color: var(--ink); line-height: 1.5; padding-bottom: 48px; }
.app-header { background: var(--surface); border-bottom: 1px solid var(--line); position: sticky; top: 0; z-index: 20; }
.header-inner { max-width: 780px; margin: 0 auto; padding: 13px 18px; display: flex; align-items: center; justify-content: space-between; gap: 12px; }
.brand { display: flex; align-items: center; gap: 10px; }
.brand-mark { width: 32px; height: 32px; border-radius: 8px; background: var(--navy); color: #FFF; display: grid; place-items: center; flex-shrink: 0; }
.brand-name { font-size: 15px; font-weight: 700; letter-spacing: -0.015em; line-height: 1.2; }
.brand-sub { font-size: 12px; color: var(--ink-muted); }
.conn-pill { display: inline-flex; align-items: center; gap: 6px; font-size: 12px; font-weight: 600; padding: 4px 10px; border-radius: 999px; background: var(--emerald-bg); border: 1px solid var(--emerald-line); color: var(--emerald); }
.conn-pill.off { background: var(--surface-subtle); border-color: var(--line); color: var(--ink-muted); }
.conn-dot { width: 7px; height: 7px; border-radius: 50%; background: #10B981; }
.conn-pill.off .conn-dot { background: #94A3B8; }
.wrap { max-width: 780px; margin: 0 auto; padding: 18px 18px 0; }
.panel { background: var(--surface); border: 1px solid var(--line); border-radius: 14px; overflow: hidden; margin-bottom: 16px; }
.panel-section { padding: 18px 20px; }
h2 { font-size: 16.5px; font-weight: 700; letter-spacing: -0.02em; margin-bottom: 5px; }
.desc { font-size: 13.5px; color: var(--ink-secondary); margin-bottom: 14px; }
.notice { display: flex; align-items: flex-start; justify-content: space-between; gap: 10px; padding: 11px 14px; border-radius: 10px; font-size: 13px; font-weight: 500; margin-bottom: 14px; border: 1px solid var(--line); background: var(--surface-subtle); }
.notice.err { background: var(--crimson-bg); border-color: var(--crimson-line); color: #7F1D1D; }
.notice-x { background: transparent; border: none; color: inherit; font-size: 16px; line-height: 1; cursor: pointer; opacity: 0.65; padding: 0 2px; flex-shrink: 0; }
.stat-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; margin-bottom: 16px; }
.stat-card { background: var(--surface); border: 1px solid var(--line); border-radius: 12px; padding: 13px 16px; display: flex; align-items: center; justify-content: space-between; gap: 10px; }
.stat-label { font-size: 12.5px; font-weight: 600; color: var(--ink-secondary); }
.mono-num { font-family: var(--mono) !important; font-variant-numeric: tabular-nums; }
.pill { display: inline-flex; align-items: center; font-size: 11.5px; font-weight: 600; padding: 3px 9px; border-radius: 999px; white-space: nowrap; }
.pill-ok { background: var(--emerald-bg); color: var(--emerald); }
.pill-warn { background: var(--amber-bg); color: var(--amber); }
.pill-wait { background: #F1F5F9; color: var(--ink-secondary); }
.pill-err { background: var(--crimson-bg); color: var(--crimson); }
.sniffer-box { background: #0B1120; color: #E2E8F0; border-radius: 10px; padding: 13px 14px; font-family: var(--mono); font-size: 11.5px; line-height: 1.55; max-height: 320px; overflow-y: auto; }
.pkt-row { padding: 7px 0; border-bottom: 1px solid #1E293B; }
.pkt-row:last-child { border-bottom: none; }
.pkt-meta { color: #93C5FD; font-weight: 700; }
.pkt-hex { color: #FDE68A; word-break: break-all; margin-top: 2px; }
.table-wrap { overflow-x: auto; }
table { width: 100%; border-collapse: collapse; font-size: 13px; }
th, td { text-align: left; padding: 10px 9px; border-bottom: 1px solid var(--line); vertical-align: middle; }
th { font-size: 12px; font-weight: 600; color: var(--ink-muted); background: var(--surface-subtle); }
tr:last-child td { border-bottom: none; }
.hidden { display: none !important; }
</style>
</head>
<body>

<header class="app-header">
  <div class="header-inner">
    <div class="brand">
      <div class="brand-mark" aria-hidden="true">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
          <polyline points="22 12 18 12 15 21 9 3 6 12 2 12"/>
        </svg>
      </div>
      <div>
        <div class="brand-name">TriVault Tracker</div>
        <div class="brand-sub">2.4 GHz Wi-Fi Traffic Mirror &amp; Security Telemetry</div>
      </div>
    </div>
    <div id="connPill" class="conn-pill"><span class="conn-dot"></span><span id="connText">Connected</span></div>
  </div>
</header>

<main class="wrap">
  <div id="trackerAlert" class="notice err hidden">
    <span id="trackerAlertText"></span>
    <button class="notice-x" onclick="dismissTrackerAlert()" aria-label="Close">&times;</button>
  </div>

  <div class="stat-grid">
    <div class="stat-card">
      <span class="stat-label">Node State</span>
      <span id="modeBadge" class="pill pill-wait">IDLE</span>
    </div>
    <div class="stat-card">
      <span class="stat-label">Optical Sensor (LDR)</span>
      <span id="ldrBadge" class="pill pill-wait">Dark</span>
    </div>
  </div>

  <div class="panel">
    <div class="panel-section">
      <h2>2.4 GHz Wi-Fi Payload Mirror</h2>
      <p class="desc">Displays live over-the-air protocol payloads. Network eavesdroppers observe only X25519 Commit-Before-Reveal exchanges, PIN proofs, and random ciphertext.</p>
      <div id="snifferLog" class="sniffer-box"><div style="color:#64748B;">No packets captured in this session yet.</div></div>
    </div>
  </div>

  <div class="panel">
    <div class="panel-section">
      <h2>Security Event &amp; Audit Feed</h2>
      <div class="table-wrap">
        <table><thead><tr><th>Time</th><th>Category</th><th>Detail</th></tr></thead><tbody id="tblAudit"></tbody></table>
      </div>
    </div>
  </div>
</main>

<script>
let activeTrackerSeq = 0, dismissedTrackerSeq = 0, pollInFlight = false, pollTimer = null;

async function fetchTimeout(url, opts = {}, ms = 2500) {
  const ac = typeof AbortController !== 'undefined' ? new AbortController() : null;
  const t = ac ? setTimeout(() => ac.abort(), ms) : null;
  try {
    return await fetch(url, ac ? { ...opts, signal: ac.signal } : opts);
  } finally {
    if (t) clearTimeout(t);
  }
}

function dismissTrackerAlert() {
  if (activeTrackerSeq) dismissedTrackerSeq = activeTrackerSeq;
  document.getElementById('trackerAlert').classList.add('hidden');
}

async function pollState() {
  if (pollInFlight) return;
  pollInFlight = true;
  if (pollTimer) { clearTimeout(pollTimer); pollTimer = null; }
  try {
    const res = await fetchTimeout('/api/state', { cache: 'no-store' }, 2500);
    const s = await res.json();
    document.getElementById('connPill').classList.remove('off');
    document.getElementById('connText').textContent = 'Connected';

    const al = document.getElementById('trackerAlert');
    if (s.trackerAlert && s.trackerAlertSeq && s.trackerAlertSeq !== dismissedTrackerSeq) {
      activeTrackerSeq = s.trackerAlertSeq;
      document.getElementById('trackerAlertText').textContent = s.trackerAlert;
      al.classList.remove('hidden');
    } else if (!s.trackerAlert) {
      activeTrackerSeq = 0;
      al.classList.add('hidden');
    }

    const mb = document.getElementById('modeBadge');
    mb.textContent = s.mode || 'IDLE';
    mb.className = 'pill ' + (s.mode === 'UNLOCKED' ? 'pill-ok' : s.mode === 'ALARM' ? 'pill-err' : s.mode === 'IDLE' ? 'pill-wait' : 'pill-warn');

    const lb = document.getElementById('ldrBadge');
    lb.textContent = s.ldrBright ? 'Bright' : 'Dark';
    lb.className = 'pill ' + (s.ldrBright ? 'pill-ok' : 'pill-wait');

    const sn = document.getElementById('snifferLog');
    if (s.packets && s.packets.length > 0) {
      sn.innerHTML = s.packets.map(p => `<div class="pkt-row"><div class="pkt-meta">[${esc(p.time)}] ${esc(p.dir)} · ${esc(p.label)}</div><div class="pkt-hex">${esc(p.hex)}</div></div>`).join('');
    } else {
      sn.innerHTML = '<div style="color:#64748B;">No packets captured in this session yet.</div>';
    }

    const ta = document.getElementById('tblAudit');
    ta.innerHTML = (!s.audits || s.audits.length === 0)
      ? '<tr><td colspan="3" style="text-align:center;color:var(--ink-muted);padding:16px;">No audit events recorded.</td></tr>'
      : s.audits.map(a => `<tr><td class="mono-num" style="white-space:nowrap;color:var(--ink-muted);">${esc(a.time)}</td><td><span class="pill ${a.ok?'pill-ok':'pill-err'}">${esc(a.type)}</span></td><td>${esc(a.detail)}</td></tr>`).join('');
  } catch (e) {
    document.getElementById('connPill').classList.add('off');
    document.getElementById('connText').textContent = 'Disconnected';
  } finally {
    pollInFlight = false;
    pollTimer = setTimeout(pollState, 500);
  }
}

function esc(s) { return String(s || '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c])); }
pollState();
</script>
</body>
</html>
)rawliteral";

#endif // WEB_UI_H
