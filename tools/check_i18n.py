#!/usr/bin/env python3
"""Kiểm tra chất lượng bản Việt hóa của tsutramon.

Chạy:  python3 tools/check_i18n.py   (từ thư mục gốc repo)

Các kiểm tra:
  1. Vietnamese.ini có đủ mọi khoá mà mã dùng, không khoá nào trống, và là tệp ngôn ngữ duy nhất (ADR-0021).
  2. Tham số <%1%>, %s, %d... trong mỗi chuỗi đúng với thứ mã truyền vào (bảng PARAMS).
  3. Phần [general] của Vietnamese.ini khớp với DEFAULT_LANGUAGE_CONFIG trong ForkConfig.h.
  4. Mã nguồn C/C++/C# và tệp dự án không còn ký tự tiếng Trung.

Trả về mã thoát 0 nếu đạt, 1 nếu có lỗi.
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SRC_DIR = os.path.join(ROOT, "tsutramon")
LANG_DIR = os.path.join(SRC_DIR, "language")
CJK = re.compile("[一-鿿]")
KEY_RE = re.compile(r"^\s*([A-Za-z0-9_]+)\s*=\s*(.*?)\s*$")
USED_RE = re.compile(r'"\s*((?:IDS|TXT)_[A-Z0-9_]+)')

PARAM_RE = re.compile(r"<%\d+%>|%(?:\d+\$)?[-+ #0]*\d*(?:\.\d+)?(?:l|ll|h|I64)?[sdifuxXcS]")
# Tham số mà mã C++ truyền vào từng chuỗi. %s/%d phải đúng loại và đúng thứ tự: sai là đọc nhầm con trỏ, ứng dụng có thể sập.
# Thêm hoặc đổi tham số của một chuỗi thì sửa cả bảng này.
PARAMS = {
    "IDS_CRASH_INFO": "<%1%>",
    "IDS_DISK_DEGRADED": "<%1%>",
    "IDS_DISK_LOW_SPACE": "<%1%>",
    "IDS_DISK_STATUS": "<%1%> <%2%>",
    "IDS_DISK_UNHEALTHY": "<%1%>",
    "IDS_DISK_VHDX_GROWTH": "<%1%>",
    "IDS_FONT_SIZE_WARNING": "%d %d",
    "IDS_GET_CPU_USAGE_BY_PDH_FAILED_LOG": "<%1%>",
    "IDS_GET_URL_ERROR_LOG_INFO": "<%1%> <%2%>",
    "IDS_HISTORY_CSV_SAVED": "<%1%> <%2%>",
    "IDS_HISTORY_CSV_SAVE_FAILED": "<%1%>",
    "IDS_HISTORY_TRAFFIC_LOST_ERROR_LOG": "<%1%> <%2%>",
    "IDS_HOUR_MINUTE_SECOND": "%d %d %d",
    "IDS_OPEN_EXTERNAL_BUTTON": "<%1%>",
    "IDS_OPEN_EXTERNAL_TITLE": "<%1%> <%2%>",
    "IDS_PLUGIN_FUNCTION_GET_FAILED": "<%1%>",
    "IDS_PLUGIN_MODULE_LOAD_FAILED": "<%1%>",
    "IDS_RESTORE_FROM_SLEEP_LOG": "<%1%>",
    "IDS_SAVE_DEFAULT_STYLE_INQUIRY": "<%1%>",
    "IDS_SECONDARY_DISPLAY": "<%1%>",
    "IDS_UPDATE_DOWNLOADING": "%s",
    "IDS_UPDATE_DOWNLOAD_FAILED": "%s",
    "IDS_UPDATE_DOWNLOAD_OK": "%s %s %s",
    "IDS_UPDATE_PACKAGE_MANAGED": "%s",
    "IDS_UPDATE_REQUIRED_BODY": "<%1%> <%2%>",
    "IDS_UPDATE_SHA256_MISMATCH": "%s %s",
    "IDS_WEEK_NUM": "<%1%>",
    "TXT_ABOUT_COPYRIGHT": "<%1%> <%2%>",
    "TXT_ABOUT_VERSION": "<%1%> <%2%>",
}
# Khoá phải có ở cả [text] lẫn [menu]
BOTH_SECTIONS = ("TXT_CHECK_UPDATE", "TXT_DISPLAY_SETTINGS", "TXT_RESTORE_DEFAULT")

# Hậu tố cố ý để trống: tiếng Việt không cần chữ đứng sau ô nhập
EMPTY_OK = {"TXT_TODAY_TRAFFIC_BACK"}

errors = []


def load_ini(path):
    data = {}
    section = None
    with open(path, encoding="utf-8-sig") as f:
        for line in f:
            line = line.rstrip("\r\n")
            if line.startswith("["):
                section = line.strip("[] ")
                continue
            if not line or line.lstrip().startswith(";"):
                continue
            m = KEY_RE.match(line)
            if m:
                data[(section, m.group(1))] = m.group(2)
    return data


def used_keys():
    """Khoá chuỗi mà mã C++ và tệp .rc gọi tới (viết thẳng trong ngoặc kép)."""
    keys = set()
    for name in sorted(os.listdir(SRC_DIR)):
        if name.endswith((".cpp", ".h", ".rc")):
            keys |= set(USED_RE.findall(read_text(os.path.join(SRC_DIR, name)) or ""))
    return keys


def check_language_pack():
    vi = load_ini(os.path.join(LANG_DIR, "Vietnamese.ini"))
    vi_keys = {k[1]: v for k, v in vi.items() if k[0] != "general"}
    used = used_keys()
    if len(used) < 100:     # biểu thức tìm khoá hỏng thì không được coi là đạt
        errors.append(f"Chỉ tìm thấy {len(used)} khoá chuỗi trong mã: kiểm lại USED_RE")
    for k in sorted(used - set(vi_keys)):
        errors.append(f"Vietnamese.ini thiếu khoá {k} mà mã đang dùng")
    for k, v in sorted(vi_keys.items()):
        if k not in EMPTY_OK and not v.strip().strip('"').strip():
            errors.append(f"Vietnamese.ini để trống khoá {k}")
        found = PARAM_RE.findall(re.sub(r"<%[A-Za-z_]\w*%>", "", v))
        if all(x.startswith("<") for x in found):   # tham số đánh số: thứ tự tự do
            found = sorted(set(found))
        if " ".join(found) != PARAMS.get(k, ""):
            errors.append(f"Tham số của {k} là '{' '.join(found)}', mã cần '{PARAMS.get(k, '')}'")
    for k in sorted(set(PARAMS) - set(vi_keys)):
        errors.append(f"Bảng PARAMS có khoá {k} không còn trong Vietnamese.ini")
    for k in BOTH_SECTIONS:
        for s in ("text", "menu"):
            if (s, k) not in vi:
                errors.append(f"Vietnamese.ini thiếu [{s}] {k}")
    others = sorted(f for f in os.listdir(LANG_DIR) if f != "Vietnamese.ini")
    if others:
        errors.append(f"Ứng dụng chỉ có tiếng Việt (ADR-0021), thừa tệp ngôn ngữ: {others}")
    print(f"[i18n] Mã dùng {len(used)} khoá, Vietnamese.ini có {len(vi_keys)} khoá")
    return vi


def check_default_language(vi):
    cfg_path = os.path.join(ROOT, "tsutramon", "ForkConfig.h")
    with open(cfg_path, encoding="utf-8-sig") as f:
        m = re.search(r'#define\s+DEFAULT_LANGUAGE_CONFIG\s+L"([^"]*)"', f.read())
    if not m:
        errors.append("Không tìm thấy DEFAULT_LANGUAGE_CONFIG trong ForkConfig.h")
        return
    with open(os.path.join(ROOT, "tsutramon", "TsuTramon.cpp"), encoding="utf-8-sig") as f:
        app = f.read()
    if "language.fromConfigString(DEFAULT_LANGUAGE_CONFIG)" not in app or re.search(r'GetString\(_T\("general"\), _T\("language"\)', app):
        errors.append("TsuTramon.cpp phải luôn dùng DEFAULT_LANGUAGE_CONFIG, không đọc ngôn ngữ đã lưu (HD-0018)")
    unq = lambda s: s.strip().strip('"')
    expected = "|".join(unq(vi.get(("general", k), "")) for k in ("BCP_47", "DISPLAY_NAME"))
    if m.group(1) != expected:
        errors.append(f"DEFAULT_LANGUAGE_CONFIG='{m.group(1)}' không khớp Vietnamese.ini '{expected}'")


# Tệp được phép chứa chữ Hán: giấy phép gốc (bắt buộc giữ nguyên văn) và chính tệp này.
CJK_ALLOWED = {
    os.path.join("tools", "check_i18n.py"),
}


def read_text(path):
    """Đọc tệp văn bản UTF-8 hoặc UTF-16 (tệp .rc của Visual Studio); trả về None nếu là tệp nhị phân."""
    with open(path, "rb") as f:
        raw = f.read()
    if raw[:2] in (b"\xff\xfe", b"\xfe\xff"):
        return raw.decode("utf-16")
    if path.endswith((".rc", ".rc2")) and raw[1:2] == b"\x00":
        return raw.decode("utf-16-le", errors="replace")
    try:
        return raw.decode("utf-8-sig")
    except UnicodeDecodeError:
        return None


def check_no_chinese_in_code():
    exts = (".cpp", ".h", ".hpp", ".c", ".cs", ".vcxproj", ".filters", ".props", ".yml", ".yaml",
            ".rc", ".rc2", ".md", ".ini", ".xml", ".info", ".txt", ".py", ".sln", ".gitignore", ".gitattributes")
    count = 0
    for dirpath, dirnames, filenames in os.walk(ROOT):
        dirnames[:] = [d for d in dirnames if d not in (".git", "Bin", "Obj", ".vs", ".handoff", "node_modules", "dist", ".astro", ".claude", ".venv", "venv", "__pycache__")]
        for fn in filenames:
            if not fn.endswith(exts):
                continue
            path = os.path.join(dirpath, fn)
            if os.path.relpath(path, ROOT) in CJK_ALLOWED:
                continue
            text = read_text(path)
            if text is None:
                errors.append(f"Tệp không phải UTF-8/UTF-16: {os.path.relpath(path, ROOT)}")
                continue
            for no, line in enumerate(text.splitlines(), 1):
                if CJK.search(line):
                    count += 1
                    if count <= 20:
                        errors.append(f"Còn tiếng Trung: {os.path.relpath(path, ROOT)}:{no}")
    print(f"[i18n] Số dòng mã nguồn và tài liệu còn tiếng Trung: {count}")


def main():
    vi = check_language_pack()
    check_default_language(vi)
    check_no_chinese_in_code()
    if errors:
        print("\n".join("LỖI: " + e for e in errors))
        print(f"[i18n] THẤT BẠI: {len(errors)} lỗi")
        return 1
    print("[i18n] ĐẠT")
    return 0


if __name__ == "__main__":
    sys.exit(main())
