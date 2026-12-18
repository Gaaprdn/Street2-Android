#!/usr/bin/env python3
"""Panel FPS: dari gambar pengguna (argumen 1) -> app/src/main/assets/touch/perf_panel.png + perf_glyphs.png.
Angka yang berubah dan bar dihapus dari gambar; src/common/menu.cpp menggambarnya lagi dari perf_glyphs.png."""
import sys, numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont

im = np.array(Image.open(sys.argv[1]).convert("RGBA"))
rgb = im[..., :3].copy()
hsv = cv2.cvtColor(rgb, cv2.COLOR_RGB2HSV)
mask = np.zeros(rgb.shape[:2], np.uint8)
def erase(x0, y0, x1, y1, thr):
    mask[y0:y1, x0:x1] |= (hsv[y0:y1, x0:x1, 2] > thr).astype(np.uint8) * 255
mask[317:337, 536:1114] = 255                        # bar
mask = cv2.dilate(mask, np.ones((9, 9), np.uint8))
out = cv2.inpaint(rgb, mask, 7, cv2.INPAINT_TELEA).astype(np.float32)

# angka lama: isi dengan warna gelap kotaknya (tepi dibaurkan) dan butiran, bukan inpaint yang meninggalkan bayangan
noise = np.random.default_rng(1).normal(0, 3, mask.shape).astype(np.float32)[..., None]
def fill(x0, y0, x1, y1, color, feather):
    a = np.zeros(mask.shape, np.float32)
    a[y0:y1, x0:x1] = 1
    a = cv2.GaussianBlur(a, (0, 0), feather)[..., None]
    out[:] = out * (1 - a) + (color + noise) * a
def dark(x0, y0, x1, y1):
    p = rgb[y0:y1, x0:x1].reshape(-1, 3)
    return np.median(p[p.max(axis=1) < 80], axis=0)
fill(205, 220, 424, 381, dark(195, 205, 430, 520), 5)                # 60
for x0, y0, x1, y1 in ((658, 357, 774, 409), (652, 419, 771, 469), (960, 357, 1066, 409), (953, 419, 1063, 469)):
    fill(x0, y0, x1, y1, dark(x0 - 4, y0 - 12, x1 + 8, y1 + 6), 2)   # nilai CPU BAT GPU RES
im[..., :3] = np.clip(out, 0, 255).astype(np.uint8)
# bagian dalam kotak dibuat penuh: di gambar asli latarnya agak tembus, sehingga bekas angka lama terlihat
a = im[..., 3].astype(np.float32)
for x0, y0, x1, y1 in ((190, 200, 440, 525), (505, 210, 1170, 505)):
    m = np.zeros(mask.shape, np.float32); m[y0:y1, x0:x1] = 1
    a = np.maximum(a, 255 * cv2.GaussianBlur(m, (0, 0), 3))
im[..., 3] = a.astype(np.uint8)
box = (80, 130, 1250, 645)
Image.fromarray(im).crop(box).resize((780, 343), Image.LANCZOS).save("app/src/main/assets/touch/perf_panel.png")

F = "/usr/share/fonts/truetype/google-fonts/ofl/"
import glob
big = ImageFont.truetype(F + "anton/Anton-Regular.ttf", 100)
val = ImageFont.truetype(glob.glob(F + "roboto/Roboto[[]*.ttf")[0], 48); val.set_variation_by_name("Bold")
VALUE_CHARS = "0123456789%°CFHDQp-"
sheet = Image.new("RGBA", (760, 192), (0, 0, 0, 0))
def glyph(ch, font, cw, ch_h, stencil):
    m = Image.new("L", (cw, ch_h), 0)
    d = ImageDraw.Draw(m)
    l, t, r, b = d.textbbox((0, 0), ch, font=font, anchor="ls")
    d.text(((cw - (r - l)) / 2 - l, ch_h - 8 if stencil else ch_h - 12), ch, font=font, fill=255, anchor="ls")
    if stencil and ch in "02345689":
        d.rectangle((cw // 2 - 3, 0, cw // 2 + 3, ch_h), fill=0)
    return m
# baris 0: angka besar, sel 64x128, gradasi krem -> oranye
grad = np.zeros((128, 64, 3), np.uint8)
for y in range(128):
    k = min(max((y - 40) / 70, 0), 1)
    grad[y] = [int(a + (b - a) * k) for a, b in zip((250, 226, 190), (232, 122, 52))]
for i, c in enumerate("0123456789"):
    cell = Image.fromarray(grad).convert("RGBA"); cell.putalpha(glyph(c, big, 64, 128, True))
    sheet.paste(cell, (i * 64, 0))
# baris 1: teks nilai, sel 40x64, putih (diwarnai saat digambar)
for i, c in enumerate(VALUE_CHARS):
    cell = Image.new("RGBA", (40, 64), (255, 255, 255, 0)); cell.putalpha(glyph(c, val, 40, 64, False))
    sheet.paste(cell, (i * 40, 128))
sheet.save("app/src/main/assets/touch/perf_glyphs.png")
