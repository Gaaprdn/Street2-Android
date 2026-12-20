## 0.2.8 (Beta, belum dirilis)

Permintaan pengguna: ambil tombol (termasuk skin dan pengaturannya) serta splash screen (termasuk update dan notifikasi) dari game FIFA Street pertama.
Belum dibuild dan belum diuji di HP.
- Splash: `StreetScreen.java` jadi satu-satunya skin layar/dialog (layar awal dengan LANJUT, GITHUB, DONASI; impor; semua pesan). `GlassDialog` dan
  `StreetDialog` dihapus. Game kini menunggu tombol LANJUT (`nativeStartGame`, `WaitForStartButton` di native/main.cpp); pesan native lewat
  `host::Message` (native/update.cpp, host.h). Banner update di layar awal (isi dari catatan rilis GitHub), banner notifikasi dari `notice.json` di
  root repo GitHub (`NoticeChecker.java`; `aktif: false` bawaan). Update menang atas notifikasi. Cek update/notifikasi mati selama `defaultGithubRepo`
  di app/build.gradle kosong. Latar `assets/street/bg_start.jpg` SEMENTARA (turunan ilustrasi lama), ganti dengan artwork final.
- Tombol: 16 gambar A B X Y (m_, d_, wl_, wld_) diganti skin sepak bola (Passing, Shooting, Crossing, Show Off; Switch, Intercept, Tackle);
  `tools/fifa_art.py`, `tools/ref/fifa_skin_*.jpg`; `tools/nba_art.py` kini hanya turbo dan cincin stik.
- touch.cpp: label L2/R2/L/R, tata letak match dan menu baru (terukur dari screenshot FIFA Street 1, perlu dicek di FIFA Street 2), Y punya tempat sendiri
  (aturan Y/B khusus NBA dibuang), tombol menu tambahan L R L2 R2 L3 R3 dan stik (Edit Layout halaman D-PAD), A B X Y menu lebih rapat,
  B = Gamebreaker dan B berapi (mati: `game::GamebreakerReady()` sementara false di possession_log.cpp).
- Tidak dibawa: bentuk HUD 16:9 / HudSqueeze, VIBRATION, VIDEO FILL, opsi grafis, deteksi jeda (semuanya milik game pertama atau alamatnya belum terukur).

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
