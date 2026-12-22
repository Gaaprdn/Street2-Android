// FIFA Street 2: UNLOCK ALL (GENERAL, dibuka dengan password di src/common/menu.cpp): semua venue, seragam, pemain, trik.
// Cara dari project lama pengguna; alamat diperiksa di default.xbe (md5 380398eb..., disassembly), BELUM diuji di HP:
//   profil = [0x327DA8] (0x2E780); tabel buka-kunci = profil+0xA528 (0x2E7F0)
//   0x33300 memilih larik per kategori: seragam tabel+4 (jumlah WORD tabel+0x12C4), pemain tabel+0x12C8 (tabel+0x1C28),
//   venue tabel+0x1C2C (tabel+0x1E0C). Elemen 12 byte, byte [+8] = 0 berarti terbuka (0x35F65).
//   trik: profil+0x1E360 (0x2E810), 24 baris jarak 0x160, byte [+0xC] = 0 (0x2EB60).
// Fungsi cheat game tidak dipanggil (ia membuat pesan layar); penulisannya ditiru langsung.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string_view>

#include "common/options.h"
#include "common/version.h"
#include "cpu/x86_context.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"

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

struct Category {
    uint32_t array, count_at;  // offset dari tabel; larik berakhir di count_at
};
constexpr Category kCats[] = {
    {0x0004, 0x12C4},  // seragam
    {0x12C8, 0x1C28},  // pemain
    {0x1C2C, 0x1E0C},  // venue
};

std::atomic<uint32_t> g_checks{0};  // berapa kali game bertanya "terkunci?" (hook 0x37DBB)

// 0.2.18 (diagnosis): logs/unlock_diag.log, satu baris tiap keadaan berubah
void Diag(uint32_t profile, const uint32_t (&total)[3], const uint32_t (&locked)[3], const char* state) {
    static char last[192] = "";
    static int lines = 0;
    static FILE* f = nullptr;
    char now[192];
    std::snprintf(now, sizeof(now), "%s profile=%08X kit=%u/%u player=%u/%u venue=%u/%u", state, profile, locked[0], total[0],
                  locked[1], total[1], locked[2], total[2]);
    if (lines >= 200 || std::string_view(now) == last) return;
    std::snprintf(last, sizeof(last), "%s", now);
    if (!f) {
#ifdef __ANDROID__
        const std::filesystem::path dir = "/storage/emulated/0/PrdnID/Street2/logs";
#else
        const std::filesystem::path dir = "logs";
#endif
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        f = std::fopen((dir / "unlock_diag.log").c_str(), "w");
        if (!f) return;
        std::fprintf(f, "# unlock_diag.log (%s): terkunci/jumlah sebelum dibuka\n", APP_VERSION_FULL);
    }
    std::fprintf(f, "%s cek_game=%u\n", now, g_checks.load());
    std::fflush(f);
    lines++;
}

// seluruh rentang yang dibaca/ditulis harus memori tamu yang ada, di mana pun alamatnya
bool Readable(uint32_t va, uint32_t size) {
    if (va < 0x10000 || va + size < va) return false;
    for (uint32_t p = va & ~(mem::kPage - 1); p < va + size; p += mem::kPage)
        if (!mem::IsCommitted(p)) return false;
    return true;
}

}  // namespace

void ApplyCheats() {
    if (!Opt().cheat_unlock_all || !kernel::g_base) return;
    static uint32_t tick = 0;
    if (tick++ % 20 != 0) return;  // ditulis ulang tiap 20 present: tahan terhadap profil yang dimuat belakangan
    const uint32_t profile = kernel::R32(kProfilePtr);
    uint32_t total[3] = {}, locked[3] = {};
    if (!Readable(profile, kTrickTable + kTrickRows * kTrickStride)) {
        Diag(profile, total, locked, "profil belum ada");
        return;
    }
    const uint32_t table = profile + kUnlockTable;
    for (int k = 0; k < 3; k++) {
        const Category& c = kCats[k];
        const uint32_t n = kernel::R16(table + c.count_at);
        if (n > (c.count_at - c.array) / kEntryStride) continue;  // profil belum terisi: jangan tulis apa pun
        total[k] = n;
        for (uint32_t i = 0; i < n; i++) {
            uint8_t& flag = kernel::G<uint8_t>(table + c.array + i * kEntryStride + kFlagOffset);
            if (flag) locked[k]++;
            flag = 0;
        }
    }
    for (uint32_t r = 0; r < kTrickRows; r++) kernel::G<uint8_t>(profile + kTrickTable + r * kTrickStride + kTrickFlag) = 0;
    Diag(profile, total, locked, "dibuka");
}

}  // namespace game

// hook 0x37DBB (tools/game_hooks.toml): pengecekan kunci milik game (0x37DA0) sudah menemukan entri di eax dan akan membaca
// byte [eax+8]. Dinolkan di sini, jadi tidak bergantung pada alamat profil.
void UnlockCheck(X86Context& ctx, uint8_t* base) {
    game::g_checks++;
    if (game::Opt().cheat_unlock_all) base[uint32_t(ctx.eax + 8)] = 0;
}
