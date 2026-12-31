# Panduan uji PC, fasa P1 - P5 (31 Dis 2026)

**Dia uji PC sekali sahaja, lepas P7** (keputusan 30 Dis 21:10). Fail ni bahan untuk panduan akhir tu, dan rujukan apa yang dah siap. Belum: `docs/KAJIAN_PC.md` (P6).

Perlu: Windows 10 atau 11 (32-bit atau 64-bit), ruang kosong 3 GB.

## Launcher (P3), satu-satu
1. Muat turun artifact `MALAYCITY-pc-x64` (PC 32-bit: `-x86`; pautan dalam chat), extract. Letak folder `MALAYCITY` di Desktop atau `D:\`, **bukan** dalam Program Files.
2. Buka `malaycity.exe`. Tetingkap launcher keluar terus dengan logo M, kemudian halaman yang sama macam telefon. Dia mula muat turun sendiri (~2 GB). Boleh ditutup: buka semula, dia sambung.
   Windows tulis "Windows protected your PC"? Tekan **More info** > **Run anyway** (app kita belum ada tandatangan). Tulis pasal WebView2? Tekan Yes, pasang dari laman Microsoft, buka semula.
3. Seret bar atas: tetingkap ikut. Butang `-` = kecilkan, `X` = tanya dulu, ESC = balik.
4. Gear > **SA-MP**: alamat server (contoh `127.0.0.1:7777`; kosong = server ujian dicari sendiri). Gear > **Graphics**: Full Screen / Window, Resolution, FPS Limit.
   Gear > **Voice**: pilih mikrofon, tekan **TEST** dan bercakap; bar bergerak, selepas 4 saat kau dengar suara sendiri. Seret Microphone Volume kalau perlahan.
5. Balik ke skrin utama: bilangan pemain server keluar di atas kotak nama. Tulis nama, tekan **PLAY**.

## Dalam game (P3)
6. Skrin loading: cip M bergerak tanpa tersangkut sampai server menjawab.
7. Pilih kelas: klik `<` `>` dan **SPAWN** dengan tetikus.
8. **T** = chat. Taip, **ENTER** = hantar, **ESC** = batal, anak panah atas = ayat lepas, **PAGE UP / DOWN** = baris lama, **CTRL + V** = tampal.
9. **TAB** = senarai pemain. Tahan W semasa ia terbuka: kau masih berjalan. Roda tetikus menatal. Klik dua kali pada nama. TAB atau ESC = tutup. Klik kotak carian, taip nama.
10. Taip `/s10`: enam jenis dialog satu per satu. **ENTER** = butang kiri, **ESC** = butang kanan, anak panah atau klik = pilih baris.
11. **ESC** tanpa apa-apa terbuka = menu jeda GTA, ESC lagi = balik.
12. ALT + TAB keluar masuk. Tutup: **ALT + F4**.

Tanpa server: gear > SA-MP > SA-MP Client **OFF**, kemudian PLAY = cerita GTA biasa. Langkau cutscene = **SPACE**.

## Kekunci SA-MP (P4), satu-satu
Server ujian satu klik; skrip `mc_keys.pwn` dah dimuat di situ.
1. Pilih kelas: tunggu 2 saat, anak panah **kiri / kanan** tukar skin, **SHIFT** = spawn.
2. **T**, `` ` `` atau **F6** buka chat. Taip separuh ayat, tekan ESC, buka semula: ayat tu masih ada.
3. **PAGE UP** tanpa buka chat: baris lama, bar merah keluar di tepi. **PAGE DOWN** sampai habis: bar hilang.
4. **F7** tiga kali: chat tanpa garis tepi, chat dan HUD hilang, balik biasa. **F9** = kill feed hilang / keluar. Tahan **F10** = semua hilang selagi ditahan.
5. **F8**: notis "Screenshot saved". Fail: `MALAYCITY\data\SAMP\screens\sa-mp-000.png`.
6. **F4** (notis keluar), kemudian taip `/s9a` (server bunuh kau): skrin pilih kelas keluar, bukan spawn terus.
7. `/keys menu`: **W / S** atau anak panah gerakkan baris, **SPACE** pilih, **F** atau **ENTER** keluar; tetikus masih memusing kamera. `/keys menu 1`: pemain beku, klik baris dengan tetikus.
8. `/keys td`: klik tulisan yang kau nak, **ESC** = berhenti memilih.
9. `/keys object`: klik kotak di depan, seret garis merah / hijau / biru, tahan **SPACE** untuk pusing kamera, tekan simpan atau **ESC**.
10. **ESC** > peta: klik kanan di mana-mana = penanda merah, klik kanan lagi = hilang. Server terima `OnPlayerClickMap`.
11. Voice: tahan **B** (atau kekunci lain yang server daftar) dan bercakap: pulau tulis "Talking".
12. **F1**: senarai semua kekunci. F1 sekali lagi, ENTER, ESC atau OK menutupnya.
13. Tahan **F5**: graf FPS, ping dan kelajuan internet di kiri, radar dan chat hilang. Lepas: semua balik.
14. **ALT + TAB** sambil menekan W: pemain berhenti, chat yang terbuka ditutup. Tekan **X** di tetingkap: chat server tulis kau "left the server" terus.

## Tetapan dan tetingkap (P5), satu-satu
1. Launcher: gear > **Controls**. Tekan kotak **Forward**, tekan **E**: kotak tulis E. Tekan kotak **Fire**, klik butang tengah tetikus: Look Back jadi butang kiri (bertukar tempat). ESC = batal.
2. **PLAY**. E = jalan ke depan, W tak buat apa-apa. Tekan **F1**: senarai tulis kekunci yang baru.
3. Launcher semula: hidupkan **Steer With Mouse**, masuk game, naik kereta: tahan gas, gerakkan tetikus ke kanan = kereta ke kanan. Naik helikopter: **Fly With Mouse** ON = tetikus memandu,
   klik kanan ditahan = pusing kamera.
4. Gear > **Graphics** > **Anti-Aliasing**: Off, kemudian 4x. Tengok tepi bangunan dan tiang jauh: 4x lebih licin. Pagar dan daun memang tak berubah.
5. **Draw Distance** dan **Mouse Sensitivity**: tukar dalam launcher, masuk game. Tukar pula dalam menu jeda GTA, keluar game: launcher ikut.
6. Dalam game tekan **ALT + ENTER**: seluruh skrin. Sekali lagi: tetingkap saiz tadi. Dalam kereta pun kau tak turun.
7. Tekan **TAB** (penunjuk tetikus keluar), tarik bucu tetingkap besar dan kecil: game ikut, radar bulat, chat tak bertindih. Paling kecil 800 x 450.
8. Tutup game, buka semula: tetingkap sama saiz macam tadi.
9. Monitor 120 Hz atau lebih: gear > Graphics > **FPS Limit 120**. Helikopter mesti ambil masa yang sama untuk naik (lebih kurang 2 saat) pada 60 dan 120, bot sama laju.

## Betul kalau
- Radar atas kiri macam telefon, chat di sebelah kanannya, HUD atas kanan; tak bertindih pada mana-mana saiz.
- Gambar menu dan dunia keluar, tak hitam, warna macam di telefon. Bunyi ada: menu, kereta, senjata, radio.
- Jalan licin (nombor FPS dalam `data\log.txt`, baris `status:`).
- Bila chat atau dialog terbuka, huruf yang ditaip tak menggerakkan pemain. Bila ditutup, W A S D terus hidup.

## Uji kekunci (P2), dibuat sekali dalam ujian akhir P7
Perlu server ujian satu klik (`tools/test_server`). Skrip PAWN: `source/samp/test/mc_keys.pwn`, dah dimuat dalam server tu.
1. Taip `/keys`. Tekan apa-apa kekunci, tahan, lepas: chat tulis nama kekunci SA-MP, kekunci PC, dan berapa lama kau tahan. Masa tu mesti sama dengan tangan kau.
2. `/keys field` = padang terbang, tangan kosong. Cuba W A S D, SPACE lari, SHIFT lompat, ALT jalan perlahan, C tunduk, klik tengah toleh belakang.
3. `/keys gun 24`, tahan klik kanan: kamera ke bahu, klik kiri tembak, lepas = senjata turun. `/keys gun 34`: teropong, roda tetikus zum.
4. `/keys car 411`: F naik, W S A D, SPACE brek tangan, H hon, Q / E toleh, V kamera, F turun. Cuba lagi dengan G = penumpang.
5. `/keys drive 522` motor (anak panah bawah = angkat tayar), `596` polis (ketuk H = siren), `530` forklift (numpad 8 / 2), `497` helikopter, `513` kapal terbang
   (2 = asap), `520` Hydra (2 = roda, numpad 8 / 2 = muncung).
6. Gamepad kalau ada: cucuk, tekan apa-apa butang. Anak panah kanan = Y, kiri = N, bawah = H, atas = G, R3 = 2.
7. Tekan SHIFT lima kali laju-laju: Windows tak patut keluarkan tetingkap "Sticky Keys".

## Kalau ada masalah, hantar
Dari folder `MALAYCITY\data`: `log.txt`, dan `crash.txt` kalau ada. Tulis apa kau buat sebelum tu, dan jenis PC (GPU). Game tersekat? Tunggu 20 saat dulu sebelum
tutup: log akan tulis tempat dia tersekat (`*** FROZEN`).

## Yang dah diuji tanpa PC dia
Windows 11 di mesin GitHub (tiada GPU, dilukis CPU): `tools/pc/drive.py`, workflow "PC screens". Wine di Linux. Butiran `platform/pc/README.md`.
