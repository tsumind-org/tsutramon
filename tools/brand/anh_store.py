"""Sinh ảnh trang Microsoft Store vào assets/store/: ba ảnh giao diện 1920x1080 từ ảnh chụp thật trong Screenshots/vi (không vẽ thêm giao diện,
không sửa số liệu) và hai ảnh logo (hộp 1080x1080, poster 720x1080).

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


def nen_xanh(co: tuple[int, int]) -> Image.Image:
    doc = Image.linear_gradient("L").resize(co)
    return Image.composite(Image.new("RGB", co, "#17386F"), Image.new("RGB", co, "#3A6EA5"), doc)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--font", required=True)
    chu = ImageFont.truetype(ap.parse_args().font, 60)
    ra = ROOT / "assets/store"
    ra.mkdir(parents=True, exist_ok=True)
    for ten, tieu_de, nguon, ti_le in ANH:
        nen = nen_xanh(CO)
        ImageDraw.Draw(nen).text((CO[0] // 2, 130), tieu_de, font=chu, fill="white", anchor="mm")
        a = Image.open(ROOT / "Screenshots/vi" / nguon).convert("RGBA")
        a = a.resize((round(a.width * ti_le), round(a.height * ti_le)), Image.Resampling.LANCZOS)
        nen.paste(a, ((CO[0] - a.width) // 2, 230 + (CO[1] - 230 - 60 - a.height) // 2), a)
        nen.save(ra / f"{ten}.png", optimize=True)
    cu = Image.open(ROOT / "assets/brand/source/logo-tsutramon.png").convert("RGBA")
    cu = cu.crop(cu.getbbox())
    for ten, co, canh in (("logo-hop", (1080, 1080), 760), ("logo-poster", (720, 1080), 520)):
        nen = nen_xanh(co)
        a = cu.copy()
        a = a.resize((round(a.width * canh / max(a.size)), round(a.height * canh / max(a.size))), Image.Resampling.LANCZOS)
        y = (co[1] - a.height) // 2 - (60 if ten == "logo-poster" else 0)
        nen.paste(a, ((co[0] - a.width) // 2, y), a)
        if ten == "logo-poster":
            ImageDraw.Draw(nen).text((co[0] // 2, y + a.height + 90), "TsuTramon", font=chu.font_variant(size=84), fill="white", anchor="mm")
        nen.save(ra / f"{ten}.png", optimize=True)


if __name__ == "__main__":
    main()
