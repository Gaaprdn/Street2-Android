// FIFA Street 2: UNLOCK ALL (GENERAL, dibuka dengan password di src/common/menu.cpp): semua venue, seragam, pemain, trik.
// Cara dari project lama pengguna; alamat diperiksa di default.xbe (md5 380398eb..., disassembly), BELUM diuji di HP:
//   profil = [0x327DA8] (0x2E780); tabel buka-kunci = profil+0xA528 (0x2E7F0)
//   0x33300 memilih larik per kategori: seragam tabel+4 (jumlah WORD tabel+0x12C4), pemain tabel+0x12C8 (tabel+0x1C28),
//   venue tabel+0x1C2C (tabel+0x1E0C). Elemen 12 byte, byte [+8] = 0 berarti terbuka (0x35F65).
//   trik: profil+0x1E360 (0x2E810), 24 baris jarak 0x160, byte [+0xC] = 0 (0x2EB60).
// Fungsi cheat game tidak dipanggil (ia membuat pesan layar); penulisannya ditiru langsung.
#include <cstdint>

#include "common/options.h"
#include "kernel/kernel.h"

namespace game {
namespace {

constexpr uint32_t kProfilePtr = 0x327DA8;
constexpr uint32_t kUnlockTable = 0xA528;
constexpr uint32_t kTrickTable = 0x1E360;
constexpr uint32_t kEntryStride = 0xC;
constexpr uint32_t kFlagOffset = 8;
constexpr uint32_t kTrickRows = 0x18;
constexpr uint32_t kTrickStride = 0x160;
constexpr uint32_t kTrickFlag = 0xC;
constexpr uint32_t kGuestLimit = 0x8000000;  // memori tamu 128 MB (kPhysicalSize)

struct Category {
    uint32_t array, count_at;  // offset dari tabel; larik berakhir di count_at
};
constexpr Category kCats[] = {
    {0x0004, 0x12C4},  // seragam
    {0x12C8, 0x1C28},  // pemain
    {0x1C2C, 0x1E0C},  // venue
};

}  // namespace

void ApplyCheats() {
    if (!Opt().cheat_unlock_all || !kernel::g_base) return;
    static uint32_t tick = 0;
    if (tick++ % 20 != 0) return;  // ditulis ulang tiap 20 present: tahan terhadap profil yang dimuat belakangan
    const uint32_t profile = kernel::R32(kProfilePtr);
    if (profile < 0x10000 || profile >= kGuestLimit - kTrickTable - kTrickRows * kTrickStride) return;
    const uint32_t table = profile + kUnlockTable;
    for (const Category& c : kCats) {
        const uint32_t n = kernel::R16(table + c.count_at);
        if (n > (c.count_at - c.array) / kEntryStride) continue;  // profil belum terisi: jangan tulis apa pun
        for (uint32_t i = 0; i < n; i++) kernel::G<uint8_t>(table + c.array + i * kEntryStride + kFlagOffset) = 0;
    }
    for (uint32_t r = 0; r < kTrickRows; r++) kernel::G<uint8_t>(profile + kTrickTable + r * kTrickStride + kTrickFlag) = 0;
}

}  // namespace game
