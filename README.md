# BronzeCore

Thư viện ghép tiếng Việt từ phím gõ, viết bằng C89. BronzeCore nhận keymap và
cấu hình, rồi trả văn bản Unicode hoặc một edit delta để frontend áp dụng.
Thư viện không cấp phát heap và không có state toàn cục có thể thay đổi.
Mỗi phiên gõ giữ state riêng; các bảng bất biến có thể dùng chung.

## Tính năng

### Kiểu gõ và đặt dấu

- **Telex, VNI, VIQR, kiểu gõ tự định nghĩa:** dùng bảng có sẵn hoặc bảng luật 16 bit do ứng dụng cấp. Có API gộp nhiều kiểu gõ, trả riêng các luật xung đột, không tự chọn luật thắng. Có chỉ mục phím tùy chọn.
- **Đặt dấu oà, uý:** chọn kiểu mới (`hoà, khoẻ, thuỷ`) hoặc kiểu cũ (`hòa, khỏe, thủy`). Dấu có thể nhập sau chữ cần đánh dấu; có tùy chọn chờ dấu thanh nhập trước nguyên âm và xử lý `u` trong `qu`.
- **Đặt dấu tự do (Free Marking):** áp luật mũ, trăng, móc theo bảng gõ mà không dò âm tiết trước khi sửa. Tùy chọn này độc lập với kiểm tra chính tả và khôi phục phím.
- **Kiểm tra chính tả:** tắt, kiểm tra nới lỏng hoặc kiểm tra nghiêm ngặt theo cấu trúc âm tiết. **Cho phép f/j/w/z làm phụ âm đầu** là tùy chọn riêng, mặc định tắt; không nới luật vần, phụ âm cuối hay dấu thanh.
- **Tự động khôi phục phím với từ sai:** tắt, khôi phục khi chốt, hoặc khôi phục ngay. API cũng cho lấy chuỗi phím gốc hoặc yêu cầu khôi phục thủ công.
- **Xóa dấu, gõ đè dấu và gõ lặp để hoàn tác:** theo bảng gõ; có thể hoàn tác khi lặp cùng phím, cùng tác vụ hoặc tắt. Có tùy chọn chuẩn hóa dấu mũ/móc theo ngữ cảnh.
- **Backspace:** hoàn tác theo phím đã gõ hoặc xóa một cụm ký tự đầu ra.

### Gõ tắt và từ điển

- **Cho phép gõ tắt / Bảng gõ tắt:** nhận bảng macro do ứng dụng cung cấp; bung khi chốt hoặc khi được gọi chủ động, khớp chữ đã ghép hoặc phím gốc.
- **Từ điển riêng:** nạp và tra từ NFC từ dữ liệu do ứng dụng cấp; dùng làm ngoại lệ chính tả hoặc xếp hạng cách tách âm tiết. Có sẵn dữ liệu `data/vi-common.txt` (2.752 từ, CC0).
- **Tự tách âm tiết khi gõ liền (Auto-segment):** dùng ngữ pháp, từ điển hoặc hàm chấm điểm của ứng dụng; hỗ trợ cả xử lý theo lô và khi đang gõ. Chỉ xác định chỗ đặt dấu, **không chèn khoảng trắng**.

### Tích hợp

- **Unicode dựng sẵn / Unicode tổ hợp:** xuất UTF-8 NFC hoặc NFD, cả chữ đang ghép và chữ khi chốt.
- **Sửa phần chữ đã gõ:** trả số đơn vị cần xóa và phần chèn, với đơn vị scalar Unicode, byte UTF-8 hoặc cụm ký tự. Có API nạp lại chữ/hậu tố đã hiện, xóa ký tự đầu ra và kiểm tra hậu tố trước khi sửa surrounding text.
- **Lưu cấu hình:** profile BCRP v1 lưu config và bảng gõ, không lưu từ đang gõ hay từ điển. Lịch sử state và undo log nằm trong vùng nhớ ứng dụng cấp.
- **Sinh chuỗi phím:** công cụ keygen tìm chuỗi phím theo bảng gõ và kiểm lại bằng engine; có thể sinh fixture kiểm thử từ từ điển.
- **Nhúng đa nền tảng:** API native không cấp phát heap trên đường gõ, state do ứng dụng sở hữu; có adapter WASM tùy chọn. Core không tự đăng ký phím tắt hệ thống, quản lý ứng dụng hay gửi chữ vào cửa sổ.

## Build và kiểm thử

Cần Meson ≥ 1.3, Ninja và compiler C89. Khi build, Meson biên dịch
`bronzecore-codegen` cho **máy build** rồi chạy executable này để sinh
header ngữ pháp trước khi compile thư viện. Doxide chỉ cần khi sinh lại
tài liệu API bằng `meson compile -C build docs`.

```sh
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
meson install -C build
```

Meson mặc định build cả static và shared. Chọn
`-Ddefault_library=static` nếu chỉ cần thư viện tĩnh. Có thể dùng
BronzeCore làm Meson subproject bằng
`dependency('bronzecore', fallback : ['bronzecore', 'bronzecore_dep'])`.

## WebAssembly

Tuỳ chọn `-Dwasm=true` build thêm module wasm32 freestanding và ES module
mỏng, không thay đổi thư viện native. Xem [hướng dẫn WASM](docs/wasm.md).

## Kiểm thử tự động

[GitHub Actions](.github/workflows/test.yml) chạy trên push, pull request
và khi kích hoạt thủ công. CI kiểm C89 nghiêm ngặt với GCC và Clang,
cả nhánh dùng `<stdint.h>` và nhánh dự phòng
`-DBRONZECORE_HAVE_STDINT=0`. Một build debug riêng chạy AddressSanitizer
(có kiểm rò rỉ) và UndefinedBehaviorSanitizer. Job WASM replay corpus
NFC/NFD qua WebAssembly API.

Chạy build sanitizer cục bộ với Clang:

```sh
CC=clang meson setup build-sanitize -Dbuildtype=debug \
  -Ddefault_library=static -Db_sanitize=address,undefined
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  meson test -C build-sanitize --print-errorlogs
```

## Ví dụ Telex

```c
#include <bronzecore.h>
#include <stdio.h>

int main(void) {
    BronzeCore state = {0}, empty = {0};
    BronzeCoreOutputResult word;
    char text[BRONZECORE_OUTPUT_CAPACITY];
    const char *p;

    for (p = "xin chaof thees gioiws"; *p; ++p) {
        if (!bronzecore_key(&state, &BRONZECORE_TELEX, 0, (unsigned char)*p)) {
            word = bronzecore_commit(&state, 0, &BRONZECORE_ENCODER_UTF8,
                                     text, sizeof text);
            if (word.status != BRONZECORE_OUTPUT_OK)
                return 1;
            fwrite(text, 1, word.bytes, stdout);
            putchar(*p);
            state = empty;
        }
    }
    word = bronzecore_commit(&state, 0, &BRONZECORE_ENCODER_UTF8,
                             text, sizeof text);
    if (word.status != BRONZECORE_OUTPUT_OK)
        return 1;
    fwrite(text, 1, word.bytes, stdout);
    putchar('\n'); /* xin chào thế giới */
    return 0;
}
```

Sau khi cài thư viện:

```sh
cc -std=c89 example.c $(pkg-config --cflags --libs bronzecore) -o example
./example
```

Xem [hướng dẫn sử dụng](docs/usage.md), [API](docs/index.md) và
[ngữ pháp](docs/orthography.md).

## Giấy phép

[MIT](LICENSE-MIT) hoặc [Apache-2.0](LICENSE-APACHE).
SPDX: `MIT OR Apache-2.0`.
