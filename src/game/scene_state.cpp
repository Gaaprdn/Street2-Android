// FIFA Street 2, tahap 1: adegan menu. Off = kontrol sentuh tampil lengkap.
// Kode game lain dibuang; fungsi kosong supaya pemanggilnya tetap bisa dikompilasi.
#include <atomic>
#include <chrono>

#include "common/options.h"
#include "core/input.h"

namespace game {
void SceneNoteFile(const std::string&) {}
void SceneNoteFilmFrame() {}
void SceneMatchEdge(bool) {}
// 0.3.8: dari boot sampai Start pertama di layar judul, adegan = Start (tanpa tombol, sentuh di mana saja = Start).
// TERUKUR (hud_diag.log): judul = sesudah intron.vp6 dan tidak ada video di layar; selesai saat saveimage.xbx dibuka.
// Cadangan agar tidak terkunci: 20 detik tanpa video (bila nama intro berbeda), atau Start kedelapan.
namespace {
std::atomic<bool> g_boot{true};
std::atomic<long long> g_film_ms{0};  // kapan video terakhir di layar, 0 = belum pernah
long long NowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
}  // namespace
Scene FrontScene() {
    if (FilmOnScreen()) g_film_ms = NowMs();
    if (InMatch() || TitleDone()) g_boot = false;
    return g_boot ? Scene::Start : Scene::Off;
}
bool TitlePromptUp() {
    const long long last = g_film_ms.load();
    if (!g_boot || !last || FilmOnScreen()) return false;
    return NowMs() - last > (IntroSeen() ? 500 : 20000);
}
bool TitleTouchReady() { return TitlePromptUp(); }
int MenuRow() { return 0; }
bool TitleMaybeStuck() { return false; }
int SubEntryRow() { return -1; }
int SceneDepth() { return 0; }
void SceneObservePad(int port, const input::Pad& pad) {
    static bool was[4] = {};
    static int presses = 0;
    if (port < 0 || port > 3) return;
    const bool start = pad.buttons & 0x10;
    if (start && !was[port] && g_boot && (TitlePromptUp() || ++presses >= 8)) g_boot = false;
    was[port] = start;
}
}  // namespace game
