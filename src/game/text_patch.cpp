// FIFA Street 2, tahap 1: ganti teks judul.
// Kode game lain dibuang; fungsi kosong supaya pemanggilnya tetap bisa dikompilasi.
#include <cctype>
#include <cstdint>
#include <string>

#include "common/hudlog.h"

namespace kernel {
namespace {
// 0.3.9: catat layar yang dibaca dari aptanims/fe.viv (posisi diukur dari fe.viv pengguna, 20701917 byte)
void NoteFeScreenRead(const std::string& name, uint64_t pos, uint32_t n) {
    std::string up = name;
    for (char& c : up) c = char(std::toupper(static_cast<unsigned char>(c)));
    if (up.size() < 6 || up.compare(up.size() - 6, 6, "FE.VIV")) return;
    static constexpr struct { uint64_t at; uint32_t size; const char* screen; } kScreens[] = {
    {193024, 171642, "f_bg_bootdefault"},
    {364672, 207356, "f_bg_bootdefault_w"},
    {3515392, 194861, "f_bg_press"},
    {3710336, 244272, "f_bg_press_w"},
    {4712320, 148327, "f_BOOT_i_0100"},
    {4860672, 105680, "f_BOOT_i_0200"},
    {4966400, 109049, "f_BOOT_i_0300"},
    {5075456, 3304, "f_BOOT_i_0400"},
    {5078784, 51993, "f_BOOT_i_0500"},
    {5130880, 2385, "f_BOOT_i_0800"},
    {5133312, 64773, "f_BOOT_i_0900"},
    {13521408, 125096, "f_MAIN_i_0100"},
    {13646592, 191936, "f_MAIN_i_0125"},
    {13838592, 139894, "f_MAIN_i_0150"},
    {13978496, 183343, "f_MAIN_i_0250"},
    {14161920, 91631, "f_MAIN_i_0300"},
    {14253568, 155002, "f_MAIN_i_0350"},
    {14408576, 2449, "f_MAIN_i_0600"}};
    hudlog::Line("fe.viv: baca pos=%llu len=%u", static_cast<unsigned long long>(pos), n);
    for (const auto& s : kScreens)
        if (pos < s.at + s.size && pos + n > s.at) hudlog::Line("layar: %s", s.screen);
}
}  // namespace

// 0.3.8: string utuh "PRESS START" (ASCII atau UTF-16LE, diapit NUL) di .loc/.big dikosongkan dengan spasi; tulisan
// penggantinya digambar native/touch.cpp. BELUM DIVERIFIKASI: di mana teks itu disimpan (bisa terkompresi atau gambar).
void PatchRead(const std::string& name, uint8_t* data, uint32_t n, uint64_t pos) {
    NoteFeScreenRead(name, pos, n);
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
