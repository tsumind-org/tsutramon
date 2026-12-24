#!/usr/bin/env python3
"""Dây chuyền thương hiệu của tsutramon: MỘT ảnh gốc -> MỌI logo, icon, favicon, ảnh chia sẻ.

Nguồn duy nhất: assets/brand/source/logo-tsutramon.png (cấu hình: assets/brand/brand.json).
Không sửa tay bất kỳ sản phẩm sinh ra nào; muốn đổi logo thì thay ảnh gốc (và ô cắt trong brand.json) rồi chạy lại:

  python3 -m venv .venv && .venv/bin/pip install "pillow>=11.3" numpy scipy
  .venv/bin/python tools/brand/build_brand.py           # sinh lại toàn bộ
  .venv/bin/python tools/brand/build_brand.py --check   # chỉ kiểm: sản phẩm trên đĩa khớp ảnh gốc hiện tại

Sinh ra (xem assets/brand/README.md):
  assets/brand/logo-tsutramon.{png,webp,avif}  logo đầy đủ, nền trong suốt, 1024x1024
  assets/brand/mark-tsutramon.{png,webp,avif}  NGUYÊN chú cú, không lề (dùng cho cỡ nhỏ), 512x512
  tsutramon/res/tsutramon.ico                    icon exe/cửa sổ/khay kiểu 4: 16..256 (chú cú trọn trong ô xanh đặc)
  tsutramon/res/about_background_hd.bmp               ảnh đầu hộp thoại Giới thiệu 479x92, 24-bit
  tsutramon/res/notifyicon{,2,3,4,5}.ico              icon vùng thông báo (khay) 16..64, các kiểu chọn trong
                                                                  "Đổi biểu tượng vùng thông báo" (xem make_notify_icons)
  packaging/windows/msix/Assets/*.png             biểu tượng gói Microsoft Store (xem make_msix)
  website/public/favicon.ico, favicon-{16,32,96}.png, apple-touch-icon.png, android-chrome[-maskable]-{192,512}.png
  website/public/og-image.png                              ảnh chia sẻ 1200x630
  website/public/brand/{logo,mark}-tsutramon.{png,webp,avif}

Quy tắc: KHÔNG cắt vào chú cú ở bất kỳ cỡ nào (tai cú là một phần của logo). Logo giao diện không nền, không khung
(BRAND_ASSETS 15.1); icon hệ điều hành đặt trọn chú cú trên ô xanh đặc (app_tile).

Ảnh gốc hiện tại đã trong suốt (chú cú, sinh bằng tools/brand/prepare_source.py từ ảnh thô source/raw/).
Tách nền dưới đây chỉ chạy khi ảnh gốc KHÔNG có kênh alpha (kiểu cũ): nền đen đặc. Vùng tối nối với mép ảnh là nền (lan vùng + phép mở hình thái để cắt khe hẹp
lọt vào trong hình); dải sát mép hình lấy alpha theo độ sáng và gỡ nhân trước với nền đen, nên quầng sáng giữ độ
mềm trên mọi màu nền. Phần tối BÊN TRONG hình (xanh đậm) không bị đụng tới.
"""
from __future__ import annotations

import argparse
import hashlib
import io
import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
from scipy import ndimage

ROOT = Path(__file__).resolve().parent.parent.parent
BRAND = ROOT / "assets/brand"
FONTS = BRAND / "fonts"
RES = ROOT / "tsutramon/res"
WEB = ROOT / "website/public"
MSIX = ROOT / "packaging/windows/msix/Assets"
ICO_SIZES = [16, 20, 24, 28, 32, 40, 48, 64, 128, 256]
FAVICON_SIZES = [16, 24, 32, 48, 64, 128, 256]
TILE_SCALE = 0.84       # cạnh dài của cú so với ô xanh (cỡ > 40 px)
TILE_SCALE_SMALL = 0.92 # cỡ <= 40 px: bớt lề cho dễ đọc
TILE_RADIUS = 0.22
NOTIFY_SIZES = [16, 20, 24, 28, 32, 48, 64]   # icon khay: Windows nạp cỡ 16 x DPI (100%-400%)


def hex_rgb(h: str) -> tuple[int, int, int]:
    h = h.lstrip("#")
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))


# ---------------------------------------------------------------- tách nền
def _flood_from_border(mask: np.ndarray) -> np.ndarray:
    """Phần của mask (True) nối với mép ảnh (liên thông 4 hướng)."""
    lab, _ = ndimage.label(mask)
    edge = np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))
    edge = edge[edge != 0]
    return np.isin(lab, edge)


def remove_background(src: Image.Image, cfg: dict) -> Image.Image:
    a = np.asarray(src.convert("RGB")).astype(np.float32)
    mx = a.max(axis=2)
    bg = _flood_from_border(mx < cfg["seed_max"])
    k = cfg["open_px"]
    opened = Image.fromarray((bg * 255).astype(np.uint8)).filter(ImageFilter.MinFilter(k)).filter(ImageFilter.MaxFilter(k))
    bg = _flood_from_border(np.asarray(opened) > 127)
    band = np.asarray(Image.fromarray((bg * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(cfg["soft_band_px"]))) > 127
    lo, hi = cfg["soft_lo"], cfg["soft_hi"]
    ramp = np.clip((mx - lo) / (hi - lo), 0, 1)
    alpha = np.ones_like(mx)
    soft = band & (mx < hi)
    alpha[soft] = ramp[soft]
    alpha[bg] = np.minimum(alpha[bg], ramp[bg])
    fg = a.copy()
    vis = alpha > 1 / 255
    fg[vis] = np.clip(a[vis] / alpha[vis, None], 0, 255)   # gỡ nhân trước: pixel = alpha*màu + (1-alpha)*đen
    fg[~vis] = 0
    rgba = np.dstack([fg, alpha * 255]).round().astype(np.uint8)
    return Image.fromarray(rgba, "RGBA")


def trim_square(im: Image.Image, size: int, pad: float = 0.02) -> Image.Image:
    im = im.crop(im.getbbox())
    side = round(max(im.size) * (1 + 2 * pad))
    c = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    c.alpha_composite(im, ((side - im.width) // 2, (side - im.height) // 2))
    return c.resize((size, size), Image.LANCZOS)


def app_tile(owl: Image.Image, size: int, c: dict, rounded: bool = True, scale: float | None = None) -> Image.Image:
    """Icon hệ điều hành: ô xanh đặc (chuyển sắc dọc) + NGUYÊN chú cú ở giữa, không cắt."""
    top, bottom = np.array(hex_rgb(c["tile_top"])), np.array(hex_rgb(c["tile_bottom"]))
    t = np.linspace(0, 1, size)[:, None]
    column = (top + (bottom - top) * t).round().astype(np.uint8)
    tile = Image.fromarray(np.repeat(column[:, None, :], size, axis=1), "RGB").convert("RGBA")
    inner = round(size * (scale or (TILE_SCALE_SMALL if size <= 40 else TILE_SCALE)))
    tile.alpha_composite(downscale(owl, inner), ((size - inner) // 2, (size - inner) // 2))
    if rounded:
        tile.putalpha(Image.fromarray((_shape_mask(size, "rounded", TILE_RADIUS) * 255).round().astype(np.uint8)))
    return tile


def fit_circle(owl: Image.Image, size: int, radius: float) -> Image.Image:
    """Chú cú thu vừa trong hình tròn bán kính `radius * size` (đo điểm đục xa tâm nhất) - không gì lọt ra ngoài."""
    ys, xs = np.nonzero(np.asarray(owl.getchannel("A")) > 8)
    cx, cy = (owl.width - 1) / 2, (owl.height - 1) / 2
    far = float(np.sqrt((xs - cx) ** 2 + (ys - cy) ** 2).max())
    inner = int(size * radius / far * owl.width)
    c = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    c.alpha_composite(owl.convert("RGBa").resize((inner, inner), Image.LANCZOS).convert("RGBA"),
                      ((size - inner) // 2, (size - inner) // 2))
    return c


def downscale(im: Image.Image, s: int) -> Image.Image:
    out = im.convert("RGBa").resize((s, s), Image.LANCZOS).convert("RGBA")
    if s <= 48:   # bù độ nét bị mất khi thu nhỏ nhiều lần
        out = out.filter(ImageFilter.UnsharpMask(radius=0.6, percent=60, threshold=1))
    return out


# ---------------------------------------------------------------- ghi tệp tất định
class Out:
    def __init__(self, check: bool) -> None:
        self.check = check
        self.bad: list[str] = []

    def put(self, path: Path, data: bytes) -> None:
        rel = path.relative_to(ROOT).as_posix()
        if self.check:
            if not path.exists() or path.read_bytes() != data:
                self.bad.append(rel)
            return
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)
            print("sinh", rel, f"({len(data):,} byte)")

    def image(self, path: Path, im: Image.Image, **kw) -> None:
        buf = io.BytesIO()
        fmt = {".png": "PNG", ".webp": "WEBP", ".avif": "AVIF", ".ico": "ICO", ".bmp": "BMP"}[path.suffix]
        if fmt == "PNG":
            kw = {"optimize": True, **kw}
        elif fmt == "WEBP":
            kw = {"quality": 90, "alpha_quality": 100, "method": 6, **kw}   # PNG là bản gốc không mất dữ liệu
        elif fmt == "AVIF":
            kw = {"quality": 90, "speed": 4, **kw}
        im.save(buf, format=fmt, **kw)
        self.put(path, buf.getvalue())

    def triple(self, stem: Path, im: Image.Image) -> None:
        for ext in (".png", ".webp", ".avif"):
            self.image(stem.with_suffix(ext), im)


def font(weight: str, size: int) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(str(FONTS / f"BeVietnamPro-{weight}.ttf"), size)


# ---------------------------------------------------------------- sản phẩm
def make_ico(out: Out, path: Path, owl: Image.Image, c: dict, sizes: list[int]) -> None:
    layers = [app_tile(owl, s, c) for s in sizes]
    out.image(path, layers[-1], sizes=[(s, s) for s in sizes], append_images=layers[:-1])


def _shape_mask(size: int, shape: str, radius: float) -> np.ndarray:
    ss = 4
    m = Image.new("L", (size * ss, size * ss), 0)
    d = ImageDraw.Draw(m)
    if shape == "circle":
        d.ellipse((0, 0, size * ss - 1, size * ss - 1), fill=255)
    else:
        d.rounded_rectangle((0, 0, size * ss - 1, size * ss - 1), radius=round(size * ss * radius), fill=255)
    return np.asarray(m.resize((size, size), Image.LANCZOS)).astype(np.float32) / 255


def owl_circle(owl: Image.Image, c: dict) -> Image.Image:
    """Chú cú trọn trong đĩa tròn xanh, viền màu nhấn của logo."""
    s = owl.width
    im = app_tile(owl, s, c, rounded=False, scale=0.01)
    im.alpha_composite(fit_circle(owl, s, 0.46))
    im.putalpha(Image.fromarray((_shape_mask(s, "circle", 0) * 255).round().astype(np.uint8)))
    ss = 4
    r = Image.new("RGBA", (s * ss, s * ss), (0, 0, 0, 0))
    w = round(s * ss * 0.05)
    # Viền sát mép hình tròn: mép ngoài phải là màu nhấn để không chìm vào thanh tác vụ Tối (UI1, check_tray_icons.py).
    ImageDraw.Draw(r).ellipse((0, 0, s * ss - 1, s * ss - 1), outline=hex_rgb(c["logo_accent"]) + (255,), width=w)
    im.alpha_composite(r.resize((s, s), Image.LANCZOS))
    return im


def owl_knockout(owl: Image.Image, rgb: tuple[int, int, int]) -> Image.Image:
    """Icon đơn sắc: bóng chú cú (đủ tai) một màu, các nét sáng (mắt, mày, mỏ) khoét trong suốt.

    Giống kiểu icon khay đơn sắc của Windows: nền taskbar lộ qua chỗ khoét nên đọc được trên cả nền sáng lẫn tối.
    """
    a = np.asarray(owl.convert("RGBA")).astype(np.float32)
    lum = (0.299 * a[..., 0] + 0.587 * a[..., 1] + 0.114 * a[..., 2]) / 255
    feat = np.clip((lum - 0.30) / 0.35, 0, 1)
    alpha = a[..., 3] / 255 * (1 - feat)
    out = np.zeros((*alpha.shape, 4), np.uint8)
    out[..., :3] = rgb
    out[..., 3] = (alpha * 255).round().astype(np.uint8)
    return Image.fromarray(out, "RGBA")


def owl_outlined(owl: Image.Image, s: int, rgb: tuple[int, int, int]) -> Image.Image:
    """Chú cú màu + viền ngoài vẽ ở ĐÚNG cỡ cuối (1 px ở 16 px): thân cú xanh đậm chìm vào thanh tác vụ Tối nếu
    không có viền sáng >= 3:1 (UI1, tools/check_tray_icons.py). Cú thu vào đúng bề dày viền nên không bị cắt."""
    ss = 4
    w = max(ss, round(s * ss / 18))          # bề dày viền ở 4x: viền mịn (khử răng cưa) sau khi thu về
    pad = (w + ss - 1) // ss
    base = Image.new("RGBA", (s * ss, s * ss), (0, 0, 0, 0))
    inner = (s - 2 * pad) * ss
    base.alpha_composite(owl.convert("RGBa").resize((inner, inner), Image.LANCZOS).convert("RGBA"), (pad * ss, pad * ss))
    ring = base.getchannel("A").point(lambda v: 255 if v >= 96 else 0).filter(ImageFilter.MaxFilter(2 * w + 1))
    layer = Image.new("RGBA", base.size, rgb + (255,))
    layer.putalpha(ring)
    layer.alpha_composite(base)
    return downscale(layer, s)


def make_notify_icons(out: Out, owl: Image.Image, c: dict) -> None:
    """Icon vùng thông báo (khay hệ thống). Chỉ số = m_notify_icon_selected (TsuTramonDlg.cpp):

    0 notifyicon.ico   mặc định taskbar tối: chú cú màu + viền màu nhấn (UI1)
    1 notifyicon2.ico  đơn sắc trắng (taskbar tối)       <-> 5 khi "tự thích ứng" sáng/tối
    2 notifyicon3.ico  chú cú trong đĩa tròn viền xanh lơ (mặc định Windows 7/8)
    3 (tsutramon.ico của ứng dụng)
    4 notifyicon4.ico  mặc định taskbar sáng: chú cú màu + viền xanh đậm  <-> 0
    5 notifyicon5.ico  đơn sắc đen (taskbar sáng)        <-> 1
    """
    styles = {
        "notifyicon.ico": lambda s: owl_outlined(owl, s, hex_rgb(c["logo_accent"])),
        "notifyicon4.ico": lambda s: owl_outlined(owl, s, hex_rgb(c["tile_bottom"])),
        "notifyicon2.ico": lambda s: downscale(owl_knockout(owl, (255, 255, 255)), s),
        "notifyicon5.ico": lambda s: downscale(owl_knockout(owl, (0, 0, 0)), s),
        "notifyicon3.ico": lambda s: downscale(owl_circle(owl, c), s),
    }
    for name, layer in styles.items():
        layers = [layer(s) for s in NOTIFY_SIZES]
        out.image(RES / name, layers[-1], sizes=[(s, s) for s in NOTIFY_SIZES], append_images=layers[:-1])


def make_msix(out: Out, logo: Image.Image, c: dict) -> None:
    """Biểu tượng gói MSIX. Windows chọn tệp theo tên: scale-*, targetsize-* (thanh tác vụ, Start; unplated = không lót nền)."""
    for scale in (100, 200):
        k = scale // 100
        for name, w, h in (("Square44x44Logo", 44, 44), ("StoreLogo", 50, 50), ("Square71x71Logo", 71, 71),
                           ("Square150x150Logo", 150, 150), ("Square310x310Logo", 310, 310), ("Wide310x150Logo", 310, 150)):
            side = round(min(w, h) * k * (1 if w <= 50 else 0.66))    # ô lớn chừa lề cho tên ứng dụng
            im = Image.new("RGBA", (w * k, h * k), (0, 0, 0, 0))
            im.alpha_composite(app_tile(logo, side, c), ((w * k - side) // 2, (h * k - side) // 2))
            out.image(MSIX / f"{name}.scale-{scale}.png", im)
    for s in (16, 24, 32, 48, 256):
        for form in ("", "_altform-unplated", "_altform-lightunplated"):
            out.image(MSIX / f"Square44x44Logo.targetsize-{s}{form}.png", app_tile(logo, s, c))


def make_about(out: Out, logo: Image.Image, c: dict) -> None:
    w, h = 479, 92
    im = Image.new("RGB", (w, h), hex_rgb(c["about_bg"]))
    mh = 80
    m = downscale(logo, mh)
    x0 = 18
    im.paste(m, (x0, (h - mh) // 2), m)
    d = ImageDraw.Draw(im)
    tx = x0 + mh + 16
    d.text((tx, 42), "TsuTramon", font=font("Bold", 27), fill=hex_rgb(c["about_text"]), anchor="ls")
    small = font("Regular", 15)
    by = "một sản phẩm của hệ sinh thái "
    d.text((tx, 70), by, font=small, fill=hex_rgb(c["about_text"]), anchor="ls")
    bx = tx + d.textlength(by, font=small)
    b = font("Bold", 15)
    d.text((bx, 70), "Tsu", font=b, fill=hex_rgb(c["about_text"]), anchor="ls")
    d.text((bx + d.textlength("Tsu", font=b), 70), "MIND", font=b, fill=hex_rgb(c["about_accent"]), anchor="ls")
    out.image(RES / "about_background_hd.bmp", im)


def product_colors() -> dict:
    """Màu bản sắc chế độ Tối của sản phẩm (bộ quy ước v5.0.0) - nguồn duy nhất, không chép mã màu."""
    p = ROOT / ".standards" / "tokens" / "products" / "trafficmonitor.json"
    return json.loads(p.read_text(encoding="utf-8"))["colors"]["dark"]


def draw_motif(og: Image.Image, box: tuple[int, int, int, int], pc: dict) -> None:
    """Hoạ tiết duong-bieu-do (DESIGN_SYSTEM 1.2): hai đường lưu lượng tĩnh + vùng mờ, phủ <= 15% ảnh."""
    x0, y0, x1, y1 = box
    chinh = [170, 150, 158, 120, 132, 96, 110, 70, 88, 54, 76, 40, 62, 30, 48, 22]
    phu = [186, 178, 182, 166, 172, 150, 160, 138, 148, 124, 136, 112, 126, 104, 116, 96]

    def pts(ys: list[int]) -> list[tuple[float, float]]:
        n = len(ys) - 1
        return [(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * y / 200) for i, y in enumerate(ys)]

    layer = Image.new("RGBA", og.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    d.polygon(pts(chinh) + [(x1, y1), (x0, y1)], fill=hex_rgb(pc["primary"]) + (34,))
    d.line(pts(phu), fill=hex_rgb(pc["primary"]) + (110,), width=3, joint="curve")
    d.line(pts(chinh), fill=hex_rgb(pc["accent"]) + (170,), width=3, joint="curve")
    # mờ dần hai bên để hoạ tiết không có mép cắt
    mask = Image.new("L", og.size, 0)
    md = ImageDraw.Draw(mask)
    w = x1 - x0
    for i in range(w):
        t = i / w
        md.line([(x0 + i, y0), (x0 + i, y1)], fill=round(255 * min(1.0, t / 0.25, (1 - t) / 0.25)))
    layer.putalpha(Image.composite(layer.getchannel("A"), Image.new("L", og.size, 0), mask))
    og.alpha_composite(layer)


def make_og(out: Out, owl: Image.Image, c: dict) -> None:
    W, H = 1200, 630
    pc = product_colors()
    og = Image.new("RGBA", (W, H), hex_rgb(c["bg"]) + (255,))
    draw_motif(og, (520, 470, 1200, 630), pc)
    # quầng sáng xanh lơ sau logo (màu của chính logo)
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse((70, 95, 510, 535), fill=hex_rgb(c["logo_accent"]) + (70,))
    og.alpha_composite(glow.filter(ImageFilter.GaussianBlur(70)))
    ls = 420
    og.alpha_composite(app_tile(owl, ls, c), (80, (H - ls) // 2))
    d = ImageDraw.Draw(og)
    x = 560
    d.text((x, 205), "TsuTramon", font=font("Bold", 50), fill=hex_rgb(c["text"]), anchor="ls")
    reg = font("Regular", 28)
    d.text((x, 262), "Theo dõi tốc độ mạng, CPU, RAM", font=reg, fill=hex_rgb(c["text2"]), anchor="ls")
    d.text((x, 302), "trên thanh tác vụ Windows - tiếng Việt,", font=reg, fill=hex_rgb(c["text2"]), anchor="ls")
    d.text((x, 342), "gia cố bảo mật, miễn phí.", font=reg, fill=hex_rgb(c["text2"]), anchor="ls")
    url = "tramon.tsumind.com"
    uf = font("SemiBold", 24)
    pw = round(d.textlength(url, font=uf)) + 56
    d.rounded_rectangle((x, 392, x + pw, 452), radius=30, fill=hex_rgb(pc["primary"]))
    d.text((x + pw / 2, 422), url, font=uf, fill=hex_rgb(pc["on-primary"]), anchor="mm")
    d.text((W - 64, H - 56), "tsumind.com", font=font("SemiBold", 24), fill=hex_rgb(c["text2"]), anchor="rs")
    out.image(WEB / "og-image.png", og.convert("RGB"))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true", help="không ghi; báo lỗi nếu sản phẩm trên đĩa khác bản sinh lại")
    a = ap.parse_args()
    cfg = json.loads((BRAND / "brand.json").read_text(encoding="utf-8"))
    src_path = BRAND / cfg["source"]
    src = Image.open(src_path)
    src.load()
    print("nguồn", src_path.relative_to(ROOT).as_posix(), src.size, hashlib.sha256(src_path.read_bytes()).hexdigest()[:16])
    c = cfg["colors"]
    out = Out(a.check)

    # ảnh nguồn đã trong suốt (tools/brand/prepare_source.py) thì dùng thẳng; nền đen đặc kiểu cũ thì tách nền
    cut = src.convert("RGBA") if "A" in src.getbands() else remove_background(src, cfg["background"])
    logo = trim_square(cut, 1024)
    mark = trim_square(cut, 512, pad=0.0)

    # bản gốc đã xử lý (dùng cho mọi nơi khác: skin, tài liệu, ảnh đại diện)
    out.triple(BRAND / "logo-tsutramon.png", logo)
    out.triple(BRAND / "mark-tsutramon.png", mark)

    # ứng dụng Windows
    make_ico(out, RES / "tsutramon.ico", logo, c, ICO_SIZES)
    make_notify_icons(out, mark, c)
    make_about(out, logo, c)
    make_msix(out, logo, c)

    # website
    make_ico(out, WEB / "favicon.ico", logo, c, FAVICON_SIZES)
    for s in (16, 32, 96):
        out.image(WEB / f"favicon-{s}x{s}.png", app_tile(logo, s, c))
    out.image(WEB / "apple-touch-icon.png", app_tile(logo, 180, c, rounded=False).convert("RGB"))  # iOS tự bo góc
    for s in (192, 512):
        out.image(WEB / f"android-chrome-{s}x{s}.png", app_tile(logo, s, c))
        mask = app_tile(logo, s, c, rounded=False, scale=0.01)
        mask.alpha_composite(fit_circle(logo, s, 0.40))   # vùng an toàn maskable: hình tròn đường kính 80%
        out.image(WEB / f"android-chrome-maskable-{s}x{s}.png", mask.convert("RGB"))
    out.triple(WEB / "brand/logo-tsutramon.png", downscale(logo, 512))
    out.triple(WEB / "brand/mark-tsutramon.png", downscale(mark, 128))
    make_og(out, logo, c)

    if a.check:
        if out.bad:
            print("Sản phẩm thương hiệu KHÔNG khớp ảnh gốc (chạy tools/brand/build_brand.py rồi commit):", file=sys.stderr)
            for b in out.bad:
                print("  -", b, file=sys.stderr)
            return 1
        print("Sản phẩm thương hiệu khớp ảnh gốc.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
