#!/usr/bin/env python3
"""Tombol sentuh pertandingan dari skin pengguna (tools/ref/nba_skin_*.jpg, 1344x756). Jalankan dari root repo."""
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
D = 'app/src/main/assets/touch/'
FONT = 'app/src/main/assets/fonts/RobotoCondensed-Bold.ttf'
atk = Image.open('tools/ref/nba_skin_attack.jpg').convert('RGB')
dfn = Image.open('tools/ref/nba_skin_defend.jpg').convert('RGB')

def cut(img, cx, cy, half, r, badge=None, tint=None):
    a = np.asarray(img.crop((cx - half, cy - half, cx + half, cy + half))).astype(float)
    y, x = np.mgrid[0:2 * half, 0:2 * half] + 0.5
    inside = np.clip(r - np.hypot(x - half, y - half), 0, 1)
    lum = a.max(axis=2)
    fg = np.clip((lum - 120) / 90, 0, 1) * inside         # garis putih; garis lapangan (lebih redup) terbuang
    base = 0.55 * inside                                   # isi gelap tembus pandang
    alpha = fg + base * (1 - fg)
    color = np.array(tint if tint else (255, 255, 255), float)
    rgb = color * (fg / np.maximum(alpha, 1e-6))[..., None]
    if badge:  # lencana huruf disalin utuh
        bx, by = badge[0] - cx + half, badge[1] - cy + half
        m = np.clip(43 - np.hypot(x - bx, y - by), 0, 1)
        rgb = rgb * (1 - m[..., None]) + a * m[..., None]
        alpha = np.maximum(alpha, m)
    out = np.dstack([rgb, alpha * 255]).clip(0, 255).astype(np.uint8)
    return Image.fromarray(out, 'RGBA').resize((256, 256), Image.LANCZOS)

def y_button(word):
    """Y tidak ada di skin: dibuat dengan gaya yang sama (cincin ganda putih, lencana kuning)."""
    S = 4
    im = Image.new('RGBA', (320 * S, 320 * S)); d = ImageDraw.Draw(im)
    def circ(x, y, r, **kw): d.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], **kw)
    circ(160, 160, 150, fill=(0, 0, 0, 140), outline='white', width=4 * S)
    circ(160, 160, 130, outline='white', width=3 * S)
    f = lambda n: ImageFont.truetype(FONT, n * S)
    d.text((160 * S, 155 * S), word, font=f(52 if len(word) < 6 else 46), fill='white', anchor='mm')
    circ(271, 277, 40, fill=(70, 55, 5, 255), outline=(255, 220, 80, 255), width=4 * S)
    d.text((271 * S, 277 * S), 'Y', font=f(56), fill=(255, 235, 140, 255), anchor='mm')
    return im.resize((256, 256), Image.LANCZOS)

H = 160
# (tombol, pusat, lencana); bertahan: Block ada di Y, B tidak dipakai
top_l, top_r, bot_r = ((672, 205), (783, 322)), ((1073, 205), (1184, 322)), ((1073, 553), (1184, 671))
for prefix, wl, img, keys in (('m', 'wl', atk, {'b': top_l, 'a': top_r, 'x': bot_r}),
                              ('d', 'wld', dfn, {'y': top_l, 'a': top_r, 'x': bot_r})):
    for key, ((cx, cy), badge) in keys.items():
        im = cut(img, cx, cy, H, 151, badge)
        for p in (prefix, wl): im.save(D + f'{p}_{key}.png')
for p in ('m', 'wl'): y_button('Pick').save(D + p + '_y.png')
# tiga turbo: hijau LT, kuning LT+RT, merah LT+RT+L3
for name, tint in (('green', (60, 235, 90)), ('yellow', (255, 214, 40)), ('red', (255, 60, 55))):
    cut(atk, 672, 553, 152, 151, tint=tint).save(D + f't_{name}.png')
ring = cut(atk, 276, 378, 175, 174)
for n in ('m_stick_ring', 'wl_stick_ring', 'm_rs_ring', 'd_rs_ring', 'wl_rs_ring', 'wld_rs_ring'):
    ring.save(D + n + '.png')
