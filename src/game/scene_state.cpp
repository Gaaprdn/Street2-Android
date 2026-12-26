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
// Layar judul belum bisa dibaca dari game, jadi DUGAAN: judul = sesudah ada video dan tidak ada video di layar.
// 0.3.9: judul dianggap tampil setelah 2 detik tanpa video (jeda antar video tidak dihitung).
// Cadangan agar tidak terkunci: Start kedelapan selalu memunculkan tombol (3 terlalu cepat bila video dilewati).
namespace {
std::atomic<bool> g_boot{true};
std::atomic<long long> g_movie_ms{0};  // kapan video terakhir terlihat, 0 = belum pernah
long long NowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
}
Scene FrontScene() {
    if (MoviePlaying()) g_movie_ms = NowMs();
    if (InMatch()) g_boot = false;
    return g_boot ? Scene::Start : Scene::Off;
}
bool TitlePromptUp() {
    const long long last = g_movie_ms.load();
    return g_boot && last && !MoviePlaying() && NowMs() - last > 2000;
}
bool TitleTouchReady() { return true; }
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
