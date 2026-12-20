# BronzeCore

Lõi ghép tiếng Việt viết bằng C99, chỉ dùng libc chuẩn (có thể thay các
primitive bộ nhớ khi build). State và keymap do caller sở hữu; core không có
mutable state toàn cục và không cấp phát heap trên đường gõ.

## Build và kiểm thử

```sh
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
meson compile -C build docs   # sinh tài liệu API bằng doxide vào docs/
```

Cần Meson ≥ 1.3, Ninja và compiler C99. Meson build
`bronzecore-codegen` trên máy build, rồi dùng nó sinh `grammar.h` từ
`src/codegen/grammar.define.h` trước khi compile thư viện. Mặc định build cả
thư viện static và shared; chọn `-Ddefault_library=static` nếu chỉ cần
static. Cài thư viện, header và pkg-config bằng `meson install -C build`.

### Dùng từ C hoặc C++

```c
#include <bronzecore.h>
#include <stdio.h>

int main(void) {
    BronzeCore state = {0}, empty = {0};
    char text[BRONZECORE_OUTPUT_CAPACITY];
    for (const char *p = "xin chaof thees gioiws"; *p; ++p) {
        if (!bronzecore_key(&state, &BRONZECORE_TELEX, 0, (unsigned char)*p)) {
            bronzecore_commit(&state, 0, text, 0);
            fputs(text, stdout);
            putchar(*p);
            state = empty;
        }
    }
    bronzecore_commit(&state, 0, text, 0);
    puts(text); /* xin chào thế giới */
}
```

Link: `cc example.c $(pkg-config --cflags --libs bronzecore)`. Nếu dùng
Meson subproject, đặt repo dưới `subprojects/bronzecore`, rồi dùng
`dependency('bronzecore', fallback : ['bronzecore', 'bronzecore_dep'])`.

### Bảng gõ và gộp rule

Header có sẵn `BRONZECORE_TELEX`, `BRONZECORE_VNI` và `BRONZECORE_VIQR`.
Chọn một preset hoặc truyền keymap riêng. Có thể gộp nhiều bảng để dùng
chung các phím. Không cần gộp lại mỗi lần gõ.

```c
const BronzeCoreKeymap presets[] = {
    BRONZECORE_TELEX, BRONZECORE_VNI, BRONZECORE_VIQR
};
BronzeCoreRule merged[64], conflicts[64];
BronzeCoreMergeResult result = bronzecore_merge_rules(
    presets, sizeof presets / sizeof presets[0],
    merged, sizeof merged / sizeof merged[0],
    conflicts, sizeof conflicts / sizeof conflicts[0]);
/* Sau BRONZECORE_MERGE_OK: */
BronzeCoreKeymap map = {merged, result.merged_count};
```

Ba preset không xung đột; rule trùng nhau chỉ giữ một lần. Với bảng tự
tạo, cùng phím và cùng nguồn mà khác đích thì tất cả ứng viên nằm trong
`conflicts`, không có ứng viên nào tự được đưa vào `merged`. Chọn cách
xử lý nhóm đó trước khi kích hoạt nếu cần. Nếu thiếu chỗ,
`BRONZECORE_MERGE_NO_SPACE` trả số ô cần cho cả hai mảng và không ghi
vào mảng nào. Bảng gộp dùng được với cả API thường và API indexed
(miễn không vượt giới hạn 255 rule của index).

Chi tiết về [API](docs/index.md) và [ngữ pháp](docs/orthography.md).

## License

Chọn [MIT](LICENSE-MIT) hoặc [Apache-2.0](LICENSE-APACHE).
SPDX: `MIT OR Apache-2.0`.
