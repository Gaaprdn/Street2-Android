// FIFA Street 2, tahap 1: adegan menu. Off = kontrol sentuh tampil lengkap.
// Kode game lain dibuang; fungsi kosong supaya pemanggilnya tetap bisa dikompilasi.
#include <atomic>

#include "common/hudlog.h"
#include "common/options.h"
#include "core/input.h"

namespace game {
void SceneNoteFile(const std::string&) {}
void SceneNoteFilmFrame() {}
void SceneMatchEdge(bool) {}
// Aturan pengguna (0.3.7): video = hanya SKIP; sesudahnya TOUCH TO CONTINUE (Start); tombol menu baru muncul bila Start
// sudah ditekan di judul DAN game sudah masuk menu. TERUKUR (hud_diag.log): Prime.mus baru dibuka sesudah Start diterima.
namespace {
std::atomic<bool> g_boot{true}, g_started{false}, g_menu{false};
void EndBoot(const char* why) {
    if (g_boot.exchange(false)) hudlog::Line("judul: tombol dimunculkan (%s)", why);
}
}  // namespace
// musik menu dibuka
void SceneNoteMenu() { g_menu = true; }
// intro diputar lagi (game kembali ke awal): kunci ulang layar judul
void SceneRearmTitle() {
    g_started = false;
    g_menu = false;
    if (!g_boot.exchange(true)) hudlog::Line("judul: dikunci ulang (intron.vp6)");
}
Scene FrontScene() {
    if (InMatch()) EndBoot("pertandingan");
    // 0.3.9 (aturan pengguna): begitu layar judul dilewati, tombol muncul. TERUKUR: saveimage.xbx dibuka tepat saat itu
    else if (TitleDone()) EndBoot("judul dilewati");
    else if (g_started && g_menu) EndBoot("Start, masuk menu");
    return g_boot ? Scene::Start : Scene::Off;
}
bool TitlePromptUp() {
    const long long age = FilmAgeMs();
    if (!g_boot || age < 0 || FilmOnScreen()) return false;
    return age > (IntroSeen() ? 500 : 20000);
}
bool TitleTouchReady() { return TitlePromptUp(); }
int MenuRow() { return 0; }
bool TitleMaybeStuck() { return false; }
int SubEntryRow() { return -1; }
int SceneDepth() { return 0; }
void SceneObservePad(int port, const input::Pad& pad) {
    static bool was[4] = {};
    if (port < 0 || port > 3) return;
    const bool start = pad.buttons & 0x10;
    if (start && !was[port] && g_boot && TitlePromptUp()) g_started = true;
    was[port] = start;
}
}  // namespace game
