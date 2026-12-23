#!/usr/bin/env python3
"""Số phiên bản phải khớp ở mọi nơi: VERSION (tsutramon/stdafx.h), FILEVERSION và PRODUCTVERSION (tsutramon/tsutramon.rc).

Lệch thì bản phát hành hỏng cập nhật: ứng dụng từ chối gói có FILEVERSION khác bản kê đã ký, hoặc cứ nhắc cập nhật chính nó.
Release chạy thêm với --version <số trong thẻ>.
"""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def so(text: str) -> tuple[int, ...]:
    parts = [int(x) for x in re.split(r"[.,]", text)]
    return tuple(parts + [0] * (4 - len(parts)))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--version", help="phiên bản trong thẻ phát hành")
    args = ap.parse_args()
    header = (ROOT / "tsutramon/stdafx.h").read_text(encoding="utf-8-sig")
    rc = (ROOT / "tsutramon/tsutramon.rc").read_text(encoding="utf-16")
    found = {"stdafx.h VERSION": re.findall(r'^#define VERSION L"([\d.]+)"', header, re.M)}
    for name in ("FILEVERSION", "PRODUCTVERSION"):
        found[f"tsutramon.rc {name}"] = re.findall(rf"^\s*{name}\s+([\d,]+)", rc, re.M)
    if args.version:
        found["thẻ"] = [args.version]
    for name, values in found.items():
        print(f"[phiên bản] {name}: {', '.join(values) or 'KHÔNG THẤY'}")
    if any(len(v) != 1 for v in found.values()) or len({so(v[0]) for v in found.values()}) != 1:
        print("[phiên bản] KHÔNG ĐẠT: các số trên phải có đúng một giá trị và bằng nhau")
        return 1
    print("[phiên bản] ĐẠT")
    return 0


if __name__ == "__main__":
    sys.exit(main())
