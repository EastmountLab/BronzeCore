/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
// Node is only the test runner; the public wrapper uses browser-native APIs.
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { resolve } from "node:path";
import { pathToFileURL } from "node:url";

const [wasmPath, wrapperPath, corpusPath, dictionaryPath] = process.argv.slice(2);
const wasm = await readFile(wasmPath);
const { createEngine } = await import(pathToFileURL(resolve(wrapperPath)));
const module = await WebAssembly.compile(wasm);
assert.deepEqual(WebAssembly.Module.imports(module), [], "no imported functions or memory");
const raw = await WebAssembly.instantiate(module, {});
const memory = raw.exports.memory;
assert.equal(memory.buffer.byteLength, 65536);
assert.throws(() => memory.grow(1), RangeError);
const abi = raw.exports;
assert.equal(abi.bc_rules_count(), 14);
assert(abi.bc_key(97)); // 'a'
assert.equal(abi.bc_edit(97, 0), 0); // 'aa' -> 'â'
assert(abi.bc_delete_chars() > 0);
assert(abi.bc_output_bytes() > 0);
assert(abi.bc_key(115)); // 's'
assert.equal(abi.bc_delete_chars(), 0);
assert.equal(abi.bc_output_bytes(), 0);
assert(abi.bc_render(0) > 0);
assert.equal(abi.bc_delete_chars(), 0);
assert.equal(new TextDecoder().decode(
  new Uint8Array(memory.buffer, abi.bc_output_ptr(), abi.bc_output_bytes())), "ấ");

const engine = await createEngine(module);
const other = await createEngine(wasm, { keymap: "vni" });
for (const key of "tieengs") assert(engine.key(key));
for (const key of "viet65") assert(other.key(key));
assert.equal(engine.commit(), "tiếng");
assert.equal(engine.raw(), "tieengs");
assert.equal(other.commit(), "việt");
assert.equal(engine.key(" "), false);
assert.equal(engine.render(), "tiếng");
assert.equal(engine.commit(true), "tiếng".normalize("NFD"));
assert.equal(engine.edit(8).boundary, false);
assert.equal(engine.render(), "tiêng");
assert.throws(() => engine.key("é"), RangeError);
assert.throws(() => engine.key(-1), RangeError);
assert.throws(() => engine.key(256), RangeError);

engine.setKeymap("merged");
assert.equal(engine.getRules().length, 40);
for (const key of "tieng61") assert(engine.key(key));
assert.equal(engine.commit(), "tiếng");
engine.reset();
for (const key of "vie^t.") assert(engine.key(key));
assert.equal(engine.commit(), "việt");

const good = new Uint16Array([0x3161, 0x1073]);
engine.setRules(good);
engine.config = 0x4124;
for (const key of "aas") assert(engine.key(key));
assert.equal(engine.render(), "ấ");
const profile = engine.serializeProfile();
assert.deepEqual([...profile], [
  0x42, 0x43, 0x52, 0x50, 1, 0x24, 0x41, 2, 0, 0x61, 0x31, 0x73, 0x10,
]);
assert.deepEqual(engine.getRules(), good);
// Returned buffers are host-owned copies.
engine.getRules()[0] = 0;
engine.serializeProfile()[0] = 0;
assert.deepEqual(engine.getRules(), good);
assert.deepEqual(engine.serializeProfile(), profile);
// Failed mutations must not change rules, config, or the composing word.
assert.throws(() => engine.setRules(new Uint16Array([0x1073, 0x3161])), RangeError);
assert.throws(() => engine.setRules(new Uint16Array([0xffff])), RangeError);
assert.throws(() => engine.setRules(new Uint16Array([0x1080])), RangeError);
assert.throws(() => engine.setRules(new Uint16Array(256)), RangeError);
assert.throws(() => engine.setConfig(0x8003), RangeError);
assert.throws(() => engine.setConfig(0x10000), RangeError);
for (let i = 0; i < profile.length; ++i)
  assert.throws(() => engine.deserializeProfile(profile.subarray(0, i)), RangeError);
const bad = profile.slice();
bad[4] = 2;
assert.throws(() => engine.deserializeProfile(bad), RangeError);
assert.equal(engine.getConfig(), 0x4124);
engine.setConfig(0x4124); // no change must preserve state
assert.equal(engine.render(), "ấ");
assert.deepEqual(engine.getRules(), good);

other.deserializeProfile(profile);
assert.equal(other.raw(), "");
assert.equal(other.config, 0x4124);
assert.deepEqual(other.getRules(), good);
for (const key of "aas") assert(other.key(key));
assert.equal(other.render(), "ấ");
other.setRules(new Uint16Array(0));
assert.equal(other.getRules().length, 0);
other.setRules(new Uint16Array(255).fill(0x1073));
assert.equal(other.getRules().length, 255);
assert.equal(other.serializeProfile().length, 519);

const dictionary = (await readFile(dictionaryPath, "utf8"))
  .replace(/^\uFEFF/, "").trim().split(/\s+/u);
const words = new Set(dictionary);
const rows = (await readFile(corpusPath, "utf8")).trimEnd().split("\n");
const seen = new Set();
const encoder = new TextEncoder();
let replayCount = 0;

for (const row of rows) {
  const [preset, style, word, keys, extra] = row.split("\t");
  assert.equal(extra, undefined, row);
  assert(words.has(word), row);
  assert(["telex", "vni", "viqr"].includes(preset), row);
  assert(!seen.has(preset + "\0" + word), row);
  seen.add(preset + "\0" + word);
  assert(["traditional", "modern"].includes(style), row);
  assert(keys.length > 0, row);
  const cfg = (1 << 11) | (style === "modern" ? 1 << 2 : 0);
  engine.setPreset(preset);
  engine.setConfig(cfg);

  for (const nfd of [false, true]) {
    const expected = nfd ? word.normalize("NFD") : word;
    engine.nfd = nfd;
    engine.reset();
    // Replay the key-only path separately from the edit path.
    for (const key of keys) assert(engine.key(key), row);
    assert.equal(engine.commit(), expected, row);
    ++replayCount;
    engine.reset();
    let current = new Uint8Array();
    const decoder = new TextDecoder("utf-8", { fatal: true });
    for (const key of keys) {
      const delta = engine.edit(key);
      assert(!delta.boundary, row);
      assert(delta.deleteChars <= current.length, row);
      const insert = encoder.encode(delta.insert);
      assert.equal(insert.length, delta.insertBytes, row);
      const keep = current.length - delta.deleteChars;
      const next = new Uint8Array(keep + insert.length);
      next.set(current.subarray(0, keep));
      next.set(insert, keep);
      current = next;
      assert.equal(decoder.decode(current), engine.render(), row);
    }
    assert.equal(decoder.decode(current), expected, row);
    assert.equal(engine.commit(), expected, row);
    ++replayCount;
  }
}
assert.equal(seen.size, words.size * 3);
assert.equal(replayCount, words.size * 3 * 4);
console.log(`WASM: ${words.size} words, ${rows.length} keymap witnesses, ${replayCount} NFC/NFD replays`);

// Optional foreign onsets survive strict commit and profile round-trip.
engine.setPreset("telex");
engine.setConfig(0x8060);
for (const key of "zuif") assert(engine.key(key));
assert.equal(engine.commit(false), "zùi");
assert.equal(engine.commit(true), "zùi".normalize("NFD"));
const foreignProfile = engine.serializeProfile();
assert.equal(foreignProfile[6], 0x80);
const loadedForeign = await createEngine(module);
loadedForeign.deserializeProfile(foreignProfile);
for (const key of "feens") loadedForeign.key(key);
assert.equal(loadedForeign.commit(), "fến");
engine.setConfig(0x0060);
for (const key of "zuif") engine.key(key);
assert.equal(engine.commit(false), "zuif");
