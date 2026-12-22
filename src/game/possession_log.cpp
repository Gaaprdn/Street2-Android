// FIFA Street 2, tahap 2a: log penguasaan bola dan status jeda.
// Semua pembacaan memori game NBA Street V3 (0x46701C, 0x44CE50, 0x45DC20, 0x17BF10, ...) dibuang: alamat itu tidak berlaku di
// XBE FIFA Street 2. Fungsinya kosong supaya pemanggilnya (native/input.cpp, native/touch.cpp, common/options.h) tetap bisa
// dikompilasi. Diisi lagi di tahap 9 setelah alamat objek pertandingan FIFA Street 2 TERUKUR.
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>

#include "common/version.h"
#include "cpu/x86_context.h"
#include "host.h"

namespace game {
bool ReplayHudUp() { return false; }
void SilentMeansAttack(int64_t) {}
bool PlayActive() { return true; }
bool HighlightUp(int64_t) { return false; }
void PauseOff(const char*) {}
bool MatchPaused() { return false; }  // tahap 9
bool GamebreakerReady() { return false; }  // 0.2.8: B berapi dan B = Gamebreaker (native/touch.cpp) mati sampai alamat meter FIFA Street 2 TERUKUR (tahap 9)
void PauseNoteStart() {}
void PauseObservePad(bool, bool, bool, bool) {}
int PauseDepth() { return 0; }
void ResetPossessionRole() {}
void PollPossession() {}              // tahap 9
void NotePadA(bool) {}
}  // namespace game

// 0.2.14 (diagnosis, sementara): hook 0x15752A di state gerak UserControl (tools/game_hooks.toml). TERUKUR dari disassembly:
// di titik ini ebp = pemain yang dikendalikan ([[edi+0x964]+0x630]). BELUM TERUKUR: field mana yang berarti "memegang bola";
// karena itu isi objek pemain direkam dua kali per detik ke poss_diag.log untuk dibandingkan. Hapus setelah field ketemu.
void PossMoveA(X86Context& ctx, uint8_t* base) {
    static FILE* f = nullptr;
    static bool tried = false;
    static long written = 0;
    static const auto t0 = std::chrono::steady_clock::now();
    static auto next = t0;
    const auto now = std::chrono::steady_clock::now();
    if (now < next || written > 8l * 1024 * 1024) return;
    next = now + std::chrono::milliseconds(500);
    if (!tried) {
        tried = true;
#ifdef __ANDROID__
        const std::filesystem::path dir = "/storage/emulated/0/PrdnID/Street2/logs";
#else
        const std::filesystem::path dir = "logs";
#endif
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        f = std::fopen((dir / "poss_diag.log").c_str(), "w");
        if (f) written += std::fprintf(f, "# poss_diag.log (%s): kirim file ini utuh\n", APP_VERSION_FULL);
    }
    if (!f) return;
    const uint32_t player = ctx.ebp;
    written += std::fprintf(f, "t=%.1f player=%08X", std::chrono::duration<double>(now - t0).count(), player);
    constexpr uint32_t kFrom = 0x300, kTo = 0x1100;
    if (player >= 0x10000 && player < 0x04000000 - kTo) {
        for (uint32_t off = kFrom; off < kTo; off += 4) {
            uint32_t v;
            std::memcpy(&v, base + player + off, 4);
            written += std::fprintf(f, " %X", v);
        }
    }
    written += std::fprintf(f, "\n");
    std::fflush(f);
}
void PossJuggle(X86Context&, uint8_t*) {}
void PossHudUpdate(X86Context&, uint8_t*) {}
