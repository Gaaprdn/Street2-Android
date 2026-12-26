# Roadmap FPS: 30 (tanpa lambat), 60, 90 dan 120 (frame generation)

Tanda: [ ] belum, [~] selesai di kode tapi belum diuji, [x] dikonfirmasi.

## Keadaan sekarang (dari source 0.3.5, belum diukur di HP)
- fps_cap dipaksa 60 (native/main.cpp, setelah baca pengaturan). Menu sudah punya 30, 45, 60, 90, 120.
- Vblank tiruan (src/d3d/d3d8.cpp): satu per frame yang tampil bila BeatLive, selain itu 60 Hz.
- Dari kode (belum diukur): di cap 30 vblank tetap 60 Hz, jadi cara (a) tahap 1 sudah berlaku.
- DUGAAN: kecepatan game ikut jumlah frame/vblank, jadi di bawah 60 fps game melambat.

## Tahap 0: ukur
- [ ] PERFORMANCE LOG di pertandingan: fps, waktu CPU judul, render, GPU, suhu (5 menit).
- [~] Ukur kecepatan game: jam pertandingan dibanding stopwatch di 60 dan 30. (0.3.6: pilihan 30 (UJI) dan log `perf: speed`)
Selesai bila: tahu penghambatnya (CPU atau GPU) dan apakah 30 memang lambat.

## Tahap 1: 30 fps tanpa lambat
- [ ] Temukan sumber delta waktu game (mulai dari teks DeltaTime 0x2B53CC dirujuk di 0x4A093,
      FrameRate di 0xF46F6, _framerate di 0x176811; belum diperiksa).
- [ ] Pilih cara: (a) 2 vblank per frame tampil, game tetap menghitung 60; atau (b) delta game = 1/30.
- [~] Buka kunci 30 di menu. (0.3.6: baru sebagai mode uji)
Selesai bila: jam, gerak, animasi, video dan suara sama cepat dengan 60. Fisika dan input wajar.

## Tahap 2: 60 fps stabil
- [ ] Atasi penyebab spike dari log (kompilasi shader, muat tekstur, ETC2, GPU).
- [ ] Penghemat opsional dari GRAFIS_MATCH.md (penonton, bloom, bayangan).
Selesai bila: 10 menit pertandingan tetap mendekati 60 tanpa panas berlebih.

## Tahap 3: 90 fps (45 asli x2)
Syarat: tahap 1 dan 2.
- [ ] Kecepatan game benar di 45.
- [ ] Prototipe interpolasi di native/vulkan.cpp (dua frame, perkiraan gerak; game tidak memberi motion vector).
- [ ] HUD dan teks tidak ikut diinterpolasi; matikan saat pindah kamera, replay potong, video, menu.
- [ ] Atur jadwal tampil agar jarak antar frame rata.
Selesai bila: di layar 90 Hz terasa mulus, bayangan ganda dan tambahan lag bisa diterima.

## Tahap 4: 120 fps (60 asli x2)
Syarat: tahap 3, layar 120 Hz, sisa waktu GPU cukup untuk interpolasi.
- [ ] Pakai jalur yang sama dengan basis 60.
- [ ] Turun otomatis bila panas atau basis tidak tercapai.
Pixel 7a maksimal 90 Hz, jadi 120 harus diuji di HP lain.

## Catatan
- Frame generation menambah kelancaran gambar, bukan respons tombol, dan menambah sedikit lag.
- Pilihan 90/120 hanya ditampilkan bila layar mendukung.
