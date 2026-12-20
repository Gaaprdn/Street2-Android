## 0.2.7 (Beta, belum dirilis)

versionCode: baseline 1.000.000.000 dipertahankan (APK baru harus bisa menimpa yang lama); bawaan build lokal 207, CI memakai nomor run lewat -PversionCode.
Package name diganti dari Recomp.PrdnID.Street2 ke Recomp.PrdnID.FifaStreet2 (applicationId, namespace, folder dan package Java, nama fungsi JNI
native/input.cpp, dokumentasi). Versi dinaikkan ke 0.2.7. Folder data PrdnID/Street2 di penyimpanan tidak berubah. Catatan: karena package
berbeda, APK ini terpasang sebagai aplikasi baru dan tidak menimpa versi lama.

## 0.1.3 (Beta, belum dirilis)

Tahap 0 selesai: daftar isi disc FIFA Street 2 diterima dari pengguna. Root disc hanya default.xbe dan folder data/. Deteksi data game
(native/game_files.cpp) kini hanya menerima folder DATA (tebakan AUDIO dibuang, folder itu tidak ada di root); teks "missing" di src/common/game_info.cpp dan
CLAUDE.md disesuaikan. Tidak ada perubahan lain.

## 0.1.2 (Beta, belum dirilis)

Tahap 3 (persiapan build): repo Street2 di GitHub ternyata belum lengkap (hanya file yang diubah sesi 1-4), sehingga build pertama gagal di
langkah Recompiler ("tools does not appear to contain CMakeLists.txt"). street2.zip kali ini berisi SELURUH repo: basis port NBA Street V3 (0.1.18)
ditimpa perubahan Street2 (identitas, netralisasi NBA, simbol 0.1.1, default.xbe.enc FIFA). Tidak ada perubahan kode game.
Workflow build.yml dipasang manual di .github/workflows (ekstrak.yml tidak boleh mengubah .github).

## 0.1.1 (Beta, belum dirilis)

Tahap 4 (sebagian): alamat simbol FIFA Street 2 diukur di default.xbe dan dimasukkan ke OVERRIDES di tools/ensure_symbols.py:
BeginPush 0x2932F0, EndPush 0x293310, SetPalette 0x28FE20, IsBusy 0x28FF40, Begin/End/GetVisibilityTestResult 0x28FF70/0x290010/0x28F0A0,
D3D_FvfShader 0x2A1000 (dugaan kuat), IDirectSoundBuffer_SetEG 0x285D8F, _Pause 0x285E43. D3D__pDevice = 0x29E968 (pembanding untuk game.toml hasil build).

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
