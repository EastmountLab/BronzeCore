/*
 * SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
 *
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
/* Structurally tested orthography, not a dictionary. Independent examples. */
static const char* const good[] = {
    "ao",   "ếch",  "ốc",    "ít",    "ấm",    "ơn",   "ăn",    "ưng",
    "cá",   "cua",  "cười",  "kẻ",    "kê",    "kim",  "kính",  "kêu",
    "ga",   "gà",   "gỗ",    "gừng",  "ghé",   "ghế",  "ghi",   "nga",
    "ngủ",  "ngô",  "nghe",  "nghề",  "nghỉ",  "qua",  "quà",   "quê",
    "quýt", "quốc", "quyền", "quý",   "quặng", "gia",  "gì",    "gí",
    "giò",  "giữ",  "giếng", "giết",  "mía",   "miến", "yên",   "khuya",
    "múa",  "muốn", "mưa",   "mượn",  "hoang", "xoay", "khuỷu", "đẹp",
    "cát",  "sóc",  "sạch",  "hát",   "hạt",   "bác",  "bạc",   "vách",
    "vạch", "gặp",  "khắp",  "tiếng", "được",  "uống", "biết",  "thuộc",
    "khoẻ", "khỏe", "thuỷ",  "thủy",  "Quốc",  "QUỐC", "thuở",  "huơ",
    "khuơ", "quở",  "boong", "xoong", "cai",   "cay",  "cao",   "cau",
    "chèo", "chêu", "việc",  "oằn",   "xoáy",
};
static const char* const bad[] = {
    "cé",  "cê",  "cính",  "ká",   "kỗ",   "gé",   "gế",   "gể",   "ghà",
    "ghỗ", "ngé", "ngề",   "ngỉ",  "nghà", "nghủ", "qà",   "qê",   "q",
    "qu",  "quô", "đep",   "càt",  "sỏc",  "sãch", "bànm", "ánhn", "sãóch",
    "aon", "eop", "uơ",    "khoă", "quă",  "quứ",  "ưm",   "ưp",   "ưn",
    "ơng", "ơc",  "bôong", "têi",  "đưon",
};
