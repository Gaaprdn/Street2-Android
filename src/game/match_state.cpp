// FIFA Street 2, 0.2.9: deteksi pertandingan lewat nama file yang dibuka game (cara FIFA Street pertama, tahap 7a versi file).
// Game pertama TERUKUR (hud_diag.log 0.1.38, satu sesi): mulai = D:\DATA\frontend\ingame.big dibuka (tidak dibaca sebelum itu),
// selesai = frontend dimuat ulang (preloadz.big, feman.big). Untuk FIFA Street 2 nama file yang sama ada di disc (isi_disc.txt):
// data/hud/ingame.big, data/hud/feman.big, data/preloadz.big, jadi dipakai folder baru (data/hud). Nama dicocokkan dari ekor jalur.
// DUGAAN/BELUM DIVERIFIKASI di FIFA Street 2: apakah ingame.big baru dibuka saat pertandingan dimuat (bukan di boot atau menu), dan
// apakah feman.big/preloadz.big dibuka saat kembali ke menu. Cek gpu_diag.log (kolom m=1 di pertandingan, m=0 di menu); hud_diag.log
// (baris "match:" beserta nama file) hanya ada bila HUD LOG menyala, yang bawaannya mati.
// Batasan sama dengan game pertama: flag menyala sejak LOADING pertandingan dan tetap menyala di menu jeda (jeda belum dideteksi).
// Pelajaran NBA (ROADMAP): nama file tidak selalu andal; bila log menunjukkan flag salah, ganti ke status di memori game (tahap 9).
#include <atomic>
#include <mutex>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <string>

#include "common/hudlog.h"

namespace game { void ResetPossessionRole(); }  // src/game/possession_log.cpp

namespace game {
void SceneRearmTitle();  // scene_state.cpp
void SceneNoteMenu();
}

namespace kernel {
long long NowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

namespace {
std::atomic<bool> g_in_match_file{false};
std::atomic<long long> g_movie_read_ms{-100000};  // kapan file .vp6 terakhir dibaca
std::atomic<bool> g_movie_hold{false};  // 0.3.8: video masih tampil walau file-nya sudah habis dibaca

bool EndsWith(const std::string& s, const char* tail) {
    const size_t n = std::char_traits<char>::length(tail);
    return s.size() >= n && s.compare(s.size() - n, n, tail) == 0;
}
}  // namespace

bool MatchFlag() { return g_in_match_file.load(); }

// TERUKUR (hud_diag.log): intron.vp6 = video sebelum judul; D:\data\saveimage.xbx dibuka tepat saat Start diterima di judul
std::atomic<bool> g_intro_seen{false}, g_title_done{false};
bool IntroSeen() { return g_intro_seen.load(); }
bool TitleDone() { return g_title_done.load(); }

// video dianggap masih diputar sampai 1,5 detik setelah bacaan terakhir (DUGAAN: game membaca .vp6 sedikit-sedikit)
bool MovieFlag() { return !g_in_match_file.load() && NowMs() - g_movie_read_ms.load() < 1500; }

void NoteMovieRead(const std::string& name) {
    const size_t n = name.size();
    if (n >= 4 && name[n - 4] == '.' && std::toupper(static_cast<unsigned char>(name[n - 3])) == 'V' &&
        std::toupper(static_cast<unsigned char>(name[n - 2])) == 'P' && name[n - 1] == '6') {
        // hud_diag.log: nama tiap video, untuk mengenali video layar judul
        static std::string last;
        static std::mutex lock;
        std::lock_guard<std::mutex> guard(lock);
        if (name != last) hudlog::Line("video: %s", (last = name).c_str());
        g_movie_read_ms = NowMs();
    }
}

// dipanggil SDK pada tiap file yang dibuka game (weak, sdk/runtime/kernel/files.cpp), thread mana pun
void NoteFileOpen(const std::string& raw) {
    std::string n = raw;
    for (char& c : n) c = c == '/' ? '\\' : char(std::toupper(static_cast<unsigned char>(c)));
    if (EndsWith(n, "\\MOVIES\\INTRON.VP6")) {
        g_intro_seen = true;
        if (!g_in_match_file.load()) {
            g_title_done = false;
            game::SceneRearmTitle();
        }
    }
    if (EndsWith(n, "\\DATA\\SAVEIMAGE.XBX")) g_title_done = true;
    if (EndsWith(n, "\\AUDIO\\PRIME.MUS")) game::SceneNoteMenu();
    bool next = g_in_match_file.load();
    if (EndsWith(n, "\\HUD\\INGAME.BIG")) next = true;
    else if (EndsWith(n, "\\PRELOADZ.BIG") || EndsWith(n, "\\HUD\\FEMAN.BIG")) next = false;
    if (next != g_in_match_file.exchange(next)) {
        hudlog::Line("match: %d (%s)", next ? 1 : 0, raw.c_str());
        if (next) game::ResetPossessionRole();
    }
}
}  // namespace kernel

namespace kernel {
bool MatchFlag();
bool MovieFlag();
bool IntroSeen();
bool TitleDone();
long long NowMs();
}

namespace game {
void NoteMatchLive(bool) {}

bool InMatchFile() { return kernel::MatchFlag(); }

bool InMatch() { return kernel::MatchFlag(); }
bool MoviePlaying() { return kernel::MovieFlag() || kernel::g_movie_hold.load(); }

std::atomic<bool> g_film{false};  // 0.3.10: video layar penuh (bukan video latar menu)
std::atomic<long long> g_film_seen_ms{0};  // kapan video terakhir di layar, 0 = belum pernah
bool FilmOnScreen() { return g_film.load(); }
long long FilmAgeMs() { const long long t = g_film_seen_ms.load(); return t ? kernel::NowMs() - t : -1; }
bool IntroSeen() { return kernel::IntroSeen(); }
bool TitleDone() { return kernel::TitleDone(); }

// dipanggil renderer tiap present. TERUKUR (hud_diag.log): video dan logo EA BIG 5 draw per frame, layar judul 10; batas 7
void NoteFrameDraws(unsigned draws) {
    if (kernel::MovieFlag()) kernel::g_movie_hold = true;
    else if (draws > 7 || kernel::MatchFlag()) kernel::g_movie_hold = false;
    g_film = MoviePlaying() && draws <= 7 && !kernel::MatchFlag();
    if (g_film) g_film_seen_ms = kernel::NowMs();
}

// trik render turunan NBA (potong render target sekunder, refleksi kubus, tabel FX, HudPhase) belum diverifikasi untuk FIFA Street 2:
// tetap mati supaya menyalakan InMatch() tidak mengubah gambar 3D. Pemampatan HUD tidak lewat sini lagi (touch::HudSqueeze).
bool MatchRenderTweaks() { return false; }
}  // namespace game
