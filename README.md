# BronzeCore

Thư viện ghép tiếng Việt từ phím gõ, viết bằng C89. BronzeCore nhận keymap và
cấu hình, rồi trả văn bản Unicode hoặc một edit delta để frontend áp dụng.
Thư viện không cấp phát heap và không có state toàn cục có thể thay đổi.
Mỗi phiên gõ giữ state riêng; các bảng bất biến có thể dùng chung.

- Có preset Telex, VNI, VIQR và API gộp keymap.
- Xuất UTF-8 NFC hoặc NFD; hỗ trợ Strict, khôi phục phím gốc và undo.
- Hỗ trợ macro, từ điển ngoại lệ và profile nhị phân.
- Free Marking hỗ trợ đặt dấu tự do hơn; auto-segment xử lý từng âm tiết
  trong một chuỗi gõ liền mà **không tự chèn dấu cách**.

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

## Kiểm thử tự động

[GitHub Actions](.github/workflows/ci.yml) chạy trên push, pull request
và khi kích hoạt thủ công. CI kiểm C89 nghiêm ngặt với GCC và Clang,
cả nhánh dùng `<stdint.h>` và nhánh dự phòng
`-DBRONZECORE_HAVE_STDINT=0`. Một build debug riêng chạy AddressSanitizer
(có kiểm rò rỉ) và UndefinedBehaviorSanitizer.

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
    char text[BRONZECORE_OUTPUT_CAPACITY];
    const char *p;

    for (p = "xin chaof thees gioiws"; *p; ++p) {
        if (!bronzecore_key(&state, &BRONZECORE_TELEX, 0, (unsigned char)*p)) {
            bronzecore_commit(&state, 0, text, 0);
            fputs(text, stdout);
            putchar(*p);
            state = empty;
        }
    }
    bronzecore_commit(&state, 0, text, 0);
    puts(text); /* xin chào thế giới */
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
