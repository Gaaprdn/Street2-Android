// FIFA Street 2: UNLOCK per kategori (CHEATS, dibuka dengan password di src/common/menu.cpp): venue, pemain, seragam, trik.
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
// Skill Bills = dword pertama profil. TERUKUR di default.xbe SHA-1 9c59ced6...: 0x2E790 (dipakai getSkillBills dan skillbills di
// menu Rewards) mengembalikan [profil]; 0x37D92 mengurangi harga dari situ saat membeli.
constexpr uint32_t kCheatSkillBills = 99999;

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

// saklar tiap larik di kCats, urutan sama: seragam, pemain, venue
bool CatOn(int k) {
    const Options& o = Opt();
    return k == 0 ? o.cheat_unlock_kits : k == 1 ? o.cheat_unlock_players : o.cheat_unlock_venues;
}

// entri di luar ketiga larik (kategorinya tidak diketahui) hanya dibuka bila ketiganya menyala
bool EntryOn(uint32_t entry) {
    const uint32_t profile = kernel::R32(kProfilePtr);
    const uint32_t off = entry - (profile + kUnlockTable);
    for (int k = 0; k < 3; k++)
        if (off >= kCats[k].array && off < kCats[k].count_at) return CatOn(k);
    return CatOn(0) && CatOn(1) && CatOn(2);
}

// hanya menaikkan: nilai yang sudah lebih besar dibiarkan; setelah membeli diisi lagi
void KeepSkillBills() {
    if (!Opt().cheat_skill_bills || !kernel::g_base) return;
    const uint32_t profile = kernel::R32(kProfilePtr);
    if (!Readable(profile, 4)) return;
    if (kernel::R32(profile) < kCheatSkillBills) kernel::W32(profile, kCheatSkillBills);
}

// Saklar cheat milik game. TERUKUR di default.xbe: 0x340FCE diisi fungsi cheat "RTS unlocked!" (0x971C0), dibaca 0x3F760,
// 0x41230, 0x42277, 0x42BE2. 0x340FCF membuat SP dibaca 1.000.000 (0x2E790, 0x3742F, 0x37C2F, 0x37D7D); saat membeli, game
// menulis 1.000.000 - harga ke profil. 0 hanya ditulis bila port ini yang menyalakan, agar kode dari menu game tidak terhapus.
constexpr uint32_t kRtsFlag = 0x340FCE;
constexpr uint32_t kFreeShopFlag = 0x340FCF;
void GameFlag(uint32_t va, bool on, bool& ours) {
    if ((!on && !ours) || !kernel::g_base || !Readable(va, 1)) return;
    kernel::G<uint8_t>(va) = on ? 1 : 0;
    ours = on;
}

}  // namespace

void ApplyCheats() {
    KeepSkillBills();
    static bool rts = false, shop = false;
    GameFlag(kRtsFlag, Opt().cheat_unlock_rts, rts);
    GameFlag(kFreeShopFlag, Opt().cheat_free_shop, shop);
    const Options& o = Opt();
    if (!(CatOn(0) || CatOn(1) || CatOn(2) || o.cheat_unlock_tricks) || !kernel::g_base) return;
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
            if (CatOn(k)) flag = 0;
        }
    }
    for (uint32_t r = 0; o.cheat_unlock_tricks && r < kTrickRows; r++) kernel::G<uint8_t>(profile + kTrickTable + r * kTrickStride + kTrickFlag) = 0;
    Diag(profile, total, locked, "dibuka");
}

}  // namespace game

// hook 0x37DBB (tools/game_hooks.toml): pengecekan kunci milik game (0x37DA0) sudah menemukan entri di eax dan akan membaca
// byte [eax+8]. Dinolkan di sini, jadi tidak bergantung pada alamat profil.
void UnlockCheck(X86Context& ctx, uint8_t* base) {
    game::g_checks++;
    if (game::EntryOn(uint32_t(ctx.eax))) base[uint32_t(ctx.eax + 8)] = 0;
}
