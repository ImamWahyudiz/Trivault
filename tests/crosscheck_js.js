// Runs the real client JS from web_ui.h and prints the same vectors as host_test.cpp
const fs = require('fs'), vm = require('vm');
const src = fs.readFileSync(process.argv[2], 'utf8');
const start = src.indexOf('<script>', src.indexOf('USER_HTML')) + 8;
const end = src.indexOf('let isTransmitting', start);
const ctx = { window: { crypto: require('crypto').webcrypto }, crypto: require('crypto').webcrypto, TextEncoder, BigInt, console };
vm.createContext(ctx);
vm.runInContext(src.slice(start, end) + '\nthis.api={sha256,hmacSha256,x25519,x25519Pub,hexToBytes,bytesToHex,concatBytes,encUtf8};', ctx);
const { sha256, hmacSha256, x25519, x25519Pub, hexToBytes, bytesToHex, concatBytes, encUtf8 } = ctx.api;
const seq = (n, b) => Uint8Array.from({ length: n }, (_, i) => b + i);
const aPriv = hexToBytes('77076D0A7318A57D3C16C17251B26645DF4C2F87EBC0992AB177FBA51DB92C2A');
const bPriv = hexToBytes('5DAB087E624A8A4B79E17F8B83800EE66F3BB1292618B6FD1C2F8B27FF88E0EB');
const aPub = x25519Pub(aPriv), bPub = x25519Pub(bPriv), kX = x25519(aPriv, bPub);
const salt = Uint8Array.from([1,2,3,4,5,6,7,8]);
const pinHash = sha256(concatBytes(encUtf8('CARDPIN'), salt, encUtf8('482915')));
const rc = seq(16, 0x20), rs = seq(16, 0x30), tapN = seq(16, 0x10);
const kPin = sha256(concatBytes(encUtf8('PINKEY'), kX, rc, rs));
const kMac = sha256(concatBytes(encUtf8('TMAC'), seq(32, 0x40)));
const got = {
  pinProof: bytesToHex(hmacSha256(kPin, concatBytes(encUtf8('PINPROOF'), pinHash, tapN, aPub, bPub))),
  transportTag: bytesToHex(hmacSha256(kMac, concatBytes(seq(16, 0x50), seq(40, 0x60)))),
};
// Expected values are printed by tests/host_test.cpp (C firmware implementation).
const expected = {
  pinProof: '40C3B155EB3CEB7180F8F8530AF81454C00A334D5095EE70974E234BAB25EECF',
  transportTag: '9530A7BEE01F1B564BA8870CE9627A060A4CAF68FA0551C031FD45FEC8FD3F09',
};
let failed = 0;
for (const k of Object.keys(expected)) {
  const ok = got[k] === expected[k];
  if (!ok) failed++;
  console.log((ok ? 'PASS ' : 'FAIL ') + k + ' ' + got[k]);
}
process.exit(failed ? 1 : 0);
