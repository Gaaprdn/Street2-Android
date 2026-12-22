#!/usr/bin/env python3
"""Overlay FPS (0.2.11): dua gambar referensi pengguna -> aset + font bawaan library.

Jalankan dari root repo:  python3 tools/perf_panel_art.py
Sumber: tools/ref/perf_simple.jpg (SIMPLE) dan tools/ref/perf_street.jpg (STREET), 1344x756.
Hasil (app/src/main/assets/touch/):
  perf_st_plate.png   pelat STREET utuh (PRDN TEAM, label, sekat ikut gambar; angka dihapus)
  perf_sm_badge.png   kotak "PRDN TEAM" SIMPLE
Hasil lain: native/perf_fonts.h (font subset ASCII + derajat, dari tools/fonts/).
Angka, label SIMPLE dan bar kaca SIMPLE digambar kode (src/common/menu.cpp)."""
import os
import numpy as np, cv2
from PIL import Image, ImageDraw

OUT = "app/src/main/assets/touch/"
simple = np.array(Image.open("tools/ref/perf_simple.jpg").convert("RGB"))
street = np.array(Image.open("tools/ref/perf_street.jpg").convert("RGB"))


def save_rgba(rgb, alpha, box, path):
    x0, y0, x1, y1 = box
    out = np.dstack([rgb[y0:y1, x0:x1], alpha[y0:y1, x0:x1]]).astype(np.uint8)
    Image.fromarray(out, "RGBA").save(OUT + path)


def rounded_alpha(box, radius):
    """alpha persegi bersudut bulat seukuran box, tepi halus (4x supersampling)"""
    w, h = box[2] - box[0], box[3] - box[1]
    big = Image.new("L", (w * 4, h * 4), 0)
    ImageDraw.Draw(big).rounded_rectangle((0, 0, w * 4 - 1, h * 4 - 1), radius * 4, fill=255)
    return np.array(big.resize((w, h), Image.LANCZOS))


def save_rounded(rgb, box, radius, path):
    x0, y0, x1, y1 = box
    out = np.dstack([rgb[y0:y1, x0:x1], rounded_alpha(box, radius)]).astype(np.uint8)
    Image.fromarray(out, "RGBA").save(OUT + path)


# ---- STREET: pelat utuh, angka dihapus ---------------------------------------------------------------------------
PLATE = (27, 286, 1315, 470)  # x0 y0 x1 y1 di gambar referensi
VALUE_BOXES = ((312, 370, 432, 432), (496, 372, 648, 438), (710, 370, 862, 434), (920, 372, 1050, 432), (1122, 372, 1260, 444))
hsv = cv2.cvtColor(street, cv2.COLOR_RGB2HSV)
mask = np.zeros(street.shape[:2], np.uint8)
for x0, y0, x1, y1 in VALUE_BOXES:
    h = hsv[y0:y1, x0:x1]
    mask[y0:y1, x0:x1] = (((h[..., 1] > 60) & (h[..., 2] > 60)) | (h[..., 2] > 140)).astype(np.uint8) * 255
mask = cv2.dilate(mask, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (11, 11)))
clean = cv2.inpaint(street, mask, 7, cv2.INPAINT_TELEA)
rng = np.random.default_rng(7)
grain = cv2.GaussianBlur(rng.normal(0, 7, mask.shape).astype(np.float32), (0, 0), 0.8)[..., None]
soft = cv2.GaussianBlur((mask > 0).astype(np.float32), (0, 0), 2.0)[..., None]
clean = np.clip(clean + grain * soft, 0, 255).astype(np.uint8)
save_rounded(clean, PLATE, 22, "perf_st_plate.png")

# ---- SIMPLE: kotak PRDN TEAM -------------------------------------------------------------------------------------
save_rounded(simple, (44, 304, 275, 453), 30, "perf_sm_badge.png")


# ---- font bawaan library (tidak dicari lewat path APK) ----------------------------------------------------------
def c_array(name, path):
    data = open(path, "rb").read()
    rows = ",\n".join("    " + ",".join(f"0x{b:02x}" for b in data[i:i + 24]) for i in range(0, len(data), 24))
    return f"static const unsigned char k{name}Data[] = {{\n{rows},\n}};\nstatic const size_t k{name}Size = sizeof(k{name}Data);\n"


with open("native/perf_fonts.h", "w") as f:
    f.write("// Dibuat oleh tools/perf_panel_art.py dari tools/fonts/*.ttf (subset: ASCII dan derajat). Inter (OFL) untuk angka dan label,\n"
            "// Poppins (OFL) untuk nama HP: padanan terdekat font gambar referensi overlay FPS.\n#pragma once\n#include <cstddef>\n\n")
    for n, p in (("PerfInterBold", "Inter-Bold"), ("PerfInterExtraBold", "Inter-ExtraBold"), ("PerfInterMedium", "Inter-Medium"), ("PerfPoppinsMedium", "Poppins-Medium"), ("PerfComicBold", "ComicRelief-Bold")):
        f.write(c_array(n, f"tools/fonts/{p}.ttf") + "\n")
print("selesai")
