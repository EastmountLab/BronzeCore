# Ngữ pháp âm tiết BronzeCore

BronzeCore sinh predicate C từ các khai báo trong `src/codegen/grammar.define.h`.
`src/codegen/generate.c` là chương trình C89 chỉ chạy lúc build. Các predicate
C89 sinh ra được biên dịch cùng thư viện; không cấp phát heap hay tra ma trận đầu–nhân–cuối. Các danh sách
nhỏ trong luật mô tả **lớp ký tự** (như phụ âm cuối tắc), không liệt kê
âm tiết hay ma trận tổ hợp.

## Cách kiểm

1. Gom phụ âm đầu và cuối thành số nguyên dựa trên ký tự, giữ tối đa ba
   ký tự nguyên âm đã chuẩn hóa. Thử tối đa hai cách tách có/không âm đệm,
   rồi kiểm quan hệ giữa đặc trưng của âm chính và âm cuối. Tone Strict
   chỉ cho sắc/nặng với coda tắc c/ch/p/t.
2. Kiểm cách viết c/k, g/gh, ng/ngh theo nguyên âm viết tiếp theo; phân biệt
   `quốc` với trường hợp u là âm đệm. `gi` dùng chung i trong *gì, gìn,
   giếng*; không dùng chung trong *già, giúp*. `p` đầu và `oo+ng` là hỗ trợ
   giới hạn cho cách viết vay mượn thường gặp.
3. Kiểm cấu trúc đã hoàn tất khác với thăm dò khi ghép từng phím. Ví dụ
   `quaw` vẫn hiển thị `quă` nếu không bật phục hồi, để có thể tiếp tục gõ
   `quawts → quắt`. `quă` không hợp lệ như một âm tiết hoàn tất ở Strict.
4. Đặt thanh và kiểm âm tiết là hai việc riêng. Vị trí thanh `hòa/hoà`,
   `thủy/thuỷ` giữ theo lựa chọn tại engine. Đây là bộ lọc cấu trúc,
   không phải từ điển, không đoán tên riêng, không sửa từ giữa d/gi/r,
   không tự phân đoạn bên trong API kiểm âm tiết. API auto-segment dùng
   bộ kiểm này để tìm ranh giới nội bộ mà không chèn dấu cách. Xem
   [cách dùng Free Marking và auto-segment](usage.md#free-marking-và-auto-segment).
   Các phép biến đổi lấy từ keymap đã chọn.

Nguồn dùng để viết luật:

- Giáo trình *Ngữ âm tiếng Việt*, [Đại học Vinh, §4.3 và §6.1–6.5](https://khoaspnv.vinhuni.edu.vn/DATA/34/upload/516/documents/2016/07/ngu_am_tieng_viet.pdf#page=68) ([archive](https://web.archive.org/web/20160910111913/http://khoaspnv.vinhuni.edu.vn:80/DATA/34/upload/516/documents/2016/07/ngu_am_tieng_viet.pdf#page=68)): âm đệm, nguyên âm cuối, coda, thanh.
- Andrea Hoa Phạm, [*Vietnamese Rhyme*, 2006, §4.1](https://people.clas.ufl.edu/apham/files/Vietnamese-Rhyme.pdf#page=9) ([archive](https://web.archive.org/web/20260217222519/https://people.clas.ufl.edu/apham/files/Vietnamese-Rhyme.pdf#page=9)): phân tích nucleus và trường hợp *quốc*.
- James P. Kirby, [*Vietnamese (Hanoi Vietnamese)*, 2011, pp. 383–388](https://www.phonetik.uni-muenchen.de/~jkirby/docs/kirby2011vietnamese.pdf#page=3) ([archive](https://web.archive.org/web/20261220090310/https://www.phonetik.uni-muenchen.de/~jkirby/docs/kirby2011vietnamese.pdf#page=3)): hệ âm cuối và phân bố thanh.
- Là Thị Bắc Lý, Phan Thị Hồng Xuân, Nguyễn Thị Thu Nga,
  *Tiếng Việt và Tiếng Việt thực hành*, NXB ĐH Sư phạm, tr. 11–13/25–27:
  cấu trúc âm tiết và chính tả của âm đầu/âm chính.
- [Quyết định 1989/QĐ-BGDĐT, Điều 8–9](https://thuvienphapluat.vn/van-ban/Giao-duc/Quyet-dinh-1989-QD-BGDDT-2018-quy-dinh-chinh-ta-Chuong-trinh-sach-giao-khoa-giao-duc-pho-thong-445355.aspx?anchor=dieu_8) ([archive](https://web.archive.org/web/20250319153952/https://thuvienphapluat.vn/van-ban/Giao-duc/Quyet-dinh-1989-QD-BGDDT-2018-quy-dinh-chinh-ta-Chuong-trinh-sach-giao-khoa-giao-duc-pho-thong-445355.aspx?anchor=dieu_8)): quy ước SGK để đối chiếu, không áp đặt lên mọi kiểu đặt dấu.

## Kiểm lại

```sh
meson compile -C build                  # sinh lại header khi grammar.define.h đổi
meson test -C build --print-errorlogs
```

Meson sinh `build/grammar.h`; không sửa hay commit file này.
Khi cross-compile, executable sinh mã vẫn chạy trên máy build.
Có thể xuất header riêng bằng `build/bronzecore-codegen OUTPUT_HEADER`.

Fixtures riêng gồm 93 âm tiết hợp lệ (NFC/NFD), 41 ca sai cấu trúc và 6
luồng gõ dở. Một ca đúng về cấu trúc không đồng nghĩa đó là từ có trong từ
điển. Các mặt không được fixture khẳng định: phương ngữ hiếm, phiên âm,
tên riêng có lối viết riêng, tất cả các biến thể đi vào từ vay mượn.
