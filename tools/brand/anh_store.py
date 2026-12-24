"""Sinh ảnh trang Microsoft Store (1920x1080) vào assets/store/ từ ảnh chụp thật trong Screenshots/vi. Không vẽ thêm giao diện, không sửa số liệu.

Chạy: python3 tools/brand/anh_store.py --font <segoeui.ttf>
"""
import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
CO = (1920, 1080)
ANH = [
    ("1-cua-so-noi", "Tốc độ mạng, CPU và RAM ngay trên màn hình", "main.png", 3),
    ("2-cai-dat", "Đổi phông chữ, màu sắc và đơn vị đo theo ý bạn", "options.png", 1.75),
    ("3-chi-tiet-mang", "Xem chi tiết từng kết nối mạng trên máy", "network_info.png", 2.25),
]


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--font", required=True)
    chu = ImageFont.truetype(ap.parse_args().font, 60)
    ra = ROOT / "assets/store"
    ra.mkdir(parents=True, exist_ok=True)
    doc = Image.linear_gradient("L").resize(CO)
    for ten, tieu_de, nguon, ti_le in ANH:
        nen = Image.composite(Image.new("RGB", CO, "#17386F"), Image.new("RGB", CO, "#3A6EA5"), doc)
        ImageDraw.Draw(nen).text((CO[0] // 2, 130), tieu_de, font=chu, fill="white", anchor="mm")
        a = Image.open(ROOT / "Screenshots/vi" / nguon).convert("RGBA")
        a = a.resize((round(a.width * ti_le), round(a.height * ti_le)), Image.Resampling.LANCZOS)
        nen.paste(a, ((CO[0] - a.width) // 2, 230 + (CO[1] - 230 - 60 - a.height) // 2), a)
        nen.save(ra / f"{ten}.png", optimize=True)


if __name__ == "__main__":
    main()
