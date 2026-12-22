# Roadmap: akar force close 0xAB3B4

Tanda: [ ] belum, [~] selesai di kode tapi belum diuji, [x] dikonfirmasi.

TERUKUR: `[this+0x624]` = 0 saat `sub_000AB370` (vtable 0x2C1260, konstruktor 0xAA7C0). Alamat obj di 5 laporan: 862DA880.
BELUM DIKETAHUI: kenapa 0. Pengaman di `dispatch.cpp` hanya melewati panggilan.

- [~] Tahap 1: pasang `fc_diag.log`.
      Selesai bila: build berhasil dan file muncul berisi baris `ctor-kosong` dan `pakai-AB370`.
- [ ] Tahap 2: kumpulkan log. Minimal 2 laporan dengan `v624=00000000` di `pakai-AB370`, plus 1 dari HP yang tidak bermasalah
      sebagai pembanding. Catat apa yang dilakukan pemain sebelumnya.
- [ ] Tahap 3: baca riwayat obj yang sama, lalu pilih cabang:
      a. hanya `ctor-kosong`, tidak pernah `isi-*`: cari kenapa jalur pengisian dilewati, atau pengisinya belum di-hook
         (kandidat lain: 0x1687AC, 0x16BCA5, 0x59AE6).
      b. ada `isi-*` dengan baru=0: pembuat objek (0xF2490) gagal; telusuri alasannya.
      c. ada `hapus-*` sebelum `pakai-AB370`: urutan hidup salah; pemanggilnya ada di `stack:`.
      d. diisi bukan nol, tidak dihapus, tetapi terbaca 0: ditimpa tulisan lain; pasang pemantau nilai per frame.
- [ ] Tahap 4: bandingkan dengan HP yang sehat. Bila urutannya beda, periksa thread/pewaktuan di runtime, lalu hook port
      (unlock/poss) satu per satu.
- [~] Tahap 5: perbaiki akarnya. 0.3.3: muat langsung (hook 0xF24A2), belum diuji di HP.
      Selesai bila: beberapa pertandingan tanpa baris `guard:` di crash.log pada HP yang tadinya crash.
- [ ] Tahap 6: cabut hook fc_diag dan, bila terbukti aman, pengaman di `dispatch.cpp`.
