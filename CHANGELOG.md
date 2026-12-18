## 0.1.0 (Beta, belum dirilis)

Basis port FIFA Street 2 (tahap 1 dan 2 roadmap), dari kerangka port NBA Street V3 (0.1.18).
- Package `Recomp.PrdnID.Street2`, activity `Street2Activity`, folder `PrdnID/Street2`, pengaturan `street2.toml`, nama app "Street2".
- Ikon app dari gambar pengguna (PRDN Studios, "Next Strikers Charged"): ikon biasa dan ikon adaptif.
- Identitas XBE: FIFA Street 2 (EA-133, USA), title 0x45410085, SHA-1 9c59ced6a2e361ba7130bb0dbfdb9106026574d5 (workflow, game.toml).
- Kode khusus NBA dinetralkan: possession_log.cpp dan match_state.cpp jadi fungsi kosong (InMatch() selalu false sementara);
  `OVERRIDES` di tools/ensure_symbols.py dikosongkan; hook 0x2239F0 di tools/game_hooks.toml dicabut.
- Deteksi data game: folder AUDIO atau DATA (DUGAAN) menggantikan folder NFS milik NBA.
- Catatan dan changelog NBA dipindah ke arsip/.
- Nama zip hasil kerja diganti jadi street2.zip (ATURAN_AI.md, ekstrak.yml).
