#!/usr/bin/env python3
"""Kiểm tra URL trong repo tsutramon.

Chế độ mặc định (chạy trong CI, chặn PR):
  * Lỗi nếu gặp `http://` (trừ namespace XML của MSBuild và mã bên thứ ba được loại trừ).
  * Lỗi nếu URL không thuộc danh sách cho phép (ALLOWED_PREFIXES).
  * Lỗi nếu chuỗi URL trong mã C++ (string literal) nằm ngoài tsutramon/ForkConfig.h -
    mọi URL ứng dụng dùng phải khai báo một chỗ duy nhất. Chú thích C++ (tài liệu tham khảo) không bị kiểm tra.

Chế độ --live (chạy theo lịch hằng tuần, không chặn PR):
  * Gửi yêu cầu tới từng URL cố định (không chứa biến/mẫu) và báo các URL không trả HTTP 2xx/3xx.

Thêm URL mới: bổ sung tiền tố vào ALLOWED_PREFIXES kèm lý do trong chú thích.
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Tiền tố URL được phép (chỉ HTTPS). So khớp theo tiền tố chuỗi, phân biệt hoa thường ở phần đường dẫn.
ALLOWED_PREFIXES = [
    # Sản phẩm
    "https://github.com/tsudev-org/tsudev-trafficmonitor",
    # Địa chỉ cũ trước khi chuyển sang Organization tsudev-org (11/2026), GitHub chuyển hướng.
    # Chỉ dùng cho: tiền tố tải mà bản đã cài tin (FORK_RELEASE_DOWNLOAD_PREFIX, version_signed.xml,
    # version_utf8.info), dữ liệu kiểm thử và nhật ký lịch sử. Liên kết mới dùng tsumind-org.
    "https://github.com/tsudev-tsudev/tsudev-trafficmonitor",
    "https://raw.githubusercontent.com/tsudev-org/tsudev-trafficmonitor/",
    # Tên miền sản phẩm (TM7 B9, 01/12/2026) + hệ sinh thái TsuMIND; tên miền tsudev.com cũ giữ song song tới TM11
    # (chuyển hướng cập nhật của bản cũ).
    "https://tramon.tsumind.com",
    "https://tsumind.com",
    "https://tramon.tsudev.com",
    # Tên miền cũ (301 sang tramon.tsumind.com, ADR-0001 mục 3.6): danh sách máy chủ tin cậy của app, nhật ký lịch sử
    "https://trafficmonitor.tsudev.com",
    # Tên repo sau khi đổi (P7): tiền tố tải bản mới tin thêm (FORK_RELEASE_DOWNLOAD_PREFIX_NEW)
    "https://github.com/tsumind-org/tsutramon",   # tên repo từ 24/11/2026 (P7); tiền tố tải bản mới tin thêm
    # D-18 (30/11/2026) org đổi tên tsudev-org -> tsumind-org: tên cũ chỉ cho tiền tố tải mà bản 26.11.2401-26.11.2502 tin,
    # danh tính chứng thực của bản đã phát hành và nhật ký lịch sử.
    "https://github.com/tsudev-org/tsutramon",
    "https://github.com/tsudev-org/tsudev-standards",
    "https://raw.githubusercontent.com/tsumind-org/tsutramon/",
    "https://tsudev.com",
    # Kênh cài bằng lệnh (tsumind-standards PACKAGING.md): bucket Scoop do dự án duy trì + trang Scoop
    "https://github.com/tsumind-org/scoop-bucket",
    "https://scoop.sh",
    # Khối "Cài bằng lệnh" sinh LÚC BUILD (website/scripts/cai-bang-lenh.mjs, phiếu 20261114-02): catalog chính thức
    # của ba kho gói + hỏi winget-pkgs xem manifest đã được duyệt chưa. Trang chạy không gọi các URL này.
    "https://pkg.tsudev.com",
    "https://raw.githubusercontent.com/tsumind-org/scoop-bucket/",
    "https://raw.githubusercontent.com/tsumind-org/homebrew-tap/",
    "https://github.com/tsumind-org/homebrew-tap",
    "https://api.github.com/repos/microsoft/winget-pkgs/",
    # Dòng `$schema` ở đầu manifest winget (packaging/winget/manifests/)
    "https://aka.ms/winget-manifest.",
    # Kho manifest winget (theo dõi PR nộp gói, DP-0006)
    "https://github.com/microsoft/winget-pkgs/",
    # Ghi công thư viện bên thứ ba
    "https://github.com/LibreHardwareMonitor/LibreHardwareMonitor",
    "https://github.com/leethomason/tinyxml2",
    "https://github.com/zhongyang219/TrafficMonitor",   # ghi công dự án gốc (trang /license/)
    # Tra cứu IP công cộng
    # Tài liệu tham khảo, huy hiệu README
    "https://learn.microsoft.com/",
    "https://docs.microsoft.com/",
    "https://img.shields.io/github/",
    "https://img.shields.io/badge/",
    "https://github.com/github/gitignore",
    "https://github.com/microsoft/Windows-classic-samples",
    "https://cli.github.com/",
    "https://spdx.dev/",                  # định danh kiểu chứng thực SBOM (predicate type), không phải liên kết tải
    "https://astro.build",
    "https://api.github.com/repos/tsudev-org/tsudev-trafficmonitor/",
    # Bộ quy ước trung tâm (phiếu bàn giao trỏ tới bản phát hành)
    "https://github.com/tsumind-org/tsumind-standards",
    # Sổ báo nhầm antivirus (docs/store/antivirus.md, phiếu 20261122-AV1)
    "https://forums.malwarebytes.com/",
    "https://help.malwarebytes.com/",
    "https://www.virustotal.com/",
    "https://docs.virustotal.com/docs/false-positive-contacts",
    "https://www.microsoft.com/en-us/wdsi/filesubmission",
    "https://www.secureage.com/contact-us",
    "https://uav.secureage.com/falsepositive/index.php",   # biểu mẫu báo nhầm của SecureAge (APEX)
    # Trang kết quả bên thứ ba của /security/ (docs/security/trust.json, phiếu 20261125-SEC2)
    "https://www.ssllabs.com/ssltest/",
    "https://developer.mozilla.org/en-US/observatory/",
    "https://scorecard.dev/viewer/",
    "https://hstspreload.org/",
]

# http:// duy nhất được chấp nhận: namespace XML (không phải liên kết tải)
# URL là định danh (không phải trang web), bỏ qua khi kiểm liên kết còn sống
NOT_PAGES = [
    "https://spdx.dev/Document/",
    # API cần xác thực (401/400/404 khi gọi trần là đúng hành vi): OIDC + quyền lợi Pro (gỡ ở Phase NB1), VirusTotal (cần x-apikey)
    "https://tsudev.com/oidc", "https://tsudev.com/api/", "https://tsumind.com/oidc", "https://tsumind.com/api/",
    "https://www.virustotal.com/api/",
    # Trang chặn client không phải trình duyệt (403 từ 30/11/2026, trước đó ĐẠT) - trang hỗ trợ/diễn đàn công khai (LO-0023)
    "https://forums.malwarebytes.com/", "https://help.malwarebytes.com/",
]

# Khớp đúng cả chuỗi: tiền tố ghép tên tệp (chuyen-huong.mjs) và địa chỉ giả để thử chuyển hướng (check-dist.mjs)
NOT_PAGES_EXACT = {
    "https://github.com/tsumind-org/tsutramon/releases/download",
    "https://trafficmonitor.tsudev.com/x/?a=1",
}

# Nhật ký lịch sử: vẫn kiểm danh sách cho phép, không kiểm còn sống (URL cũ chết hoặc bị cắt là bình thường, LO-0098)
LIVE_EXCLUDE = ("logs/",)

ALLOWED_HTTP = ["http://schemas.microsoft.com/developer/msbuild/2003", "http://www.sitemaps.org/schemas/sitemap/0.9",
                "http://localhost:", "http://127.0.0.1"]   # máy chủ tạm chỉ trên máy (website/scripts/check-a11y.mjs)

# Tệp/thư mục không kiểm tra: mã và tài liệu bên thứ ba giữ nguyên văn
EXCLUDE = [
    re.compile(r"^LICENSE"),
    re.compile(r"^\.standards/"),          # bản sao chỉ-đọc của bộ quy ước TsuMIND (không sửa)
    re.compile(r"^tsutramon/tinyxml2/"),
    re.compile(r"^OpenHardwareMonitorApi/LibreHardwareMonitorLib\.xml$"),
    re.compile(r"^tools/check_urls\.py$"),
    re.compile(r"^tests/"),                # kiểm thử cố ý chứa URL giả mạo/không tin cậy để thử bộ lọc
    re.compile(r"^website/package-lock\.json$"),
    re.compile(r"^website/public/fonts/"),
    # Hồ sơ người đóng góp do script chụp từ API; website/src/lib/ban-quyen.ts kiểm từng địa chỉ lúc build
    re.compile(r"^website/src/data/ban-quyen\.json$"),
    re.compile(r"^assets/brand/fonts/"),            # giấy phép phông (nguyên văn SIL OFL)
]

TEXT_EXT = {".cpp", ".h", ".hpp", ".c", ".rc", ".rc2", ".ini", ".md", ".info", ".yml", ".yaml",
            ".xml", ".py", ".ps1", ".props", ".vcxproj", ".filters", ".user", ".txt", ".json",
            ".gitignore", ".editorconfig", ".gitattributes", ".astro", ".ts", ".mjs", ".css", ".webmanifest"}
CPP_EXT = {".cpp", ".h", ".hpp", ".c"}
FORK_CONFIG = "tsutramon/ForkConfig.h"

URL_RE = re.compile(r"\bhttps?://[^\s\"'<>()\[\]`|\\]+")
# Chuỗi C/C++ (kể cả tiền tố L/u8/_T(...)) - đủ dùng để tìm URL trong literal
CPP_STRING_RE = re.compile(r'(?:L|u8|u|U)?"((?:[^"\\\n]|\\.)*)"')
TEMPLATE_RE = re.compile(r"[$<>{}]|%[0-9A-Za-z]")


def tracked_files() -> list[str]:
    out = subprocess.run(["git", "ls-files"], cwd=ROOT, capture_output=True, text=True, check=True)
    return [f for f in out.stdout.splitlines() if f]


def read_text(path: Path) -> str | None:
    data = path.read_bytes()
    if data.startswith(b"\xff\xfe") or data.startswith(b"\xfe\xff"):
        return data.decode("utf-16")
    if b"\0" in data[:4096]:
        return None
    return data.decode("utf-8-sig", errors="replace")


def strip_cpp_comments(text: str) -> str:
    """Bỏ chú thích C++ nhưng giữ chuỗi; thay chú thích bằng khoảng trắng để giữ số dòng."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if c == '"' or c == "'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            out.append(text[i:j + 1]); i = j + 1
        elif text.startswith("//", i):
            j = text.find("\n", i); j = n if j < 0 else j
            out.append(" " * (j - i)); i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2); j = n if j < 0 else j + 2
            out.append("".join(ch if ch == "\n" else " " for ch in text[i:j])); i = j
        else:
            out.append(c); i += 1
    return "".join(out)


def clean(url: str) -> str:
    return url.rstrip(".,;:!?*_'")


def is_allowed(url: str) -> bool:
    if url == "https://schema.org":     # từ vựng JSON-LD ở trang chủ, không phải liên kết
        return True
    return any(url.startswith(p) for p in ALLOWED_PREFIXES)


def scan() -> tuple[list[str], set[str]]:
    errors: list[str] = []
    urls: set[str] = set()
    for rel in tracked_files():
        if any(rx.search(rel) for rx in EXCLUDE):
            continue
        path = ROOT / rel
        if path.suffix.lower() not in TEXT_EXT and path.name not in TEXT_EXT:
            continue
        text = read_text(path)
        if text is None:
            continue
        is_cpp = path.suffix.lower() in CPP_EXT
        body = strip_cpp_comments(text) if is_cpp else text
        for lineno, line in enumerate(body.splitlines(), 1):
            for m in URL_RE.finditer(line):
                url = clean(m.group(0))
                if line[m.end():m.end() + 1] in ("<", "{", "$"):
                    continue  # URL mẫu, ví dụ https://github.com/<tài-khoản>/<repo>
                where = f"{rel}:{lineno}"
                if url.startswith("http://"):
                    if not any(url.startswith(a) for a in ALLOWED_HTTP):
                        errors.append(f"{where}: dùng http:// (phải là https://): {url}")
                    continue
                if TEMPLATE_RE.search(url):
                    continue  # URL mẫu/biến, ví dụ https://github.com/$GITHUB_REPOSITORY
                if not is_allowed(url):
                    errors.append(f"{where}: URL ngoài danh sách cho phép: {url}")
                elif not rel.startswith(LIVE_EXCLUDE):
                    urls.add(url)
            # Chỉ áp cho ứng dụng chính; PluginDemo là plugin mẫu độc lập, không dùng ForkConfig.h
            if is_cpp and rel.startswith("tsutramon/") and rel != FORK_CONFIG:
                for s in CPP_STRING_RE.finditer(line):
                    if URL_RE.search(s.group(1)):
                        errors.append(f"{rel}:{lineno}: URL trong mã C++ phải khai báo ở {FORK_CONFIG}: {s.group(0)}")
    return errors, urls


def check_live(urls: set[str]) -> list[str]:
    bad = []
    for url in sorted(urls):
        host = (urllib.parse.urlsplit(url).hostname or "").lower()
        if host == "img.shields.io" or re.match(r"api\d*\.", host) or url.endswith(("/releases/download/", "/releases/tag/")) \
                or url in NOT_PAGES_EXACT or any(url.startswith(p) for p in NOT_PAGES):
            continue  # huy hiệu, API trả nội dung động, tiền tố tải, định danh (không phải trang)
        target = url.split("#", 1)[0]
        req = urllib.request.Request(target, method="GET", headers={"User-Agent": "tsutramon-link-check"})
        try:
            with urllib.request.urlopen(req, timeout=20) as resp:
                if resp.status >= 400:
                    bad.append(f"{resp.status} {url}")
        except urllib.error.HTTPError as e:
            bad.append(f"{e.code} {url}")
        except Exception as e:  # noqa: BLE001 - báo mọi lỗi mạng
            bad.append(f"ERR {url} ({e.__class__.__name__})")
    return bad


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--live", action="store_true", help="kiểm tra liên kết còn sống (HTTP)")
    args = ap.parse_args()

    errors, urls = scan()
    for e in errors:
        print(f"[url] LỖI {e}")
    print(f"[url] {len(urls)} URL hợp lệ, {len(errors)} lỗi")
    if args.live:
        bad = check_live(urls)
        for b in bad:
            print(f"[url] HỎNG {b}")
        print(f"[url] liên kết hỏng: {len(bad)}")
        return 1 if bad or errors else 0
    print("[url] ĐẠT" if not errors else "[url] KHÔNG ĐẠT")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
