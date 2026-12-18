// FIFA Street 2, tahap 2b: deteksi pertandingan.
// Versi NBA menebak dari nama file yang dibuka (D:\sfx\Enviro.ast, D:\fe\ldscreen.viv) dan status memori NBA; keduanya milik
// game lain dan dibuang. Sementara InMatch() selalu false (dampak: gamepad memakai pemetaan menu dan kontrol sentuh memakai
// tampilan menu, input.cpp). Tahap 9: dari status di memori game FIFA Street 2, BUKAN nama file (pelajaran dari NBA).
#include <cstdint>
#include <string>

namespace kernel {
void NoteFileOpen(const std::string&) {}
}  // namespace kernel

namespace game {
void NoteMatchLive(bool) {}
bool InMatch() { return false; }
}  // namespace game
