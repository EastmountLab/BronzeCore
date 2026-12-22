---
title: Sử dụng BronzeCore
---

# Sử dụng BronzeCore

## Preset và gộp rules

Header định nghĩa ba keymap bất biến: `BRONZECORE_TELEX`, `BRONZECORE_VNI`
và `BRONZECORE_VIQR`. Có thể truyền trực tiếp một preset hoặc gộp nhiều
bảng lúc đổi cấu hình, không cần gộp mỗi lần gõ.

```c
#include <bronzecore.h>

int main(void) {
    BronzeCoreKeymap presets[3], map;
    BronzeCoreRule merged[64], conflicts[64];
    BronzeCoreMergeResult result;
    BronzeCoreKeyIndex index;

    presets[0] = BRONZECORE_TELEX;
    presets[1] = BRONZECORE_VNI;
    presets[2] = BRONZECORE_VIQR;
    result = bronzecore_merge_rules(presets, 3, merged, 64, conflicts, 64);
    if (result.status != BRONZECORE_MERGE_OK || result.conflict_count)
        return 1;

    map.rules = merged;
    map.count = result.merged_count;
    return bronzecore_index(&index, &map) ? 0 : 1;
}
```

Rule trùng hệt chỉ giữ một lần. Nếu cùng phím và nguồn nhưng khác đích,
mọi ứng viên nằm trong `conflicts`; không có rule thắng ngầm. Cùng một
phím nhưng khác nguồn có thể là những hành động hợp lệ riêng, chẳng hạn
`6` VNI cho `â`, `ê` và `ô`. Nếu thiếu buffer, `BRONZECORE_MERGE_NO_SPACE`
trả kích thước cần cho cả hai mảng mà không ghi vào mảng nào. Giữ storage
của map sống đến khi không còn dùng nó hoặc index tham chiếu đến nó.
Index hỗ trợ tối đa 255 rule.

## Cấu hình và profile

Dùng `BRONZECORE_CFG(giá_trị, vị_trí)` rồi OR các trường. Config `0` dùng
cách đặt dấu truyền thống, không bật kiểm chính tả hay khôi phục phím gốc.
`BRONZECORE_STRICT` kiểm âm tiết chặt hơn; thêm `BRONZECORE_ON_COMMIT` để
trả phím gốc khi commit một âm tiết không hợp lệ. Chọn đơn vị xóa edit
theo frontend: scalar Unicode (mặc định), byte UTF-8 hoặc cụm ký tự.
Tham số `nfd` của API xuất chữ độc lập với các trường cấu hình.

`BRONZECORE_CFG(BRONZECORE_FOREIGN_ONSET_ON, BRONZECORE_FOREIGN_ONSET_SHIFT)`
(bit 15, mặc định tắt) chấp nhận phụ âm đầu đơn `f/j/w/z`, ví dụ
`zùi`, `fến`. Luật vần, phụ âm cuối, thanh điệu và ưu tiên keymap
không đổi. Profile cũ vẫn đọc được; bản cũ không hiểu profile bật bit 15.

Một profile `BCRP` v1 lưu config và danh sách rule theo đúng thứ tự bằng
số nguyên little-endian. Profile không chứa con trỏ, state, dictionary,
index hay dữ liệu undo; frontend tự lưu và nạp các byte.

```c
#include <bronzecore.h>

int main(void) {
    BronzeCoreConfig cfg =
        BRONZECORE_CFG(BRONZECORE_MODERN, BRONZECORE_STYLE_SHIFT);
    BronzeCoreConfig loaded;
    BronzeCoreU8 bytes[128];
    BronzeCoreRule rules[64];
    BronzeCoreProfileResult r;

    r = bronzecore_profile_serialize(cfg, &BRONZECORE_TELEX, bytes, sizeof bytes);
    if (r.status != BRONZECORE_PROFILE_OK)
        return 1;
    r = bronzecore_profile_deserialize(bytes, r.bytes, &loaded, rules, 64);
    if (r.status != BRONZECORE_PROFILE_OK)
        return 1;
    return loaded == cfg && r.rule_count == BRONZECORE_TELEX.count ? 0 : 1;
}
```

## Macro và từ điển

Macro mặc định khớp chữ NFC đã ghép; thêm `BRONZECORE_MACRO_RAW` nếu
muốn khớp phím gốc. Khớp chính xác và phân biệt hoa thường. Sắp các
trigger duy nhất theo thứ tự byte UTF-8 tăng dần. Macro tự động chạy
khi commit; dùng `BRONZECORE_MACRO_EXPLICIT` và sự kiện
`BRONZECORE_MACRO_TRIGGER` qua `bronzecore_edit_lexicon()` cho phím tắt
riêng. Với edit API, áp dụng delta trước khi reset state, rồi chuyển
phím ranh giới tiếp nếu chưa được tiêu thụ.

Từ điển ngoài là các token NFC UTF-8, cách nhau bằng khoảng trắng ASCII.
`bronzecore_dictionary_load()` không đọc file: nó nhận byte do frontend
nạp, sắp bảng và bỏ trùng trong bộ nhớ do caller cấp. Giữ cả nội dung
gốc lẫn bảng sống và bất biến trong khi dùng. Từ điển có thể cung cấp
ngoại lệ cho Strict và hỗ trợ xếp hạng cách phân đoạn; không thay ngữ pháp
chung. Một mục `hừm` không đồng nghĩa chấp nhận mọi tổ hợp `ưm`.

```c
#include <bronzecore.h>
#include <stdio.h>

static int run(const char *keys, BronzeCoreConfig cfg,
               const BronzeCoreLexicon *lexicon) {
    BronzeCore state = {0};
    BronzeCoreText result;
    char scratch[BRONZECORE_OUTPUT_CAPACITY];

    for (; *keys; ++keys)
        if (!bronzecore_key(&state, &BRONZECORE_TELEX, cfg, (unsigned char)*keys))
            return 0;
    result = bronzecore_commit_lexicon(&state, cfg, lexicon, scratch, 0);
    puts(result.text);
    return 1;
}

int main(void) {
    static const BronzeCoreMacro macros[] = {
        {"chaof", "Xin chào!", NULL, BRONZECORE_MACRO_AUTO | BRONZECORE_MACRO_RAW}
    };
    static const char words[] = "ừm\nhừm\n";
    BronzeCoreDictionaryEntry entries[2];
    BronzeCoreDictionary dictionary;
    BronzeCoreDictionaryResult r;
    BronzeCoreLexicon lexicon = {0};
    BronzeCoreConfig cfg =
        BRONZECORE_CFG(BRONZECORE_STRICT, BRONZECORE_SPELL_SHIFT) |
        BRONZECORE_CFG(BRONZECORE_ON_COMMIT, BRONZECORE_RESTORE_SHIFT);

    r = bronzecore_dictionary_load(words, sizeof words - 1, entries, 2);
    if (r.status != BRONZECORE_DICTIONARY_OK)
        return 1;
    dictionary.entries = entries;
    dictionary.count = r.count;
    lexicon.macros = macros;
    lexicon.macro_count = 1;
    lexicon.dictionary = &dictionary;
    return run("chaof", cfg, &lexicon) &&   /* Xin chào! */
           run("huwmf", cfg, &lexicon) ? 0 : 1; /* hừm */
}
```

Macro thay chữ nguyên văn. Nếu gọi NFD, cung cấp trường `nfd` của macro
khi cần một dạng thay thế NFD: core không tự chuẩn hóa chuỗi thay thế tùy ý.
Kết quả dài có thể mượn chuỗi macro thay vì nằm trong `scratch`; dùng
`BronzeCoreText.text` hoặc `BronzeCoreLexicalEdit.text` làm nguồn kết quả.

## Free Marking và auto-segment

Để dùng Free Marking trên state một âm tiết, bật
`BRONZECORE_CFG(BRONZECORE_MARK_FREE, BRONZECORE_MARK_SHIFT)`. Khi đặt
mũ, trăng hoặc móc, core áp rule khớp đầu tiên mà không thử chính tả trước;
chính sách dấu thanh, chuẩn hóa và khôi phục phím gốc vẫn độc lập.

Với chuỗi gõ liền, dùng `bronzecore_segment_edit()`. API bật Free Marking
cho luồng này, giữ các ranh giới âm tiết bên trong và chỉ xuất chữ đang gõ.
Ví dụ, `goxtieengsvieetj` thành `gõtiếngviệt`.
Ví dụ dưới áp edit delta theo đơn vị byte lên một buffer thay cho frontend:

```c
#include <bronzecore.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    BronzeCoreSegmentState state = {0};
    BronzeCoreConfig cfg = BRONZECORE_CFG(BRONZECORE_BYTE, BRONZECORE_DELTA_SHIFT);
    char visible[BRONZECORE_SEGMENT_OUTPUT_CAPACITY] = {0};
    char insertion[BRONZECORE_SEGMENT_OUTPUT_CAPACITY];
    size_t length = 0;
    const char *p;

    for (p = "goxtieengsvieetj"; *p; ++p) {
        BronzeCoreSegmentEdit edit = bronzecore_segment_edit(
            &state, &BRONZECORE_TELEX, cfg, (unsigned char)*p, NULL,
            insertion, sizeof insertion);
        if (edit.key != BRONZECORE_SEGMENT_BUFFERED ||
            (edit.status != BRONZECORE_SEGMENT_OK &&
             edit.status != BRONZECORE_SEGMENT_LITERAL) ||
            edit.delta.delete_chars > length)
            return 1;
        length -= edit.delta.delete_chars;
        memcpy(visible + length, insertion, edit.delta.insert_bytes + 1);
        length += edit.delta.insert_bytes;
    }
    puts(visible); /* gõtiếngviệt */
    return 0;
}
```

- Một run chứa tối đa `BRONZECORE_SEGMENT_MAX_KEYS` phím. Khi gặp
  `BOUNDARY` hoặc `FULL`, commit phần đang hiển thị hoặc gọi
  `bronzecore_segment_flush()`, rồi chuyển phím ranh giới hoặc thử lại phím
  chưa được tiêu thụ. Dấu câu trong keymap có thể là phím dấu, không mặc
  định là ranh giới.
- `bronzecore_segment_keys()` phân tích cả run có sẵn. Nếu không tìm được
  cách phân đoạn duy nhất theo luật và tùy chọn đã chọn, nó trả phím gốc
  với trạng thái `BRONZECORE_SEGMENT_LITERAL`. Luồng live còn cho phép đuôi
  chưa thành âm tiết để người dùng tiếp tục sửa.
- Có thể gắn một `BronzeCoreDictionary` qua `BronzeCoreSegmentOptions`.
  Giữ cấu hình, keymap, từ điển và chế độ NFC/NFD ổn định trong mỗi run.
  API segment không chạy macro; API lexicon dành cho luồng ghép âm tiết
  thông thường.

## Từ điển mẫu và sinh chuỗi phím

[`data/vi-common.txt`](../data/vi-common.txt) chứa các tiếng Việt ở dạng
UTF-8 NFC, mỗi dòng một token. Đọc file rồi truyền nội dung vào
`bronzecore_dictionary_load()` để dùng cho lexicon hoặc auto-segment.
Từ điển không được nhúng vào thư viện. Xem [nguồn và giấy phép dữ liệu](../data/vi-common.sources.md).

`bronzecore-keygen` tìm một chuỗi phím có thể gõ ra chữ yêu cầu theo
keymap hiện tại. Tool lấy phím và phép đổi chữ từ ruleset, rồi kiểm chứng
chuỗi tìm được bằng chính engine. Tìm kiếm có giới hạn và không hứa liệt kê
mọi cách gõ. Có thể cấp profile nhị phân để dùng keymap và config riêng.

```sh
meson compile -C build bronzecore-keygen
build/bronzecore-keygen --keymap telex đường
build/bronzecore-keygen --keymap vni tiếng
build/bronzecore-keygen --keymap viqr --modern thuỷ
build/bronzecore-keygen --profile my-profile.bcrp đường
```

Meson dùng cùng file từ điển để sinh `build/keygen-corpus.tsv` trên máy
build. File này không nằm trong source tree. Test corpus đọc đầu ra đó
và phát lại từng chuỗi qua engine thường và engine indexed, với cả NFC
lẫn NFD. Các token chưa tìm được chuỗi phím vẫn có dòng trạng thái
riêng trong fixture, không bị bỏ qua im lặng.

## Bảng mã đầu ra

`bronzecore_render()` và `bronzecore_commit()` nhận `BronzeCoreEncoder` và
buffer theo số byte. Kết quả không có BOM hay NUL kết thúc. Truyền encoder
`NULL` để dùng UTF-8 NFC. `out = NULL, capacity = 0` dùng để lấy kích thước;
`NO_SPACE` báo số byte cần. Khi lỗi, buffer đầu ra không đổi.

- UTF-8, UTF-16 và UTF-32; hỗ trợ NFC/NFD và hai thứ tự byte cho UTF-16/32.
- VIQR theo [RFC 1456](https://www.rfc-editor.org/rfc/rfc1456), VISCII và
  [Windows-1258](https://www.unicode.org/Public/MAPPINGS/VENDORS/MICSFT/WINDOWS/CP1258.TXT).
- TCVN3 (ABC), VNI Windows, VPS, BKHCM 1/2, Vietware Full/X. Đây là byte
  của bảng mã cũ, không phải chuỗi UTF-8 giả lập mã font.
- NCR thập phân/hex; C Unicode escape và C octal escape theo byte UTF-8.
- `BRONZECORE_OUTPUT_CUSTOM` chuyển mỗi chữ từ ID, hoa/thường và thanh.
  Dùng để gắn bảng mã khác mà không đưa phụ thuộc vào core.

Dùng trực tiếp encoder const, ví dụ `&BRONZECORE_ENCODER_UTF8`. Với NFD,
sao chép encoder Unicode rồi đặt bit options:

```c
BronzeCoreEncoder encoder = BRONZECORE_ENCODER_UTF8;
BronzeCoreOutputResult result;
encoder.options |= BRONZECORE_ENCODER_NFD;
result = bronzecore_commit(&state, config, &encoder, out, capacity);
```

Các encoder chuẩn hóa NFC khi options bằng 0. Bảng mã cũ và custom
không nhận bit NFD. API delta, macro và phân đoạn vẫn dùng UTF-8.

TCVN3 và Vietware Full báo lỗi cho chữ hoa có thanh nếu chỉ có byte
dùng chung với font thường. BKHCM 1 từ chối các ánh xạ mơ hồ đã biết,
thay vì ghi thành ký tự khác. Tham chiếu: [VietUnicode](https://vietunicode.sourceforge.net/charset/),
[bảng VNI](https://vietunicode.sourceforge.net/charset/vni.html) và byte
đối chiếu từ [trình chuyển mã UniKey](https://www.unikey.org/source.html)
cho BKHCM/Vietware. Core không link trình chuyển mã bên ngoài.
