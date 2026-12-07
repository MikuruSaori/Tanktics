'use strict';
const fs = require('node:fs'), path = require('node:path'), zlib = require('node:zlib');
const crypto = require('node:crypto'), assert = require('node:assert/strict');
const [manifestFile, output, executableHash] = process.argv.slice(2);
if (!manifestFile || !output || !/^[a-f0-9]{64}$/i.test(executableHash || '')) {
  throw Error('Usage: node scripts/audit-windows-package.cjs manifest.json package-folder executable-sha256');
}
const hash = bytes => crypto.createHash('sha256').update(bytes).digest('hex').toUpperCase();
const manifest = JSON.parse(fs.readFileSync(manifestFile));
const binaries = ['tanktics-menu.exe', 'SDL3.dll', 'libc++.dll', 'libunwind.dll', 'SDL3-LICENSE.txt', 'LLVM-MinGW-LICENSE.txt'];
function zipEntries(bytes) {
  let end = bytes.length - 22;
  while (end >= Math.max(0, bytes.length - 65558) && bytes.readUInt32LE(end) !== 0x06054b50) end--;
  assert(end >= 0, 'ZIP directory absent');
  let at = bytes.readUInt32LE(end + 16);
  const result = new Map();
  for (let i = 0; i < bytes.readUInt16LE(end + 10); i++) {
    assert.equal(bytes.readUInt32LE(at), 0x02014b50);
    const length = bytes.readUInt16LE(at + 28), extra = bytes.readUInt16LE(at + 30), comment = bytes.readUInt16LE(at + 32);
    const name = bytes.subarray(at + 46, at + 46 + length).toString();
    assert(!name.startsWith('/') && !name.includes('\\') && !name.split('/').includes('..'), 'Unsafe ZIP name');
    assert(!result.has(name), 'Duplicate ZIP member');
    result.set(name, {method: bytes.readUInt16LE(at + 10), compressed: bytes.readUInt32LE(at + 20), size: bytes.readUInt32LE(at + 24), local: bytes.readUInt32LE(at + 42)});
    at += 46 + length + extra + comment;
  }
  return result;
}
function audit(file, expected) {
  const bytes = fs.readFileSync(file), entries = zipEntries(bytes);
  assert.equal(entries.size, expected.size, 'Unexpected or missing package files');
  for (const [name, record] of entries) {
    assert(expected.has(name), 'File outside runtime allowlist: ' + name);
    assert.equal(bytes.readUInt32LE(record.local), 0x04034b50);
    const start = record.local + 30 + bytes.readUInt16LE(record.local + 26) + bytes.readUInt16LE(record.local + 28);
    const compressed = bytes.subarray(start, start + record.compressed);
    assert(record.method === 0 || record.method === 8, 'Unsupported ZIP compression');
    const data = record.method === 8 ? zlib.inflateRawSync(compressed) : compressed;
    assert.equal(data.length, record.size);
    assert.equal(hash(data), expected.get(name), 'ZIP contents differ: ' + name);
  }
  return {bytes: bytes.length, sha256: hash(bytes), files: entries.size, everyFileHashVerified: true};
}
const full = new Map(manifest.files.map(file => [file.path, file.sha256.toUpperCase()]));
assert.equal(full.size, manifest.count);
const seed = 'F087FFB29050FF1A8AF73339B78B6F0F1556775DEA9942C5593C2A3E7783334D';
full.set('game/data/hstable', seed);
for (const name of ['Tanktics.exe', 'START-HERE.txt', ...binaries.map(name => 'native-prototype/bin/' + name)]) {
  full.set(name, hash(fs.readFileSync(path.join(output, 'windows-full', name))));
}
assert.equal(full.get('native-prototype/bin/tanktics-menu.exe'), executableHash.toUpperCase());
const update = new Map([...binaries, 'UPDATE.txt'].map(name => [name, hash(fs.readFileSync(path.join(output, 'windows-update', name)))]));
assert.equal(update.get('tanktics-menu.exe'), executableHash.toUpperCase());
const record = {full: audit(path.join(output, 'Tanktics-Windows.zip'), full), update: audit(path.join(output, 'Tanktics-Windows-Update.zip'), update), runtimeVersion: manifest.version, noPrivateState: true, originalLeaderboardSeed: seed};
fs.writeFileSync(path.join(output, 'windows-package-audit.json'), JSON.stringify(record, null, 2));
console.log(JSON.stringify(record));
