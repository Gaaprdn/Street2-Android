#!/usr/bin/env python3
"""Ikon aplikasi dari tools/ref/app_icon.jpg (gambar pengguna). Jalankan dari root repo: python3 tools/app_icon.py"""
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

RES = "app/src/main/res/"
src = Image.open("tools/ref/app_icon.jpg").convert("RGB")
S, W = 432, 300  # kanvas ikon adaptif; lebar gambar di kanvas (seluruh pemain dan bola masuk area yang terlihat)
scale = W / src.width
x, y = round(S / 2 - 565 * scale), round(S / 2 - 555 * scale)  # (565, 555) = tengah pemain di gambar asli

# latar: gambar yang sama, diburamkan kuat dan digelapkan, supaya tepinya menyatu
bg = src.resize((S, S), Image.LANCZOS).filter(ImageFilter.GaussianBlur(40)).point(lambda v: v * 6 // 10)
# tepi gambar dipudarkan
m = Image.new("L", (W, W), 0)
ImageDraw.Draw(m).rectangle((18, 18, W - 19, W - 19), fill=255)
m = m.filter(ImageFilter.GaussianBlur(9))
bg.paste(src.resize((W, W), Image.LANCZOS), (x, y), m)

bg.save(RES + "drawable-nodpi/ic_launcher_art.png")
Image.new("RGBA", (S, S), (0, 0, 0, 0)).save(RES + "drawable-nodpi/ic_launcher_fg.png")

# ikon lama (Android < 8): 72/108 bagian tengah, sudut membulat
full = bg.crop((72, 72, 360, 360)).convert("RGBA")
a = Image.new("L", (1152, 1152), 0)
ImageDraw.Draw(a).rounded_rectangle((0, 0, 1151, 1151), 220, fill=255)
full.putalpha(a.resize((288, 288), Image.LANCZOS))
for d, n in (("mdpi", 48), ("hdpi", 72), ("xhdpi", 96), ("xxhdpi", 144), ("xxxhdpi", 192)):
    full.resize((n, n), Image.LANCZOS).save(f"{RES}mipmap-{d}/ic_launcher.png")

# pratinjau: bentuk bulat dan kotak membulat
out = Image.new("RGB", (900, 450), (235, 235, 238))
c = bg.crop((72, 72, 360, 360)).resize((384, 384), Image.LANCZOS)
for i, r in enumerate((192, 80)):
    k = Image.new("L", (1536, 1536), 0)
    ImageDraw.Draw(k).rounded_rectangle((0, 0, 1535, 1535), r * 4, fill=255)
    out.paste(c, (44 + i * 428, 33), k.resize((384, 384), Image.LANCZOS))
out.save("/tmp/preview_ikon.png")
