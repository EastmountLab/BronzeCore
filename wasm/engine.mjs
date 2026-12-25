/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
// Standalone browser/Node ES module. Each instance has independent storage.
const presets = ["telex", "vni", "viqr", "merged"];
const MAX_RULES = 255;
const PROFILE_CAPACITY = 9 + MAX_RULES * 2;

function keyCode(key) {
  let value = key;
  if (typeof key === "string") {
    if (key.length !== 1 || key.charCodeAt(0) > 127)
      throw new RangeError("expected one ASCII key");
    value = key.charCodeAt(0);
  }
  if (!Number.isInteger(value) || value < 0 || value > 255)
    throw new RangeError("expected one ASCII key or its numeric code");
  return value;
}

export async function createEngine(source, {
  keymap = "telex", config = 0, nfd = false,
} = {}) {
  const result = await WebAssembly.instantiate(source, {});
  const { exports: e } = result instanceof WebAssembly.Instance
    ? result : result.instance;
  const decoder = new TextDecoder("utf-8", { fatal: true });
  const bytes = (ptr, count) => new Uint8Array(e.memory.buffer, ptr, count);
  const output = () => decoder.decode(bytes(e.bc_output_ptr(), e.bc_output_bytes()));
  let decomposed = false;

  function setPreset(name) {
    const id = presets.indexOf(name);
    if (id < 0 || !e.bc_preset(id))
      throw new RangeError("unknown keymap preset");
  }

  function setConfig(value) {
    if (!Number.isInteger(value) || value < 0 || value > 65535 ||
        !e.bc_set_config(value))
      throw new RangeError("invalid packed configuration");
  }

  function getConfig() { return e.bc_config(); }

  const engine = {
    reset() { e.bc_reset(); },
    setPreset,
    setKeymap: setPreset,
    setConfig,
    getConfig,
    get config() { return getConfig(); },
    set config(value) { setConfig(value); },
    get nfd() { return decomposed; },
    set nfd(value) {
      if (typeof value !== "boolean") throw new TypeError("nfd must be boolean");
      decomposed = value;
    },
    getRules() {
      const count = e.bc_rules_count();
      const data = new DataView(e.memory.buffer, e.bc_rules_ptr(), count * 2);
      return Uint16Array.from({ length: count }, (_, i) => data.getUint16(i * 2, true));
    },
    setRules(rules) {
      if (!(rules instanceof Uint16Array))
        throw new TypeError("rules must be Uint16Array");
      if (rules.length > MAX_RULES)
        throw new RangeError("keymap limited to 255 packed rules");
      const data = new DataView(e.memory.buffer, e.bc_rules_staging_ptr(), rules.length * 2);
      for (let i = 0; i < rules.length; ++i) data.setUint16(i * 2, rules[i], true);
      if (!e.bc_set_rules(rules.length))
        throw new RangeError("invalid or unsorted rules");
    },
    key(key) { return !!e.bc_key(keyCode(key)); },
    edit(key, useNfd = decomposed) {
      const boundary = !!e.bc_edit(keyCode(key), Number(!!useNfd));
      return {
        boundary,
        deleteChars: e.bc_delete_chars(),
        insertBytes: e.bc_output_bytes(),
        insert: output(),
      };
    },
    render(useNfd = decomposed) {
      e.bc_render(Number(!!useNfd));
      return output();
    },
    commit(useNfd = decomposed) {
      e.bc_commit(Number(!!useNfd));
      return output();
    },
    raw() {
      e.bc_raw();
      return output();
    },
    serializeProfile() {
      const length = e.bc_profile_serialize();
      if (!length) throw new Error("failed to serialize active profile");
      return bytes(e.bc_profile_ptr(), length).slice();
    },
    deserializeProfile(profile) {
      if (!(profile instanceof Uint8Array))
        throw new TypeError("profile must be Uint8Array");
      if (profile.length > PROFILE_CAPACITY)
        throw new RangeError("profile exceeds the adapter capacity");
      bytes(e.bc_profile_ptr(), profile.length).set(profile);
      if (!e.bc_profile_deserialize(profile.length))
        throw new RangeError("invalid profile or unsupported version");
    },
  };
  setPreset(keymap);
  setConfig(config);
  engine.nfd = nfd;
  return engine;
}
