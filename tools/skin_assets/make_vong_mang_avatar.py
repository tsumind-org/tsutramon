#!/usr/bin/env python3
"""Dựng avatar skin 03_VongMang_Toi: vòng mạng của ảnh cũ + dấu cú TsuMIND ở giữa (bỏ chữ cũ vẽ sẵn).

  python tools/skin_assets/make_vong_mang_avatar.py <ảnh vòng mạng> <tsumind-mark.png> <ra.png>

Dải chữ cũ được vá bằng chính vòng mạng xoay 90°; dấu cú lấy từ tsumind-standards
assets/brand/tsumind/source/master/tsumind-mark.png. Sau đó chạy make_skins.py --only 03_VongMang_Toi.
"""
import sys
from PIL import Image, ImageDraw, ImageFilter
src, mark_p, out = sys.argv[1:4]
a = Image.open(src).convert("RGBA"); W = a.width
r = a.rotate(90)
# dải chữ cũ vẽ sẵn (đo trên ảnh 400 px: y 140-250) -> thay bằng phần vòng xoay 90° (không có chữ ở đó)
y0, y1 = round(W * 0.34), round(W * 0.64)
band = Image.new("L", a.size, 0); ImageDraw.Draw(band).rectangle([0, y0, W, y1], fill=255)
band = band.filter(ImageFilter.GaussianBlur(W * 0.01))
a = Image.composite(r, a, band)
# lòng vòng: nền tối, đặt dấu cú TsuMIND
c = W / 2; rin = W * 0.30
m = Image.new("L", a.size, 0); ImageDraw.Draw(m).ellipse([c - rin, c - rin, c + rin, c + rin], fill=255)
m = m.filter(ImageFilter.GaussianBlur(W * 0.012))
dark = Image.new("RGBA", a.size, a.getpixel((round(c), round(W * 0.06))))
a = Image.composite(dark, a, m)
mk = Image.open(mark_p).convert("RGBA"); mk = mk.crop(mk.getbbox())
s = rin * 1.7 / max(mk.size); mk = mk.resize((round(mk.width * s), round(mk.height * s)), Image.LANCZOS)
a.alpha_composite(mk, (round(c - mk.width / 2), round(c - mk.height / 2)))
# giữ đúng alpha tròn của ảnh gốc
a.putalpha(Image.open(src).getchannel("A"))
a.save(out, optimize=True)
