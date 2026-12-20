# vi-common.txt

Danh sách âm tiết chữ Quốc ngữ để nạp vào từ điển hoặc dùng làm mẫu
kiểm thử gõ. Có **2.752 mục** NFC viết thường, mỗi dòng một mục,
UTF-8 không BOM, sắp theo byte. Danh sách không xếp hạng tần suất, không
đầy đủ và không thay thế một từ điển từ ghép hoặc bộ kiểm chính tả.

## Nguồn và giấy phép

- Mozilla Common Voice, dữ liệu tiếng Việt do Sentence Collector thu thập:
  [server/data/vi/sentence-collector.txt](https://github.com/common-voice/common-voice/blob/154dda177b3c45db8423b4f970bd131490b224b1/server/data/vi/sentence-collector.txt)
  tại commit **154dda177b3c45db8423b4f970bd131490b224b1**.
- Blob Git: fbba5af83c1f0328780580b148a87c59adb3a158.
  SHA-256 nguồn: 6e6b9d0c3db850237cc916811951c6536809eeccc15786bb8bdfa5d6b63c2552.
- [README của Common Voice](https://github.com/common-voice/common-voice#license)
  ghi rõ dữ liệu câu từ Sentence Collector dưới **CC0-1.0**; giấy phép
  MPL-2.0 của ứng dụng Common Voice không áp dụng cho tệp dữ liệu này.
  Danh sách dẫn xuất được cung cấp dưới [CC0-1.0](CC0-1.0.txt).

## Trích xuất

1. Đọc UTF-8, tách theo dòng và loại dòng trùng: 5.711 câu.
2. Chuyển sang chữ thường, chuẩn hóa NFC (Unicode 15.0), lấy các chuỗi
   chữ liên tục (mẫu Unicode `[^\W\d_]+`). Giữ các token tối đa tám
   chữ, gồm a–z, đ và các nguyên âm tiếng Việt có/không dấu.
3. Chỉ để lọc nhiễu, tách NFD rồi bỏ dấu kết hợp ở bản dùng để đối chiếu; giữ nguyên **token
   NFC ban đầu** trong kết quả. Mẫu lọc: phụ âm đầu + một đến ba nguyên
   âm liên tiếp thuộc `aeiouy` + phụ âm cuối. Phụ âm đầu rỗng hoặc một
   trong `b c ch d đ g gh h k kh l m n ng ngh nh p ph q r s t th tr v x`;
   phụ âm cuối rỗng hoặc một trong `c ch m n ng nh p t`. Không dùng
   kết quả BronzeCore làm bộ lọc.
4. Bỏ trùng: còn 2.755 mục từ corpus. Bổ sung thủ công ba âm tiết không
   xuất hiện trong corpus đã lọc: hai thán từ `hừm`, `ừm`, và `khuỷu`
   (như trong `khuỷu tay`). Ba mục bổ sung cũng dưới CC0-1.0.
5. Loại sáu lỗi gõ rõ ràng sau khi đọc câu nguồn: `câù` → `cầu`, `cúii` → `cúi`, `gìa` → `già`, `qúy` → `quý`, `rôì` → `rồi`, `thyền` → `thuyền`. Cả sáu dạng đúng đã có sẵn trong danh sách.
6. Sắp theo byte UTF-8, ghi một mục trên mỗi dòng kết thúc bằng LF.

Có thể còn tên riêng, từ ít gặp, biến thể vùng miền hoặc lỗi của corpus.
Các token tách khỏi văn bản gốc không bảo toàn từ ghép hay ngữ cảnh.

SHA-256 của `vi-common.txt`: `7842223a65a9c0c922be94f8bd85842714554dd32d74141fe87ce17ba6395587` (16.300 byte).
