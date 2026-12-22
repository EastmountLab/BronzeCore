# WebAssembly

BronzeCore có target WASM độc lập, không yêu cầu WASI, Emscripten,
npm package hay runtime JavaScript cụ thể. Cần Clang với backend wasm32
và LLD để build. Node.js chỉ cần để chạy test WASM.

```sh
meson setup build -Dwasm=true
meson compile -C build
meson test -C build --suite wasm --print-errorlogs
```

Hai file cần phân phối là `build/bronzecore.wasm` và `build/engine.mjs`.
`meson install -C build` cũng cài chúng vào `share/bronzecore/wasm/`
(tương đối với prefix và datadir được cấu hình).

## Dùng trong browser

```js
import { createEngine } from "./engine.mjs";

const source = await fetch("./bronzecore.wasm").then(r => r.arrayBuffer());
const core = await createEngine(source, { keymap: "telex", config: 0 });
for (const key of "tieengs") core.key(key);
console.log(core.render());     // tiếng
console.log(core.commit(true)); // NFD
core.reset();
```

`createEngine(source, options)` nhận BufferSource hoặc
`WebAssembly.Module`. Có thể compile module một lần rồi tạo nhiều instance;
mỗi instance giữ riêng một state gõ và các buffer cố định, không có allocator,
không import từ host và không tăng linear memory (64 KiB).

## API ES module

| Phương thức / thuộc tính | Ý nghĩa |
| --- | --- |
| `key(key)` | Xử lý một phím, trả boolean consumed. |
| `edit(key, nfd?)` | Xử lý một phím, trả `{boundary, deleteChars, insertBytes, insert}`. |
| `render(nfd?)` | Lấy text đang soạn. |
| `commit(nfd?)` | Lấy text kết thúc, không tự reset. |
| `raw()` | Lấy chuỗi phím gốc. |
| `reset()` | Xóa state hiện tại, giữ cấu hình và ruleset. |
| `setKeymap(name)`, `setPreset(name)` | Chọn `telex`, `vni`, `viqr` hoặc `merged`. |
| `setRules(rules)`, `getRules()` | Đặt/lấy bản sao `Uint16Array` chứa packed rules, tối đa 255. |
| `config`, `setConfig(value)`, `getConfig()` | Cấu hình `uint16` theo API BronzeCore. |
| `nfd` | Boolean, mặc định false; form dùng khi không truyền tham số `nfd`. |
| `serializeProfile()`, `deserializeProfile(bytes)` | Lưu/đọc profile BCRP v1 dưới dạng `Uint8Array`. |

Phím là một ký tự ASCII hoặc mã số 0–255 (8 là Backspace, bit 128
cho explicit escape theo API C). Boundary hoặc trạng thái đầy được trả cho
frontend; frontend tự commit/reset, xử lý phím phân cách và cập nhật editor.
`deleteChars` tính theo đơn vị delta đã chọn trong config,
`insertBytes` luôn là số byte UTF-8, không phải số UTF-16 JS.
Giữ nguyên output form trong một phiên gõ nếu đang áp dụng delta;
khi đổi form, đồng bộ lại editor bằng `render()`.

Ruleset/profile hợp lệ được áp dụng cùng việc reset state; config thay đổi
cũng reset state. Dữ liệu không hợp lệ báo exception, giữ nguyên state, rules
và config cũ. Profile không chứa state gõ. Bản WASM này expose API composition,
delta, preset/custom rules và profile; các API C còn lại không nằm trong
wrapper JavaScript này.

## Kiểm thử

Suite WASM xác nhận không có import, memory không grow, nhiều instance
độc lập, kiểm tra rules/profile và replay từng witness từ corpus sinh
bằng generator native. Mỗi witness chạy cả NFC và NFD qua hai đường
key/commit và edit delta.

### Foreign onsets

Config bit 15 (`0x8000`) enables f/j/w/z as single-letter onsets. Default off;
other spelling and keymap policies stay unchanged. The bit is saved in profiles.
