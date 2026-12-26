// FIFA Street 2, tahap 1: ganti teks judul.
// Kode game lain dibuang; fungsi kosong supaya pemanggilnya tetap bisa dikompilasi.
#include <cctype>
#include <cstdint>
#include <string>

#include "common/hudlog.h"

namespace kernel {
// 0.3.8: string utuh "PRESS START" (ASCII atau UTF-16LE, diapit NUL) di .loc/.big dikosongkan dengan spasi; tulisan
// penggantinya digambar native/touch.cpp. BELUM DIVERIFIKASI: di mana teks itu disimpan (bisa terkompresi atau gambar).
void PatchRead(const std::string& name, uint8_t* data, uint32_t n, uint64_t) {
    std::string up = name;
    for (char& c : up) c = char(std::toupper(static_cast<unsigned char>(c)));
    if (up.size() < 4 || (up.compare(up.size() - 4, 4, ".LOC") && up.compare(up.size() - 4, 4, ".BIG"))) return;
    static constexpr char kText[] = "press start";
    constexpr uint32_t kLen = sizeof(kText) - 1;
    for (uint32_t i = 0; i < n; i++) {
        if ((data[i] | 0x20) != 'p') continue;
        for (uint32_t step = 1; step <= 2; step++) {
            if (i < step || uint64_t(i) + (kLen + 1) * step > n) continue;
            bool hit = true;
            for (uint32_t k = 0; hit && k < step; k++) hit = !data[i - 1 - k] && !data[i + kLen * step + k];
            for (uint32_t k = 0; hit && k < kLen; k++)
                hit = std::tolower(data[i + k * step]) == kText[k] && (step == 1 || !data[i + k * step + 1]);
            if (!hit) continue;
            for (uint32_t k = 0; k < kLen; k++) data[i + k * step] = ' ';
            hudlog::Line("teks: PRESS START dikosongkan di %s", name.c_str());
        }
    }
}
}  // namespace kernel

namespace game {
bool TitleTextPatched() { return false; }
}  // namespace game
