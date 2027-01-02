#!/usr/bin/env python3
"""Sinh ảnh trình thuật sĩ Inno Setup của TsuTramon từ bộ logo (assets/brand).

Ra: assets/brand/app/wizard-{large,small}-*.bmp (BMP 24-bit, nền trắng, logo đặt trọn, không cắt, không méo).
Khai trong packaging/windows/tsutramon.iss. Cùng cỡ và bố cục với tsuswico.

  python3 -m venv .venv && .venv/bin/pip install "pillow>=11.3"
  .venv/bin/python tools/brand/sinh_anh_bo_cai.py           # sinh lại
  .venv/bin/python tools/brand/sinh_anh_bo_cai.py --check   # chỉ kiểm: ảnh trên đĩa khớp logo hiện tại
"""
from __future__ import annotations

import io
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent.parent
BRAND = ROOT / "assets/brand"
OUT = BRAND / "app"
LARGE = [(164, 314), (202, 386), (269, 515), (336, 643), (430, 824)]
SMALL = [58, 77, 97, 124]


def tren_nen_trang(src: Image.Image, w: int, h: int, scale: float, cy: float) -> bytes:
    box = src.getchannel("A").getbbox()
    logo = src.crop(box)
    side = round(min(w, h) * scale)
    k = side / max(logo.size)          # giữ tỉ lệ, vừa khít trong ô side x side
    lw, lh = max(1, round(logo.width * k)), max(1, round(logo.height * k))
    logo = logo.resize((lw, lh), Image.LANCZOS)
    im = Image.new("RGB", (w, h), (255, 255, 255))
    left = round((w - lw) / 2)
    top = max(0, min(h - lh, round(h * cy - lh / 2)))
    im.paste(logo, (left, top), logo)
    buf = io.BytesIO()
    im.save(buf, format="BMP")
    return buf.getvalue()


def main() -> int:
    check = "--check" in sys.argv
    logo = Image.open(BRAND / "logo-tsutramon.png").convert("RGBA")
    mark = Image.open(BRAND / "mark-tsutramon.png").convert("RGBA")
    out: dict[Path, bytes] = {}
    for w, h in LARGE:
        out[OUT / f"wizard-large-{w}x{h}.bmp"] = tren_nen_trang(logo, w, h, 0.73, 0.31)
    for s in SMALL:
        out[OUT / f"wizard-small-{s}x{s}.bmp"] = tren_nen_trang(mark, s, s, 0.86, 0.5)
    bad = []
    for p, data in out.items():
        if check:
            if not p.exists() or p.read_bytes() != data:
                bad.append(p.relative_to(ROOT).as_posix())
        else:
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(data)
            print("sinh", p.relative_to(ROOT).as_posix())
    if bad:
        print("Lệch so với logo:", *bad, sep="\n  ")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
