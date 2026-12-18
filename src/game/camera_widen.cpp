// FIFA Street 2, tahap 8b (BELUM AKTIF): pelebaran kamera supaya layar penuh tidak gepeng.
// Hook lama di 0x2239F0 milik NBA Street V3 sudah dicabut (tools/game_hooks.toml kosong). Fungsi di bawah dipertahankan sebagai
// contoh: setelah alamat pembuat matriks perspektif FIFA Street 2 TERUKUR di XBE-nya, tambahkan [[hook]] ke fungsi ini.
// Game menggambar ke bingkai 4:3 (640x480); host meregangkannya (common/aspect.h). HUD 2D tetap 640x480.
#include <cmath>
#include <cstdint>

#include "common/aspect.h"
#include "common/options.h"
#include "cpu/x86_context.h"

namespace game {
void WidenAspect() {}
}  // namespace game

// masuk fungsi: [esp] = alamat kembali, [esp+4] = fov, [esp+8] = aspek, [esp+0xC] = near, [esp+0x10] = far
void NbaProjAspect(X86Context& ctx, uint8_t* base) {
    float* aspect = reinterpret_cast<float*>(base + ctx.esp + 8);
    const float v = *aspect;
    const bool classic = std::fabs(v - 4.0f / 3.0f) < 0.005f || std::fabs(v - 16.0f / 9.0f) < 0.005f;
    if (!classic) return;
    const float want = game::Aspect();
    if (want > 1.34f && want < 4.0f) *aspect = want;  // 4:3 asli dibiarkan; batas atas menahan nilai aneh
}
