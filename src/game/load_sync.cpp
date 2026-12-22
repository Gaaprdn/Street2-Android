// layar hitam + force close di pertandingan: pemuat aset game (0xF2490) punya jalur latar belakang. kalau byte
// [mgr+0x21849] menyala, fungsi itu mengantre baca file lalu mengembalikan 0, dan [obj+0x624] diisi belakangan.
// TERUKUR (fc_diag.log, TECNO LJ7): di pertandingan yang rusak isian itu (0xF28D7) tidak pernah datang sebelum
// dipakai di 0xAB370. byte dimatikan supaya selalu lewat jalur langsung (0xF1790), sama seperti pemanggil 0x8142C.
// byte ini hanya diset di 0x81459, dibaca di 0xF24A2, dan dinolkan di 0xF14CE / 0xF251D.
#include <cstdint>

#include "cpu/x86_context.h"
#include "kernel/kernel.h"

void LoadSync(X86Context& ctx, uint8_t*) {
    *static_cast<uint8_t*>(kernel::HostPtr(uint32_t(ctx.edi) + 0x21849)) = 0;
}
