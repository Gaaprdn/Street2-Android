# Catatan bug dan riwayat (FIFA Street 2)

## Status
Versi 0.1.0 Beta. Tahap 1 dan 2 selesai di kode; BELUM dibuild, BELUM diuji di HP. Riwayat port NBA: `arsip/CATATAN_BUG_NBA.md`.

## Riwayat
- 2026-12-18 (tahap 1 dan 2, 0.1.0):
  Terukur (default.xbe yang diunggah): FIFA STREET 2, EA-133, NA, title 0x45410085, SHA-1 9c59ced6a2e361ba7130bb0dbfdb9106026574d5,
  3.293.184 byte, base 0x10000, XDK 5849 untuk XAPILIB/XGRAPHC/DSOUND/XBOXKRNL/D3D8/LIBCMT, entry 0x24D8B8 (kunci retail).
  Seksi: .text 0x11000 (0x271AD8), XGRPH, DSOUND, D3D 0x28D6C0, XPP, .rdata 0x2A9020, .data 0x30B5E0, DOLBY, $$XTIMAGE, $$XSIMAGE, .XTLID.
  Perubahan: package Recomp.PrdnID.Street2 (Java dipindah ke Recomp/PrdnID/Street2, Street2Activity, nama JNI, manifest, gradle,
  string, folder PrdnID/Street2, street2.toml); ikon dari gambar pengguna (mipmap 48-192 dan ikon adaptif 432); SHA-1 di
  workflow dan game.toml; possession_log.cpp dan match_state.cpp jadi fungsi kosong; OVERRIDES kosong; game_hooks.toml kosong
  (hook 0x2239F0 = alamat NBA, dicabut); deteksi data game AUDIO/DATA.
  Dihapus (HAPUS.txt): app/src/main/java/Recomp/PrdnID/NbaStreetV3, default.xbe.enc dan ci/default.xbe.enc (milik NBA).
  Dipindah: CATATAN_BUG.md dan CHANGELOG.md lama ke arsip/.
  Dampak yang diketahui: InMatch() selalu false, jadi gamepad memakai pemetaan menu (input.cpp) dan sentuh memakai tampilan menu
  sampai tahap 9. Aset sentuh dan perilaku touch.cpp masih NBA (placeholder, tahap 10).
  Belum diverifikasi: seluruh build (tidak ada NDK/Vulkan/glslang di sandbox); nama folder data disc (AUDIO/DATA hanya dugaan dari
  string XBE); terjemahan "PHOTO SAVED TO PICTURES/FIFASTREET2" tidak cocok dengan nama folder baru (peninggalan lama, kosmetik).

## Perlu diingat untuk tahap berikutnya
- Tahap 0: butuh ISO atau daftar isi disc untuk menetapkan folder data.
- Tahap 3: `default.xbe.enc` baru dari XBE FIFA dan secret XBE_KEY harus dibuat pengguna.
- Tahap 4: semua simbol tangan harus dicari ulang (lihat ROADMAP.md).
