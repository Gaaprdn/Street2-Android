# Serah-terima (2026-12-18, 0.1.0)

Baca urut: `ATURAN_AI.md`, `ROADMAP.md`, `CATATAN_BUG.md`, lalu file ini. Balas pengguna dalam bahasa Indonesia.

## Keadaan sekarang
- Tahap 1 dan 2 dikerjakan di kode (identitas, ikon, netralisasi NBA). BELUM dibuild dan BELUM diuji.
- Basis: port NBA Street V3 0.1.18 (arsip catatan: `arsip/CATATAN_BUG_NBA.md`, `arsip/CHANGELOG_NBA.md`).
- Butuh dari pengguna: ISO/daftar isi disc FIFA Street 2 (tahap 0) dan `default.xbe.enc` baru + secret `XBE_KEY` (tahap 3).
- `InMatch()` sementara false, `MatchPaused()` false, tidak ada hook (tools/game_hooks.toml kosong), OVERRIDES kosong.
- Aset sentuh (app/src/main/assets/touch/, tools/nba_art.py, tools/ref/nba_skin_*) masih skin NBA: placeholder sampai tahap 10.
  touch.cpp masih berisi perilaku NBA (turbo satu tombol, Block di Y); ganti di tahap 10 dengan skin dari pengguna.
- `default.xbe` tidak ada di repo; minta ke pengguna bila perlu disassembly (`tools/xbe_tool.py`).
