// DXT yang sudah didekode (BGRA) -> ETC2, untuk Mali (tidak punya BC). Blok warna memakai mode ETC1 (individual/differential),
// yang sah di ETC2; alpha memakai EAC. Dibuat agar cepat, karena berjalan di render thread.
#pragma once
#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <thread>
#include <vector>

namespace etc2 {

inline int Clamp255(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

constexpr int kMod[8][2] = {{2, 8}, {5, 17}, {9, 29}, {13, 42}, {18, 60}, {24, 80}, {33, 106}, {47, 183}};

// px: 16 piksel RGBA, px[y * 4 + x]
inline void ColourBlock(const uint8_t px[16][4], uint8_t out[8]) {
    long best = LONG_MAX;
    for (int flip = 0; flip < 2; flip++) {
        int idx[2][8], avg[2][3] = {};
        for (int s = 0; s < 2; s++) {
            int n = 0;
            for (int y = 0; y < 4; y++)
                for (int x = 0; x < 4; x++)
                    if ((flip ? y : x) / 2 == s) idx[s][n++] = y * 4 + x;
            for (int i : idx[s])
                for (int c = 0; c < 3; c++) avg[s][c] += px[i][c];
            for (int c = 0; c < 3; c++) avg[s][c] = (avg[s][c] + 4) / 8;
        }
        int q[2][3], base[2][3];
        bool diff = true;
        for (int s = 0; s < 2; s++)
            for (int c = 0; c < 3; c++) q[s][c] = (avg[s][c] * 31 + 127) / 255;
        for (int c = 0; c < 3; c++) diff = diff && q[1][c] - q[0][c] >= -4 && q[1][c] - q[0][c] <= 3;
        for (int s = 0; s < 2; s++)
            for (int c = 0; c < 3; c++) {
                if (!diff) q[s][c] = (avg[s][c] * 15 + 127) / 255;
                base[s][c] = diff ? (q[s][c] << 3 | q[s][c] >> 2) : q[s][c] * 17;
            }
        long total = 0;
        int table[2] = {};
        uint32_t bits = 0;
        for (int s = 0; s < 2; s++) {
            long sbest = LONG_MAX;
            uint32_t sbits = 0;
            for (int t = 0; t < 8; t++) {
                long err = 0;
                uint32_t b = 0;
                for (int i : idx[s]) {
                    int d = 0;
                    for (int c = 0; c < 3; c++) d += px[i][c] - base[s][c];
                    const int mag = d < 0 ? -d : d;
                    const int large = 2 * mag > 3 * (kMod[t][0] + kMod[t][1]) ? 1 : 0;
                    const int m = d < 0 ? -kMod[t][large] : kMod[t][large];
                    for (int c = 0; c < 3; c++) {
                        const int e = Clamp255(base[s][c] + m) - px[i][c];
                        err += e * e;
                    }
                    const int bit = (i % 4) * 4 + i / 4;  // urutan kolom
                    b |= uint32_t(large) << bit | uint32_t(d < 0) << (16 + bit);
                }
                if (err < sbest) sbest = err, sbits = b, table[s] = t;
            }
            total += sbest;
            bits |= sbits;
        }
        if (total >= best) continue;
        best = total;
        for (int c = 0; c < 3; c++)
            out[c] = uint8_t(diff ? q[0][c] << 3 | ((q[1][c] - q[0][c]) & 7) : q[0][c] << 4 | q[1][c]);
        out[3] = uint8_t(table[0] << 5 | table[1] << 2 | (diff ? 2 : 0) | flip);
        for (int k = 0; k < 4; k++) out[4 + k] = uint8_t(bits >> (24 - 8 * k));
    }
}

inline void AlphaBlock(const uint8_t px[16][4], uint8_t out[8]) {
    static constexpr int kTab[16][8] = {
        {-3, -6, -9, -15, 2, 5, 8, 14}, {-3, -7, -10, -13, 2, 6, 9, 12}, {-2, -5, -8, -13, 1, 4, 7, 12},
        {-2, -4, -6, -13, 1, 3, 5, 12}, {-3, -6, -8, -12, 2, 5, 7, 11},  {-3, -7, -9, -11, 2, 6, 8, 10},
        {-4, -7, -8, -11, 3, 6, 7, 10}, {-3, -5, -8, -11, 2, 4, 7, 10},  {-2, -6, -8, -10, 1, 5, 7, 9},
        {-2, -5, -8, -10, 1, 4, 7, 9},  {-2, -4, -8, -10, 1, 3, 7, 9},   {-2, -5, -7, -10, 1, 4, 6, 9},
        {-3, -4, -7, -10, 2, 3, 6, 9},  {-1, -2, -3, -10, 0, 1, 2, 9},   {-4, -6, -8, -9, 3, 5, 7, 8},
        {-3, -5, -7, -9, 2, 4, 6, 8}};
    int lo = 255, hi = 0;
    for (int i = 0; i < 16; i++) lo = std::min<int>(lo, px[i][3]), hi = std::max<int>(hi, px[i][3]);
    std::memset(out, 0, 8);
    out[0] = uint8_t(lo);  // alpha rata: multiplier 0, nilainya persis
    if (lo == hi) return;
    long best = LONG_MAX;
    for (int t : {13, 0, 2, 6, 11}) {  // lima tabel yang berbeda bentuknya: cukup dekat dan 3x lebih cepat
        const int tlo = kTab[t][3], thi = kTab[t][7];
        const int mul = std::clamp((hi - lo + (thi - tlo) / 2) / (thi - tlo), 1, 15);
        const int base = Clamp255((lo + hi - (tlo + thi) * mul) / 2);
        long err = 0;
        uint64_t bits = 0;
        for (int n = 0; n < 16; n++) {
            const int a = px[(n % 4) * 4 + n / 4][3];  // urutan kolom
            int be = INT_MAX, bi = 0;
            for (int k = 0; k < 8; k++) {
                const int e = Clamp255(base + kTab[t][k] * mul) - a;
                if (e * e < be) be = e * e, bi = k;
            }
            err += be;
            bits |= uint64_t(bi) << (45 - 3 * n);
        }
        if (err >= best) continue;
        best = err;
        out[0] = uint8_t(base);
        out[1] = uint8_t(mul << 4 | t);
        for (int k = 0; k < 6; k++) out[2 + k] = uint8_t(bits >> (40 - 8 * k));
    }
}

// bgra: w x h piksel rapat. alpha: ETC2 RGBA8 (16 byte per blok), selain itu RGB8 (8 byte per blok)
inline void Encode(const uint8_t* bgra, uint32_t w, uint32_t h, bool alpha, std::vector<uint8_t>& out) {
    const uint32_t bw = (w + 3) / 4, bh = (h + 3) / 4, size = alpha ? 16 : 8;
    out.resize(size_t(bw) * bh * size);
    auto rows = [&](uint32_t from, uint32_t step) {
    uint8_t px[16][4];
    for (uint32_t by = from; by < bh; by += step)
        for (uint32_t bx = 0; bx < bw; bx++) {
            for (uint32_t i = 0; i < 16; i++) {
                const uint32_t x = std::min(bx * 4 + i % 4, w - 1), y = std::min(by * 4 + i / 4, h - 1);
                const uint8_t* p = bgra + (size_t(y) * w + x) * 4;
                px[i][0] = p[2], px[i][1] = p[1], px[i][2] = p[0], px[i][3] = p[3];
            }
            uint8_t* dst = &out[(size_t(by) * bw + bx) * size];
            if (alpha) AlphaBlock(px, dst), dst += 8;
            ColourBlock(px, dst);
        }
    };
    // level besar dibagi ke beberapa core agar render thread tidak lama tertahan
    const uint32_t n = size_t(bw) * bh >= 1024 ? std::clamp(std::thread::hardware_concurrency() / 2, 1u, 4u) : 1u;
    std::vector<std::thread> pool;
    for (uint32_t i = 1; i < n; i++) pool.emplace_back(rows, i, n);
    rows(0, n);
    for (auto& t : pool) t.join();
}

}  // namespace etc2
