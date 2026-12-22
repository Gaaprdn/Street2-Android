// logs/fc_diag.log: log khusus force close 0xAB3B4 ([obj+0x624] = 0 di sub_000AB370). Lihat ROADMAP_FC.md.
// Hanya membaca memori game. Hook ada di tools/game_hooks.toml; alamat dari disassembly default.xbe 9c59ced6...
// fc3: dua file. fc_diag.log = sesi berjalan, fc_diag_sebelumnya.log = sesi sebelumnya. Pergantian terjadi saat sesi
// baru menulis catatan pertamanya, jadi sekadar membuka game (tanpa bertanding) tidak membuang log yang crash.
// "pakai" hanya dicatat saat nilainya berubah (kalau dipanggil tiap frame, log tidak cepat penuh), dan saat
// nilainya 0 riwayat objek itu ditulis ulang sekaligus di bawah penanda "=== NOL ===".
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <unordered_map>
#ifdef __ANDROID__
#include <unistd.h>
#endif

#include "common/version.h"
#include "cpu/x86_context.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"

namespace {
struct Event {
    long long ms;
    const char* what;
    uint32_t obj, vt, v624, value, status, esp;
    int tid, stackCount;
    uint32_t stack[10];
};

std::mutex g_mu;
FILE* g_file = nullptr;
Event g_ring[256];
unsigned g_count = 0;
std::unordered_map<uint32_t, uint32_t> g_lastUse;
int g_lines = 0, g_dumps = 0;

uint32_t Read(uint32_t a) {
    return a >= 0x10000 && mem::IsCommitted(a) && mem::IsCommitted(a + 3) ? kernel::R32(a) : 0xDEADDEADu;  // tak terbaca
}

bool Open() {
    if (g_file) return true;
#ifdef __ANDROID__
    const std::filesystem::path dir = "/storage/emulated/0/PrdnID/Street2/logs";
#else
    const std::filesystem::path dir = "logs";
#endif
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    const std::filesystem::path now = dir / "fc_diag.log";
    std::filesystem::rename(now, dir / "fc_diag_sebelumnya.log", ec);  // gagal tanpa akibat bila belum ada
    g_file = std::fopen(now.c_str(), "w");
    if (!g_file) return false;
    std::fprintf(g_file, "# fc_diag.log %s fc3, sesi baru\n", APP_VERSION_FULL);
    return true;
}

void Write(const Event& e) {
    std::fprintf(g_file, "%lld t=%d %s obj=%08X vt=%08X v624=%08X baru=%08X status=%08X esp=%08X stack:", e.ms, e.tid, e.what,
                 e.obj, e.vt, e.v624, e.value, e.status, e.esp);
    for (int i = 0; i < e.stackCount; i++) std::fprintf(g_file, " %X", e.stack[i]);
    std::fputc('\n', g_file);
}

void Log(X86Context& ctx, const char* what, uint32_t obj, uint32_t value, bool use = false) {
    static const auto start = std::chrono::steady_clock::now();
    std::lock_guard<std::mutex> lock(g_mu);
    const uint32_t v624 = Read(obj + 0x624);
    if (use) {
        const auto it = g_lastUse.find(obj);
        if (it != g_lastUse.end() && it->second == v624) return;
        g_lastUse[obj] = v624;
    }
    Event e{};
    e.ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
    e.what = what;
    e.obj = obj;
    e.vt = Read(obj);
    e.v624 = v624;
    e.value = value;
    e.status = Read(obj + 0x5AC);
    e.esp = uint32_t(ctx.esp);
#ifdef __ANDROID__
    e.tid = int(gettid());
#endif
    for (int i = 0; i < 64 && e.stackCount < 10; i++) {
        const uint32_t v = Read(e.esp + i * 4);
        if (v >= 0x11000 && v < 0x282AD8) e.stack[e.stackCount++] = v;
    }
    g_ring[g_count++ % 256] = e;
    if (!Open()) return;
    if (g_lines < 1000) Write(e), g_lines++;
    if (use && v624 == 0 && g_dumps < 5) {
        g_dumps++;
        std::fprintf(g_file, "=== NOL #%d obj=%08X, riwayat (terlama dulu) ===\n", g_dumps, obj);
        for (unsigned i = g_count > 256 ? g_count - 256 : 0; i < g_count; i++)
            if (g_ring[i % 256].obj == obj) Write(g_ring[i % 256]);
        std::fprintf(g_file, "=== akhir NOL #%d ===\n", g_dumps);
    }
    std::fflush(g_file);
}
}  // namespace

void FcCtor(X86Context& c, uint8_t*) { Log(c, "ctor-kosong", c.esi, c.ebx); }
void FcSetA(X86Context& c, uint8_t*) { Log(c, "isi-69114", c.esi, c.eax); }
void FcSetB(X86Context& c, uint8_t*) { Log(c, "isi-81438", c.esi, c.eax); }
void FcSetC(X86Context& c, uint8_t*) { Log(c, "isi-8146D", c.esi, c.eax); }
void FcSetD(X86Context& c, uint8_t*) { Log(c, "isi-F28D7", c.edx, c.eax); }
void FcClearA(X86Context& c, uint8_t*) { Log(c, "hapus-69041", c.esi, c.edi); }
void FcClearB(X86Context& c, uint8_t*) { Log(c, "hapus-8FC4B", c.esi, c.edi); }
void FcUse(X86Context& c, uint8_t*) { Log(c, "pakai-AB370", c.ecx, Read(uint32_t(c.ecx) + 0x624), true); }
