#!/usr/bin/env python3
"""Chuẩn bị ảnh gốc thương hiệu từ ảnh logo thô (ô vuông bo góc trên nền sáng có bóng đổ).

Bước làm MỘT lần mỗi khi chủ dự án đưa logo mới; kết quả (`assets/brand/source/logo-tsutramon.png`) là nguồn duy nhất
cho `tools/brand/build_brand.py`. Ảnh thô được giữ nguyên ở `assets/brand/source/raw/` để truy nguồn và làm lại.

  .venv/bin/pip install "pillow>=11.3" numpy scipy "opencv-contrib-python-headless>=4.10,<5"
  .venv/bin/python tools/brand/prepare_source.py --raw assets/brand/source/raw/logo-tsutramon-raw.png \
      [--sr-model <EDSR_x4.pb>]

Cách làm:
  1. Tìm ô logo: điểm ảnh xanh đậm (B - R lớn, R thấp) -> thành phần liên thông lớn nhất, lấp lỗ.
  2. Khớp hình học một hình chữ nhật bo góc (cạnh + bán kính) với mặt nạ đó - mép ra là đường cong toán học,
     khử răng cưa bằng siêu lấy mẫu, nên KHÔNG dính viền trắng/bóng đổ của nền cũ và không vỡ hạt ở mọi cỡ.
  3. Siêu phân giải (tuỳ chọn, EDSR x4 của OpenCV dnn_superres; không có mô hình thì LANCZOS) để ảnh gốc đạt 1024 px
     từ ô logo ~476 px mà nét vẫn sắc; thu về 1024 px bằng LANCZOS.
  4. Tách chú cú (giữ viền trắng) khỏi ô nền (BRAND_ASSETS 15.1: logo không nền, không khung).
  5. Nền ngoài chú cú trong suốt hoàn toàn; ảnh vuông, cạnh dài của cú chiếm `1 - 2*PAD`.

Mô hình EDSR_x4.pb (Saafke/EDSR_Tensorflow, Apache-2.0) không commit (38 MB); SHA-256 ghim bên dưới.
"""
from __future__ import annotations

import argparse
import hashlib
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

ROOT = Path(__file__).resolve().parent.parent.parent
OUT_DEFAULT = ROOT / "assets/brand/source/logo-tsutramon.png"
EDSR_SHA256 = "dd35ce3cae53ecee2d16045e08a932c3e7242d641bb65cb971d123e06904347f"
SIZE = 1024
PAD = 0.02          # lề trong suốt mỗi bên (tỉ lệ cạnh)
INSET = 1.5         # lùi mép mặt nạ vào trong (px ảnh thô) để bỏ dải pha trộn với nền sáng


def tile_mask(rgb: np.ndarray) -> np.ndarray:
    r, b = rgb[..., 0].astype(int), rgb[..., 2].astype(int)
    dark = (b - r > 60) & (r < 90)
    lab, n = ndimage.label(dark)
    if n == 0:
        raise SystemExit("Không tìm thấy ô logo xanh đậm trong ảnh thô.")
    sizes = ndimage.sum(dark, lab, range(1, n + 1))
    return ndimage.binary_fill_holes(lab == (1 + int(np.argmax(sizes))))


def rounded_rect(shape: tuple[int, int], box: tuple[float, float, float, float], radius: float, ss: int = 4) -> np.ndarray:
    """Mặt nạ [0..1] của hình chữ nhật bo góc, khử răng cưa bằng siêu lấy mẫu ss x ss."""
    h, w = shape
    m = Image.new("L", (w * ss, h * ss), 0)
    x0, y0, x1, y1 = (v * ss for v in box)
    ImageDraw.Draw(m).rounded_rectangle((x0, y0, x1, y1), radius=radius * ss, fill=255)
    return np.asarray(m.resize((w, h), Image.LANCZOS)).astype(np.float32) / 255


def fit_tile(mask: np.ndarray) -> tuple[tuple[float, float, float, float], float]:
    """Cạnh lấy theo trung vị các hàng/cột giữa ô (bỏ góc); bán kính chọn theo IoU lớn nhất."""
    ys, xs = np.where(mask)
    cy, cx = int(np.median(ys)), int(np.median(xs))
    half = (ys.max() - ys.min()) // 4
    lefts, rights, tops, bottoms = [], [], [], []
    for y in range(cy - half, cy + half):
        row = np.where(mask[y])[0]
        lefts.append(row.min()), rights.append(row.max())
    for x in range(cx - half, cx + half):
        col = np.where(mask[:, x])[0]
        tops.append(col.min()), bottoms.append(col.max())
    box = (float(np.median(lefts)), float(np.median(tops)), float(np.median(rights)), float(np.median(bottoms)))
    m = mask.astype(np.float32)
    best = max(
        ((float((np.minimum(m, rr := rounded_rect(mask.shape, box, r, ss=1))).sum() / np.maximum(m, rr).sum()), r)
         for r in range(40, 200, 2)),
    )
    return box, float(best[1])


def super_resolve(rgb: np.ndarray, model: Path | None) -> tuple[np.ndarray, int, str]:
    if model is None:
        return rgb, 1, "LANCZOS"
    digest = hashlib.sha256(model.read_bytes()).hexdigest()
    if digest != EDSR_SHA256:
        raise SystemExit(f"Mô hình SR sai SHA-256: {digest}")
    import cv2  # chỉ cần khi có mô hình

    sr = cv2.dnn_superres.DnnSuperResImpl_create()
    sr.readModel(str(model))
    sr.setModel("edsr", 4)
    up = sr.upsample(cv2.cvtColor(rgb, cv2.COLOR_RGB2BGR))
    return cv2.cvtColor(up, cv2.COLOR_BGR2RGB), 4, "EDSR x4"


def cut_owl(tile: Image.Image) -> Image.Image:
    """Tách chú cú (giữ viền trắng) khỏi ô nền xanh - logo giao diện không nền, không khung (BRAND_ASSETS 15.1).

    Viền trắng là đường khép kín quanh cú: lấy thành phần sáng lớn nhất, lấp lỗ. Tính ở 4x để mép khử răng cưa.
    """
    k = 4
    w = tile.width
    big = np.asarray(tile.resize((w * k, w * k), Image.BICUBIC))
    white = (big[..., 0] > 140) & (big[..., 1] > 160) & (big[..., 3] > 128)   # nền xanh có kênh đỏ thấp
    lab, n = ndimage.label(white)
    if n == 0:
        raise SystemExit("Không tìm thấy viền trắng quanh chú cú.")
    sizes = ndimage.sum(white, lab, range(1, n + 1))
    ring = lab == 1 + int(np.argmax(sizes))
    mask = ndimage.binary_erosion(ndimage.binary_fill_holes(ring), iterations=k)   # bỏ dải pha với nền xanh
    rgb = big[..., :3].copy()
    rgb[mask & ~ndimage.binary_erosion(mask, iterations=3 * k) & ring] = 255
    owl = Image.fromarray(np.dstack([rgb, mask * 255]).astype(np.uint8), "RGBA")
    owl = owl.convert("RGBa").resize((w, w), Image.LANCZOS).convert("RGBA")
    owl = owl.crop(owl.getchannel("A").getbbox())
    side = round(max(owl.size) / (1 - 2 * PAD))
    canvas = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    canvas.alpha_composite(owl, ((side - owl.width) // 2, (side - owl.height) // 2))
    return canvas.convert("RGBa").resize((SIZE, SIZE), Image.LANCZOS).convert("RGBA")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--raw", type=Path, required=True)
    ap.add_argument("--out", type=Path, default=OUT_DEFAULT)
    ap.add_argument("--sr-model", type=Path, help="EDSR_x4.pb (bỏ trống: phóng LANCZOS)")
    a = ap.parse_args()

    rgb = np.asarray(Image.open(a.raw).convert("RGB"))
    box, radius = fit_tile(tile_mask(rgb))
    x0, y0, x1, y1 = box
    side = max(x1 - x0, y1 - y0) + 1
    print(f"ô logo: {box}, cạnh {side:.0f} px, bán kính {radius:.0f} px ({radius / side:.3f})")

    # cắt vùng vuông quanh ô (thừa 8 px để SR có ngữ cảnh mép), rồi siêu phân giải
    m = 8
    cx0, cy0 = int(x0) - m, int(y0) - m
    if cx0 < 0 or cy0 < 0 or int(x1) + m >= rgb.shape[1] or int(y1) + m >= rgb.shape[0]:
        raise SystemExit("Ô logo sát mép ảnh thô (cần >= 8 px lề quanh ô) - dùng ảnh thô có lề.")
    crop = rgb[cy0:int(y1) + m + 1, cx0:int(x1) + m + 1]
    up, k, how = super_resolve(np.ascontiguousarray(crop), a.sr_model)
    print("phóng:", how, crop.shape[:2], "->", up.shape[:2])

    # mặt nạ hình học vẽ thẳng ở độ phân giải đã phóng
    bx = ((x0 - cx0 + INSET) * k, (y0 - cy0 + INSET) * k, (x1 - cx0 - INSET) * k, (y1 - cy0 - INSET) * k)
    alpha = rounded_rect(up.shape[:2], bx, (radius - INSET) * k)
    tile = Image.fromarray(np.dstack([up, (alpha * 255).round().astype(np.uint8)]), "RGBA")
    tile = tile.crop(tuple(round(v) for v in (bx[0] - 1, bx[1] - 1, bx[2] + 2, bx[3] + 2)))

    inner = round(SIZE * (1 - 2 * PAD))
    canvas = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    canvas.alpha_composite(tile.resize((inner, inner), Image.LANCZOS), ((SIZE - inner) // 2, (SIZE - inner) // 2))
    px = np.asarray(cut_owl(canvas))
    px = np.where(px[..., 3:4] == 0, 0, px).astype(np.uint8)   # điểm trong suốt hoàn toàn: RGB = 0 (tệp tất định, nhỏ)
    a.out.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(px, "RGBA").save(a.out, optimize=True)
    print("ghi", a.out.relative_to(ROOT).as_posix() if a.out.is_relative_to(ROOT) else a.out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
