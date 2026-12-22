# Tombol tambahan tema WHITE LINE (0.3.4): L, R, L2, R2, L3, R3 sebagai garis putih ganda, gaya whiteline_art.py.
# usage: python tools/whiteline_extra_art.py
import os
from PIL import Image, ImageDraw, ImageFont

OUT = os.path.join(os.path.dirname(__file__), "..", "app", "src", "main", "assets", "touch")
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
WHITE = (255, 255, 255, 255)
S = 4  # supersampling


def draw(name, word, w, h, text):
    im = Image.new("RGBA", (w * S, h * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    r = (h - 4) * S / 2  # a circle when w == h, else a pill
    d.rounded_rectangle((2 * S, 2 * S, (w - 2) * S, (h - 2) * S), radius=r, fill=(8, 8, 8, 140), outline=WHITE, width=5 * S)
    d.rounded_rectangle((11 * S, 11 * S, (w - 11) * S, (h - 11) * S), radius=r - 9 * S, outline=WHITE, width=2 * S)
    d.text((w * S / 2, h * S / 2), word, font=ImageFont.truetype(FONT, text * S), fill=WHITE, anchor="mm")
    im.resize((w, h), Image.LANCZOS).save(os.path.join(OUT, name + ".png"), optimize=True)


draw("wl_l2", "LT", 201, 88, 40)
draw("wl_r2", "RT", 201, 88, 40)
draw("wl_l", "L", 201, 96, 46)
draw("wl_r", "R", 201, 96, 46)
draw("wl_l3", "L3", 128, 128, 46)
draw("wl_r3", "R3", 128, 128, 46)
