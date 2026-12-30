# Catatan bug dan riwayat (FIFA Street 2)

## Status
Versi 0.3.6 Beta (kode saja, BELUM dibuild, BELUM diuji di HP). Riwayat port NBA: `arsip/CATATAN_BUG_NBA.md`.

## Riwayat
- 2026-12-30 (0.3.9 Tester, UJI; BELUM dibuild/diuji): TERUKUR (crash.log, RMX3561, mt6895): vkWaitForFences -4 (DEVICE_LOST), bukan
  timeout, juga di 0.3.9. Log tidak menyebut venue; DUGAAN ini macet Amsterdam. DUGAAN sebab: jalur khusus Mali. UJI: ETC2 dan
  min16float dimatikan, hitam 256x256 dicabut, kListVersion 3. Bila tetap macet, keduanya bukan sebab.
- 2026-12-27 (0.3.9; BELUM dibuild/diuji): TERUKUR dari fe.viv: Press Start = f_BOOT_i_0900, Save Game Options = f_BOOT_i_0300.
  Pencatat di text_patch.cpp. BELUM DIKETAHUI: fe.viv dibaca per layar atau sekaligus. Cek log "layar:" sesudah judul.
- 2026-12-27 (0.3.9; BELUM dibuild/diuji di HP): screenshot pengguna: mentok di Save Game Options, tombol hilang, TOUCH TO
  CONTINUE masih tampil. DUGAAN (dari baca kode): layar itu muncul sebelum Prime.mus dibuka, jadi adegan tetap Start.
  Diubah: scene_state.cpp (boot berakhir saat TitleDone: saveimage.xbx dibuka, tanpa timer). Cek: pasang baru tanpa save.
- 2026-12-27 (0.3.8 UJI; BELUM dibuild/diuji di HP): TERUKUR (hud_diag.log TECNO 0.3.4): macet Amsterdam terjadi sesudah
  tex 256x256 dibaca dari render target, sebelum script_intro_01. Pixel 7a melewati titik itu. DUGAAN: pembacaan itu
  memicu macet di sebagian Mali. UJI: diganti hitam di native/vulkan.cpp. ETC2/min16float dikembalikan seperti semula.
- 2026-12-27 (0.3.7, diminta pengguna; BELUM dibuild/diuji di HP): tombol muncul di judul setelah video lama. Aturan baru:
  SKIP, lalu Start, lalu tombol hanya bila sudah masuk menu (Prime.mus dibuka). BELUM DIUJI: pemasangan baru tanpa save.
- 2026-12-27 (0.3.7; BELUM dibuild/diuji di HP): TERUKUR (crash.log 0.3.4, TECNO LH8n, 2026-12-23 00:46): sistem mematikan
  game di background, EXCESSIVE CPU USAGE. DUGAAN sebab: hanya game thread yang menunggu (sebelum present), thread lain jalan.
  Diubah: thread guest menunggu di SuspendPoint, vblank dan audio dijeda, jam kernel 100 ms. Bukan perbaikan macet Amsterdam.
- 2026-12-26 (0.3.6): macet di Amsterdam (selalu; log 0.3.4, TECNO LH8n, mt6833). TERUKUR: file stadion terbaca,
  163 tekstur diunggah seperti venue lain, lalu tidak ada frame; audio jalan, possession: DEFENSE 12 detik kemudian.
  DUGAAN: render thread/GPU berhenti sementara logika game masih jalan. Belum diperbaiki. native/main.cpp: dump semua
  thread ke crash.log setelah 5 detik tanpa frame.
  Percobaan (DUGAAN, BELUM diuji): FailGpu menghentikan render diam-diam; batas tunggu 5 -> 15 s dan dicatat ke
  crash.log (native/vulkan.cpp).
- 2026-12-26 (0.3.6, diminta pengguna; BELUM dibuild/diuji di HP): MORE GAME pindah dari GENERAL ke tab MORE GAMES (screenshot pengguna):
  baris judul + GITHUB + TELEGRAM (t.me/PrdnID). Diubah: menu.cpp, more_games.json.
- 2026-12-26 (0.3.5; BELUM dibuild/diuji di HP): hud_diag.log: intro, judul, Start, saveimage.xbx berjalan. Judul sempat
  diperbesar 1,23x (diperlakukan sebagai video selama 1,5 detik); present dan pemampatan kini memakai FilmOnScreen.
  TOUCH TO CONTINUE jadi gambar (touch_continue.png) di atas copyright.
- 2026-12-26 (0.3.5; BELUM dibuild/diuji di HP): TOUCH TO CONTINUE tidak muncul karena waktu video hanya dicatat di
  FrontScene, yang tidak dipanggil selama video. Kini dicatat di NoteFrameDraws. SKIP hanya pada intron.vp6 saat boot.
- 2026-12-26 (0.3.5; BELUM dibuild/diuji di HP): TERUKUR dari hud_diag.log pengguna: video/EA BIG 5 draw per frame (batas
  lama 4, jadi EA BIG kembali 4:3 dan SKIP tidak muncul), judul 10; intron.vp6 sebelum judul; saveimage.xbx dibuka saat
  judul dilewati. Deteksi 6 detik dan BootFill dibuang.
- 2026-12-26 (0.3.5; BELUM dibuild/diuji di HP): 2 screenshot. DUGAAN sebab: layar EA BIG dikira judul (tap di sana mengakhiri
  boot, lalu tombol muncul di judul) dan ikut dimampatkan 4:3. Kini judul = 6 detik tanpa video layar penuh, tap sebelumnya
  diabaikan, pemampatan mati sebelum judul, SKIP memakai wl_skip. hud_diag.log mencatat "video: nama" untuk deteksi tepat.
- 2026-12-26: permintaan pengguna: versi tetap 0.3.5 (menggantikan aturan naik versi). Nomor 0.3.6-0.3.10 di catatan hanya urutan perubahan.
- 2026-12-26 (0.3.10; BELUM dibuild/diuji di HP): tombol SKIP saat video (DUGAAN: video = draw <= 4; Start saat boot, A
  sesudahnya) dan MORE GAME di GENERAL dari more_games.json (MoreGames.java).
- 2026-12-26 (0.3.9; BELUM dibuild/diuji di HP): melengkapi 0.3.8 (belum ada di repo yang diunggah). Gear/tombol atas ikut
  disembunyikan saat boot; setelan MENU BUTTONS/MATCH LAYOUT tidak memunculkan tombol saat boot; judul = 2 detik tanpa video;
  cadangan Start ke-8. DUGAAN: judul tidak memakai video latar; bila ya, tulisan tidak muncul dan perlu 8 ketukan.
- 2026-12-26 (0.3.8; BELUM dibuild/diuji di HP): permintaan pengguna (screenshot EA BIG): video kembali 4:3, tombol muncul
  sebelum Press Start, ganti teks. DUGAAN video: mode video mati 1,5 detik setelah bacaan .vp6 terakhir; kini ditahan
  selama draw per frame <= 4. Adegan Start dari boot (scene_state.cpp), letak judul hanya DUGAAN. Teks game dikosongkan
  lewat PatchRead (hud_diag.log "teks:" bila kena). Cek: intro penuh, tidak ada tombol, tulisan di judul, tombol muncul
  sesudah Start, menu tidak ikut teregang.
- 2026-12-26 (0.3.7; BELUM dibuild/diuji di HP): bar skor di FULL SCREEN masih salah (2 screenshot pengguna); FPS ditunda.
  Dari screenshot: oranye hanya tampak di bagian bar yang berada di luar posisi asli (sebelum dimampatkan), jadi DUGAAN:
  penutup bar digambar tidak dimampatkan. Di pertandingan draw dengan depth write dikecualikan (ext.y = 0). Diubah:
  native/vulkan.cpp (ext.y = 1 untuk semua draw saat squeeze aktif; syarat w = 1 di shader tetap). Cek: FULL SCREEN,
  bar kedua tim, juga efek 3D/bayangan tidak bergeser. Bila masih salah: periksa D3DDevice_Clear dengan rect dan HUD LOG.
- 2026-12-26 (0.3.6, ROADMAP_FPS tahap 0; BELUM dibuild/diuji di HP): kunci fps 60 dibuka untuk 30 (UJI) agar kecepatan
  game bisa diukur; log `perf: speed`. Diubah: menu.cpp, main.cpp, d3d8.cpp, version.h.
  Dari baca kode: pada cap 30, BeatPublish menolak periode 33 ms, jadi thread vblank jalan sendiri di 60 Hz (cara (a)
  tahap 1, 2 vblank per frame, sudah berlaku). DUGAAN: bila game tetap melambat di 30, ia menghitung per frame, bukan per
  vblank, dan perlu cara (b): hook delta waktu (butuh default.xbe).
- 2026-12-26 (0.3.5; BELUM dibuild/diuji): permintaan pengguna: video layar penuh. Diubah: files.cpp (NoteMovieRead), match_state.cpp,
  touch.cpp, vulkan.cpp (kMovieHlsl). DUGAAN: deteksi lewat bacaan .vp6; warna/bar dikenali dari piksel. Cek: intro, menu, adegan gelap.
- 2026-12-26 (0.3.5; BELUM dibuild/diuji): pengguna: di INTERFACE WIDTH 16:9 bar benar, di FULL SCREEN isi bar muncul di ujung
  yang salah. DUGAAN: scissor game tidak ikut dimampatkan. Diubah: native/vulkan.cpp (Draw). Cek: FULL SCREEN, poin > 0.
- 2026-12-26 (0.3.5): laporan pengguna: bar di skor tim diduga bug; masih sama setelah uji hook LoadSync (versi build yang diuji
  belum dipastikan). Hook dipasang lagi. Belum dipastikan apakah itu meter gamebreaker yang memang terisi per blok.
- 2026-12-26 (0.3.5, versi tetap atas permintaan pengguna; BELUM dibuild/diuji di HP): permintaan pengguna: kredit jadi "Fifa Street 2 PRDN Team (versi)" (menu dan
  dialog kredit), sub ENGINE berisi PrdnXBE di Pengaturan > CREDITS. Diubah: src/common/menu.cpp, src/common/version.h,
  Street2Activity.java, strings.xml (values, values-in), CHANGELOG.md.
- 2026-12-26 (0.3.6; BELUM dibuild/diuji di HP): permintaan pengguna: DXT ke ETC2 untuk Mali (native/etc2.h, vendorID 0x13B5,
  di bawah MAX, bukan tekstur 3D). Terukur di PC (1 core): blok hasil encoder didekode dengan Mesa GLES, alpha 0/255 tetap
  persis, PSNR 35-42 dB pada gambar uji halus; 512x512 sekitar 50-75 ms tanpa mip. Belum diverifikasi: build Android, waktu di
  HP (encoder jalan di render thread, bisa tersendat saat tekstur pertama dimuat), tampilan. Cadangan: kualitas MAX.
- 2026-12-26 (0.3.5; BELUM dibuild/diuji di HP): permintaan pengguna: optimasi khusus Mali (semua Mali). Presisi min16float untuk
  r0, r1, v0, v1 dan hasil antara combiner (vendorID 0x13B5); program dengan mux LSB tetap penuh. kListVersion 2 agar shader
  lama tidak dimuat lagi. Belum diverifikasi: kompilasi glslang, apakah min16float menjadi RelaxedPrecision di SPIR-V, besar
  penghematan, tampilan. Cek: log tanpa "does not compile", warna dan efek di pertandingan.
- 2026-12-22 (0.3.4; BELUM dibuild/diuji di HP): permintaan pengguna: tombol hidden bertema WHITE LINE; match memuat semua
  tombol, hidden bawaan (match_version 17 memaksa yang baru hidden pada simpanan lama). Gambar: tools/whiteline_extra_art.py.
  Diubah: native/touch.cpp. XBOX tidak diubah tampilannya. Cek: Edit Layout match dan menu, SHOW, lalu tekan di pertandingan.
- 2026-12-22 (0.3.3; BELUM dibuild/diuji di HP): TECNO LJ7, pengaman 0xAB3B4 jalan tetapi layar hitam lalu SIGSEGV
  (fault 0x100000464, 2 laporan). TERUKUR: fc_diag, 0xF2490 mengembalikan 0 (jalur antrean) dan isian 0xF28D7 tidak datang
  sebelum dipakai; pertandingan pertama di sesi yang sama terisi. DUGAAN: objek itu lapangan (layar hitam hanya lapangan
  yang hilang) dan SIGSEGV akibat objek kosong yang sama. Diubah: hook 0xF24A2 mematikan byte [mgr+0x21849] sehingga muat
  selalu langsung. BELUM DIKETAHUI: kenapa antrean latar belakang (0xEA950) tidak selesai. Risiko: layar muat bisa diam
  sebentar. Cek: fc_diag.log `isi-8146D` harus baru != 0; crash.log tanpa `guard:`.
- 2026-12-22 (0.3.2 fc3; BELUM dibuild/diuji di HP): fc_diag menyimpan 2 file (berjalan dan sebelumnya). Perlu rekompilasi.
- 2026-12-22 (0.3.2 fc2, versi tetap atas permintaan pengguna; BELUM dibuild/diuji di HP): 2 laporan bug 0.3.2 (24117RN76O dan SM-N975F) TERUKUR crash yang sama:
  SIGABRT di 0xAB3B4, in_match=1, this=862DA880. fc1 belum ada di repo yang diunggah. fc_diag diubah: `pakai` hanya saat nilai berubah,
  riwayat objek ditulis saat v624=0, tambah id thread. Perlu rekompilasi penuh.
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

- 2026-12-21 (0.2.10, overlay FPS dua versi dari gambar referensi pengguna; BELUM dibuild/diuji di HP): lihat CHANGELOG.md. TERUKUR: kode gambar
  (blok 0.2.10 di `src/common/menu.cpp`) dikompilasi `g++ -std=c++17 -Wall -Wextra` terhadap stub ImGui (tanpa peringatan) dan dirender ulang dengan font
  yang sama pada layar 2400x1080: letak dan ukuran cocok dengan kedua gambar referensi (selisih sekitar 1-2 px gambar referensi). Tidak terukur: build
  Android penuh (tidak ada NDK/SDL/Vulkan di sandbox), ketebalan cahaya angka di layar HP, dan apakah ImGui v1.91.0 memuat TTF hasil konversi
  (Inter diubah dari OTF ke TTF dengan fontTools; subset ASCII + derajat; bila font tidak tampil, `ui::PerfFont` null dan overlay tidak digambar sama sekali).
  DUGAAN: letak overlay (tengah atas, tinggi bar 9% tinggi layar, mulai 0,8% dari atas) menutupi sebagian HUD tengah (skor/"HIGH PASS 100", yang mulai
  sekitar baris 8,1% tinggi layar); ukuran dan posisi ada di `DrawSimpleOverlay`/`DrawStreetOverlay` (faktor `k` dan `screen.y * 0.008f`), perlu disesuaikan
  dari screenshot HP. Font gambar asli tidak tersedia (gambar dibuat AI): angka = Inter (cocok), judul nama HP SIMPLE = Poppins (mendekati, lebih lebar
  dari Google Sans, jadi dirapatkan -0,8 px), judul grafiti STREET2 untuk HP selain "Google Pixel 7" = tulisan buatan kode (Comic Relief Bold bertepi hitam di atas bercak abu-abu, garis/tetesan kuning), mirip tetapi bukan huruf grafiti asli gambar. Logo G dihapus.
  Cara cek: FPS OVERLAY = SIMPLE dan STREET2 di dalam pertandingan; bandingkan dengan `tools/ref/perf_simple.jpg` dan `perf_street.jpg`.

- 2026-12-21 (0.2.9, aspek kamera 3D; BELUM dibuild/diuji di HP): project.zip lama pengguna (devbug35) sudah memuat caranya; alamatnya DIPERIKSA ulang di
  default.xbe FIFA Street 2 (SHA-1 9c59ced6...). TERUKUR: float 1.33 di 0x2CC7B8 (pembaca hanya 0xF5BA1 dan 0xF5BAF), float 0.7519 di 0x2CC7B4 (pembaca 0xF5BD3),
  float 0.3183 (1/pi) di 0x2CC7B0 (0xF5C05) dan 180.0 di 0x2C07A4; pembuat kamera 0xF5B00 membaca display[+0x28B]/[+0x28C] (flag widescreen), mengalikan dua nilai
  bingkai dengan 1.33 (atau 0.7519 untuk 4:3 saja) lalu memanggil pembuat frustum 0x199D40 di 0xF5C0E. `camera_widen.cpp` kini menulis kedua float mengikuti
  `game::Aspect()` (1.33 di 16:9 = nilai game, sekitar 1.66 di 20:9), tanpa hook dan tanpa rekompilasi. Koreksi catatan sebelumnya hari ini: pasangan float
  4:3/16:9 "bentuk game pertama" memang tidak ada, tetapi pasangan 1.33/0.7519 ini adalah padanannya (pencarian saya tadi mencari 1.7778 dan 1.3333 persis,
  bukan 1.33). DUGAAN: nilai itu sudut yang diskalakan linear; di layar sangat lebar mungkin perlu faktor lebih kecil. Ukur di HP: pertandingan di 16:9 (harus
  sama seperti sebelumnya) dan FULL SCREEN 20:9 (lebar lapangan tidak gepeng). Catatan lama: fungsi 0x199D40 = pembuat frustum, bukan tempat aspek.

- 2026-12-21 (0.2.9, widescreen dan deteksi match dari repo Street-Android; BELUM dibuild/diuji): lihat CHANGELOG.md. TERUKUR (di repo game pertama,
  bukan di FIFA Street 2): InMatch dari ingame.big (hud_diag.log 0.1.38), 2D game pertama sudah dimampatkan sendiri untuk layar lebar (screenshot 0.1.50),
  menu masih melebar tanpa `ext.y = 2` (screenshot 0.1.47). DUGAAN di FIFA Street 2: (1) ingame.big di data/hud baru dibuka saat pertandingan dimuat, dan
  feman.big/preloadz.big dibuka saat kembali ke menu (nama dari isi_disc.txt, pola belum dilihat di log FIFA Street 2); (2) bentuk HUD 16:9 pas
  (disc punya data/hud/widescrn.big); (3) game FIFA Street 2 menggambar 2D dengan depth test menyala seperti game pertama. BELUM DIVERIFIKASI: seluruh
  build (tidak ada SDL/Vulkan di sandbox; hanya match_state.cpp dan camera_widen.cpp lolos `g++ -fsyntax-only`), tampilan menu/HUD di HP.
  Cara cek: gpu_diag.log kolom m= (0 di menu, 1 di pertandingan; hud_diag.log mati), screenshot menu dan HUD di layar lebar. Bila isi menu/HUD terlalu
  sempit/lebar, ubah `hud_aspect` di layout.toml. Bila m= tidak cocok, tahap 9 (status memori game) harus menggantikan deteksi nama file.
  Batasan: m=1 sejak LOADING pertandingan dan tetap 1 di menu jeda (jeda belum terdeteksi). Aspek kamera 3D (camera_widen.cpp) butuh default.xbe FIFA Street 2
  untuk mencari dua float aspek 4:3/16:9 dan alamat-nya; sampai itu terukur, adegan 3D di layar lebih lebar dari bingkai game tampak melebar.

- 2026-12-21 (0.2.8, tombol dan splash dari FIFA Street pertama; BELUM dibuild/diuji): lihat CHANGELOG.md. DUGAAN/BELUM DIVERIFIKASI:
  tata letak match dan menu (terukur dari screenshot game pertama), tulisan skin tombol (Passing/Shooting/Crossing/Show Off dst. milik game pertama),
  latar bg_start.jpg sementara, cek update/notifikasi mati karena defaultGithubRepo kosong. GamebreakerReady() = stub false (alamat belum terukur).
  Aset lama tidak terpakai (bisa dihapus): bg_street.jpg, bg_import.jpg, bg_message.jpg, dlg_access_id.jpg, import_fill.png; skrip tools/street_art.py,
  message_art.py, import_art.py. BugReport.java game pertama masih menulis "NBA Street V3": TIDAK dibawa.

## Perlu diingat untuk tahap berikutnya
- Tahap 0: butuh ISO atau daftar isi disc untuk menetapkan folder data.
- Tahap 3: `default.xbe.enc` baru dari XBE FIFA dan secret XBE_KEY harus dibuat pengguna.
- Tahap 4: semua simbol tangan harus dicari ulang (lihat ROADMAP.md).

- 2026-12-18 (tahap 4, 0.1.1): simbol dicari di default.xbe FIFA Street 2 (tools/xbe_tool.py, objdump). TERUKUR:
  D3D__pDevice = [0x29E968] (124 xref). BeginPush 0x2932F0 (mov ecx,[pDevice]; push 0; call 0x299BC0; Count+1; jmp 0x2937C0),
  EndPush 0x293310 (mov [pDevice],pEnd; ret 4), SetPalette 0x28FE20 ([esi+edi*4+0xF98]), IsBusy 0x28FF40, BeginVisibilityTest 0x28FF70
  (tulis 0x817C8; dipanggil game 0x192E59), EndVisibilityTest 0x290010 (0x817CC; game 0x192E7E), GetVisibilityTestResult 0x28F0A0
  (0x88760828; game 0x192EAE). DSOUND lewat tabel .XTLID (pasangan id, alamat): SetEG id 0xB0067 = 0x285D8F, Pause id 0xB0057 = 0x285E43
  (thunk this -= 0x1C, ret 8; Pause dipanggil di 0x23C90A, 0x23CD33, 0x23CD90). Id Lock 0xB0056, Unlock 0xB007F, Buffer.SetVolume 0xB007C,
  Stream.SetEG 0xB008C, 0xB0090/95/96 TIDAK ada di tabel (sama seperti NBA).
  DUGAAN kuat: D3D_FvfShader = 0x2A1000 (disimpan ke [CDevice+0x794] di 0x29558B dalam fungsi 0x295190; jarak dari BeginPush sama dengan NBA).
  Belum diverifikasi: semuanya belum diuji di HP; cocokkan D3D__pDevice dan simbol lain dengan game.toml hasil build (tahap 3); nama di balik
  CDirectSoundStream_SetVolume/_Pause di XBE ini belum diperiksa.

- 2026-12-18 (XBE terenkripsi dan signing): default.xbe.enc FIFA Street 2 dibuat (AES-256-CBC, pbkdf2 200000; dekripsi terverifikasi SHA-1 9c59ced6...)
  dan ikut dikirim di street2.zip (root; workflow menyalinnya ke ci/). Baris HAPUS untuk default.xbe.enc dibuang dari HAPUS.txt.
  Keystore rilis baru (street2-release.jks, alias street2) dan nilai secret GitHub dikirim terpisah, TIDAK masuk repo.

- 2026-12-18 (tahap 3, 0.1.2): build pertama di GitHub Actions (windows-2022) GAGAL di [3/5] Recompiler: `cmake -S tools` tidak menemukan
  tools/CMakeLists.txt. TERUKUR dari log: cek secret, dekripsi XBE, SHA-1, keystore, setup Java, SDK/NDK/CMake semuanya LOLOS.
  Penyebab: repo main hanya berisi 78 file (perubahan sesi 1-4); sdk/ (kecuali kernel/files.cpp), tools/CMakeLists.txt dan sumber recompiler,
  xbe_tool.py, xdvdfs.py, host_symbols.txt, gradlew, gradle/, app/src/main/assets tidak pernah masuk karena street2.zip hanya memuat file yang berubah.
  Perbaikan: street2.zip penuh = repo NBA 0.1.18 (tanpa .github, ci, default.xbe.enc NBA) ditimpa file Street2, folder Java NBA dihapus.
  Juga: ekstrak.yml gagal exit 11 karena street2.zip lama hanya berisi .github/* (dilewati unzip); build.yml dipasang manual.
  Belum diverifikasi: build penuh (belum dijalankan di mesin ini; tidak ada NDK/Vulkan).

- 2026-12-18 (tahap 3, build kedua, 0.1.2): BUILD BERHASIL (Gradle 7m28s, 51 task). TERUKUR dari log-dan-simbol: recomp.log: title 45410085, entry 0024D8BE
  (header 0x24D8B8 sebelum kunci retail; sama setelah dekode), 16425 fungsi, 930634 instruksi; tidak ada opcode tak terimplementasi yang berbahaya (aam/aas/bound/das/into/outsd
  dan beberapa MMX, tiap satu sampai tiga kali). check_symbols.py: 259 simbol, 116 bernilai 0.
  Cocok dengan pengukuran tahap 4: D3D_pDevice = 0x29E968 dari xbe_symbols SENDIRI (bukan override) sama dengan hasil disassembly tangan;
  DirectSoundCreate/Buffer/DoWork/Play/Stop/SetBufferData/SetFrequency/Release/GetStatus/SetCurrentPosition ditemukan otomatis dengan tanda tangan XDK 5849.
  Catatan: BeginPush, EndPush, SetPalette, visibility test, SetEG, Pause, D3D_FvfShader berasal dari OVERRIDES (ensure_symbols.py), bukan temuan xbe_symbols; D3D_FvfShader tetap DUGAAN kuat.
  MASALAH TERBUKA: WAJIB KOSONG = DirectSoundCreateStream, CDirectSoundStream_Process/_Release/_GetStatus/_Flush bernilai 0 (di NBA ditemukan otomatis).
  Sebab BELUM DIKETAHUI (DUGAAN: FIFA Street 2 tidak memakai DirectSoundStream, atau kodenya beda dari tanda tangan). Perlu default.xbe untuk memeriksa
  (cari pemanggil lewat tabel .XTLID dan string AST/BIG). Dampak jika dipakai game: suara streaming (musik/komentator) bisa diam; baru terlihat di tahap 5/6.
  Belum diverifikasi: APK belum dipasang di HP; tidak ada ISO.

- 2026-12-18 (tahap 0, 0.1.3): daftar isi disc FIFA Street 2 diterima (isi_disc.txt, dari dvdlist.py di Termux). TERUKUR: root disc hanya `default.xbe` (3.293.184 byte,
  sama dengan ukuran XBE yang diukur) dan folder `data/`; 130 entri, total sekitar 2,0 GB. Folder data/: aptanims, audio, database, hud, movies, stadium. Video di data/movies
  berformat .vp6 (11 file; DUGAAN: VP6 milik EA, perlu dekoder di tahap 6; format dalamnya BELUM DIPERIKSA). Audio: .ast (AMBSTRM 230 MB, GBREAK, HUD, MiniHud, REPLAY) dan .big
  (djdat/djhdr per bahasa bo/en/fr/ge/it/rr/sp, pcpadat/pcpahdr, loadloop, tuna); arti sebutan bahasa "bo" dan "rr" BELUM DIKETAHUI.
  Perubahan kode: native/game_files.cpp HasGameData() hanya menerima folder DATA (AUDIO dibuang, tidak ada di root); game_info.cpp dan CLAUDE.md disesuaikan.
  Belum diverifikasi: APK belum dipasang di HP, jadi deteksi folder di HP belum teruji; lima simbol DirectSoundStream bernilai 0 masih terbuka (lihat catatan tahap 3).

- 2026-12-22 (0.2.11, overlay FPS SIMPLE/STREET dari gambar baru; BELUM dibuild/diuji di HP): lihat CHANGELOG.md. DUGAAN: bar di y = 0 bisa
  menutupi sebagian HUD tengah atas game; ukuran diatur lewat faktor `k` di `DrawSimpleOverlay`/`DrawStreetOverlay`.

- 2026-12-22 (0.2.12, ikon aplikasi baru; BELUM dibuild/diuji di HP): lihat CHANGELOG.md.

- 2026-12-22 (0.2.13): overlay FPS diperkecil (belum diuji di HP).
  BELUM DIPERBAIKI: skin bertahan tidak muncul saat tidak memegang bola. TERUKUR dari kode: `PollPossession()` di
  `src/game/possession_log.cpp` kosong (tahap 9), jadi `SetDefending` tidak pernah dipanggil dan MATCH BUTTONS AUTO selalu menyerang.
  Perlu alamat penguasaan bola di XBE FIFA Street 2 (jangan pakai alamat NBA).

- 2026-12-22 (0.2.14, penguasaan bola): TERUKUR (disassembly XBE): pemain terkendali = [[obj+0x964]+0x630]; 0x157500 (state gerak) menyimpannya
  di ebp pada 0x15752A. DUGAAN, belum pasti: +0x374 / +0x37C = pemain lain (lawan/target); +0x7E0 = kontak bola terjadwal, bukan penguasaan.
  Langkah berikut: dari poss_diag.log (bergantian pegang bola ~10 detik dan bertahan ~10 detik) cari field yang berubah mengikuti bola.

- 2026-12-22 (0.2.15, skin bertahan; BELUM dibuild/diuji di HP): deteksi dipindah dari project lama (usercontrolstatemovement 0x156CD0).
  TERUKUR (disassembly XBE 9c59ced6...): bola = [[pemain+0x964]+0x630], pemegang = [bola+0x374], tim = [pemain+0x3cc]; game
  membandingkan tim pemegang dan pemain di 0x156F55..0x156F61; 0x156CD0 dipanggil dari 0x159E35. KOREKSI catatan 0.2.14: nilai
  [[pemain+0x964]+0x630] adalah BOLA (bukan pemain), jadi +0x374 adalah pemegang bola dan poss_diag.log merekam objek bola.
  DUGAAN: kiper pegang bola = state gerak diam >= 800 ms -> menyerang (belum diukur di game ini); tekel panjang bisa berkedip ke
  menyerang. Jeda dan replay belum dideteksi. Cara cek: MATCH BUTTONS = AUTO; HUD LOG menulis `possession: DEFENSE/ATTACK`.

- 2026-12-22 (0.2.16): pengaturan MATCH BUTTONS dibuang dari kode (g_role_mode, MatchRoleName, StepMatchRole, RoleAuto,
  terjemahannya); peran selalu dari pemegang bola. Pilihan AUTO di catatan 0.2.15 tidak ada lagi. touch.cpp belum dikompilasi (tanpa SDL3).
  BELUM dibuild/diuji di HP.

- 2026-12-22 (0.2.17, UNLOCK ALL berpassword; BELUM dibuild/diuji di HP): src/game/unlock_all.cpp diisi dari project lama; TERUKUR
  (disassembly): 0x2E780, 0x2E7F0, 0x2E810, 0x33300, 0x35F65 (elemen 0xC, bendera +8). Password di src/common/menu.cpp
  (kUnlockPassword). DUGAAN: profil yang disimpan game ikut membawa status terbuka, jadi OFF belum tentu mengunci lagi.
  Cara cek: GENERAL > UNLOCK ALL, isi password, buka Select Venue dan pemilihan seragam.

- 2026-12-22 (0.2.18; BELUM dibuild/diuji): laporan pengguna (screenshot Berlin): venue masih LOCKED. Versi terpasang dan status
  UNLOCK ALL pada screenshot BELUM DIKETAHUI. DUGAAN penyebab: ApplyCheats menolak profil di alamat >= 128 MB (memori contiguous
  ada di 0x80000000). Diganti mem::IsCommitted; ditambah hook 0x37DBB (TERUKUR: Select Venue 0x1703B6 -> 0x37DA0, byte [eax+8]).
  Cek: logs/unlock_diag.log (alamat profil, jumlah terkunci, cek_game). File tidak ada = UNLOCK ALL mati atau build lama.

- 2026-12-22 (0.2.8 rilis publik): splash baru, SKIP MOVIES/tombol SKIP dihapus, peringatan Telegram di UNLOCK ALL, rilis otomatis di build.yml.
  BELUM DIBUILD/DIUJI. Perlu: secret RELEASE_TOKEN; build.yml diunggah manual (ekstrak.yml melewati .github); kunci tanda tangan
  harus sama dengan rilis 0.2.7 (belum diverifikasi).
- 2026-12-22 (0.2.9 rilis publik; BELUM dibuild/diuji): default Native + Full Screen, unlock per kategori di tab CHEATS. Cheat 99999 SP: Skill Bills = [[0x327DA8]] (TERUKUR 0x2E790, 0x37D92), belum diuji di HP. Flag bawaan game yang belum dipakai: 0x340FCE (RTS unlocked, fungsi cheat 0x97210), 0x340FCF (SP dianggap 1.000.000).

- 2026-12-22 (0.3.0; BELUM dibuild/diuji): SEMUA CHEAT, kode disimpan (cheat_code_ok), saklar game 0x340FCE (RTS) dan
  0x340FCF (SP 1.000.000). Gamebreaker selalu penuh dan skor lawan 0 BELUM dibuat: alamat meter dan skor belum terukur.

- 2026-12-22 (0.3.1; BELUM dibuild/diuji): susunan tab CHEATS diubah atas permintaan pengguna (screenshot 0.3.0 di HP).

- 2026-12-22 (0.3.2; BELUM dibuild/diuji): kFifaGestures = true, LT disembunyikan di match. DUGAAN: RT = turbo dan kombo geser
  Y (LT+atas, bawah, White+Y, LT+RT+Y) sama di FIFA Street 2. Tanpa tombol turbo, LT saja tidak bisa dikirim dari sentuh.

- 2026-12-22 (0.3.2 fc1, versi tidak dinaikkan atas permintaan pengguna; BELUM dibuild/diuji di HP): crash SIGABRT "indirect call to unknown code at 000AB3B4" (5 laporan 0.3.2:
  Xiaomi 24117RN76O dan SM-N975F). TERUKUR: ecx=0xA0 setelah `add ecx,0xA0`, jadi [this+0x624] = 0. 0xDEADDEAD di bagian trap
  hanyalah pengisi NoteTrap untuk alamat yang tidak bisa dibaca, BUKAN bukti use-after-free. Diubah: `x86_icall` di
  `sdk/runtime/cpu/dispatch.cpp` melewati panggilan itu (dari proyek lama 0.2.7) dan menulis `guard:` ke crash.log (maks 20).
  Akar masalah BELUM ditemukan. Hook GuardObj624A/B proyek lama TIDAK dibawa.
  Ditambah: `src/game/fc_diag.cpp`, 8 hook di `tools/game_hooks.toml`, `ROADMAP_FC.md`.
