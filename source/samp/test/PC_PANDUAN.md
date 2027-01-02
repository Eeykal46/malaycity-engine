# Ujian PC: satu kali, semua fasa (P1 - P7)

Keputusan dia 30 Dis 2026 21:10: "aku nak test semua fasa dah siap baru aku test". Ini ujian tu. Beri **satu langkah setiap mesej**, tunggu dia jawab.
Yang mesin boleh buktikan dah dibuktikan di Windows sebenar (senarai di bawah); di sini hanya yang perlu PC, telinga dan tangan orang. Lebih kurang satu jam.

Perlu: Windows 10 atau 11, ruang kosong 3 GB, internet.

## A. Muat naik ke hosting (sekali sahaja, 10 minit)

| # | Buat | Betul kalau |
|---|---|---|
| 1 | Muat turun artifact `MALAYCITY-pc-hosting` (pautan dalam chat, 33 MB), klik kanan > Extract All | Ada folder `pc_app` dan fail `MALAYCITY_Setup.exe` |
| 2 | Hosting > File Manager > folder yang ada folder `mobile` > muat naik folder `pc_app` di situ (zip dulu, muat naik, Extract di hosting lebih cepat) | `pc_app` duduk **sebelah** `mobile`, bukan di dalamnya |
| 3 | Buka `https://malaycity.com/pc_app/version.json` dalam Chrome | Keluar tulisan yang bermula `{"build":` |

`MALAYCITY_Setup.exe` disimpan: itulah fail yang diberi kepada pemain (butang Download laman web). Ia tak perlu ditukar bila app ada versi baru.

## B. Pasang (5 minit)

| # | Buat | Betul kalau |
|---|---|---|
| 4 | Klik dua kali `MALAYCITY_Setup.exe`. Windows tulis "Windows protected your PC"? **More info** > **Run anyway** (kita belum beli sijil) | Kad MALAYCITY keluar |
| 5 | Tekan **INSTALL**, tunggu, tekan **PLAY** | Launcher terbuka dan mula muat turun data game sendiri (2 GB). Boleh ditutup: buka semula, ia sambung |

## C. Server ujian di PC yang sama (25 minit)

Buka server ujian satu klik (`START.bat`, zip baru dalam chat). Launcher: gear > SA-MP > Server Address **kosong** = server tu dijumpai sendiri.

| # | Buat | Betul kalau |
|---|---|---|
| 6 | Tulis nama, **PLAY**, pilih kelas dengan anak panah kiri / kanan, **SHIFT** = spawn | Kau berdiri di Grove Street, chat server keluar |
| 7 | **Bunyi**: dengar bandar, jalan, tumbuk. Taip `/keys gun 24`, tembak | Ada bunyi, tak pecah, tak lambat |
| 8 | Taip `/keys drive 411`. W, H hon, roda tetikus = radio | Bunyi enjin ikut laju, radio main |
| 9 | Tahan **F5** sambil memandu laju di bandar | FPS 60 (atau had yang kau pilih), graf rata. Tulis nombor yang paling rendah |
| 10 | **Rasa tetikus**: `/keys gun 31`, tahan klik kanan, bidik kiri kanan | Ikut tangan, tak tersangkut. Laju atau perlahan: gear > Controls > Mouse Sensitivity |
| 11 | Launcher: gear > **Voice**, pilih mikrofon, **TEST**, bercakap 4 saat | Bar bergerak, kau dengar suara sendiri |
| 12 | **ALT + ENTER** dua kali, **ALT + TAB** keluar masuk, tarik bucu tetingkap | Seluruh skrin dan tetingkap bertukar tanpa tersangkut |
| 13 | Laptop: tutup skrin 1 minit, buka. PC: Start > Sleep, bangunkan | Game sambung semula sendiri ke server |

## D. Server awam besar (30 minit)

| # | Buat | Betul kalau |
|---|---|---|
| 14 | gear > SA-MP > Server Address: alamat server yang ramai (senarai: open.mp/servers), PLAY | Masuk, dialog daftar / log masuk boleh ditaip |
| 15 | Main macam biasa: jalan, kereta, penumpang (**G**), tembak orang, mati, menu, TextDraw | Sama macam SA-MP asal. Benda pelik: tekan **F8** (gambar), tulis apa kau buat |
| 16 | Terus main sampai 30 minit | Tiada crash, FPS tak jatuh perlahan-lahan |

## E. Kalau ada (setiap satu 2 minit)
- **Gamepad**: cucuk, tekan apa-apa butang, jalan dan memandu.
- **PC kedua, PC lama, Windows 10, laptop skala 125% / 150%**: ulang 4 - 9 sahaja.
- **Telefon + PC**: dua-dua masuk server ujian (alamat dalam tingkap hitam). Telefon taip `/voicetest`: telefon mendengar, PC menahan **B** ikut mesej dalam chat.

## Kalau ada masalah, hantar
Tekan **Windows + R**, tampal `%LOCALAPPDATA%\Programs\MALAYCITY\data`, Enter. Hantar `log.txt`, dan `crash.txt` kalau ada. Tulis apa kau buat sebelum tu.
Game tersekat? Tunggu 20 saat sebelum tutup: log akan tulis tempat ia tersekat (`*** FROZEN`). Gambar F8: folder `SAMP\screens` di situ juga.

Lepas dia kata OK: `siap` jadi `diuji` dalam lajur PC `docs/SENARAI_SAMP.md`, tick F6 dalam `docs/PELAN_FASA.md`.

## Yang dah dibuktikan tanpa dia
Di Windows 11 sebenar (mesin GitHub, game penuh, kekunci dan tetikus sebenar, server open.mp di mesin yang sama):
- **Semua 46 ujian SA-MP S3 - S20** dengan skrip PAWN yang sama macam telefon, dan S1 + S2: server dimulakan semula, sambung semula sendiri selepas talian putus, kelas yang ditolak server.
- **Dua game serentak**: nampak satu sama lain, chat, satu memandu dan satu penumpang, angkat tangan, tumbuk, tembak, mati.
- **Voice** dengan dua game: kiri, kanan, jauh, dekat, 12 langkah.
- **Main lama**: 24 tempat di seluruh San Andreas, dua pusingan. Memori berhenti naik selepas pusingan pertama (1.27 GB ke 1.28 GB), tiada crash.
- Kekunci F1 - F10, chat, menu server, TextDraw dan edit objek dengan tetikus, ALT + TAB, tutup tetingkap; warna dan tekstur objek; skala Windows; pemasang.
- Run: 1 Jan 53108924206 (381 lulus, 25 gagal), 53120914496 (210 lulus, 10 gagal), 2 Jan 53231788830 dengan app yang dia terima (127 lulus, 1 gagal). Setiap yang gagal dibaiki dan lulus dalam run selepasnya;
  yang akhir = tumbukan bot ujian tak sampai pada 25 FPS (ujiannya dibetulkan).

Mesin itu tiada kad grafik: game hanya 10 sampai 35 FPS di sana. FPS sebenar, kad bunyi, Windows 10 dan tangan orang = ujian di atas.

---

# Rujukan: setiap kekunci dan tetapan

Bukan sebahagian ujian di atas. Untuk semak satu benda khusus, atau bila sesuatu dalam ujian tu tak jadi.

## Launcher (P3), satu-satu
1. Tanpa pemasang: artifact `MALAYCITY-pc-x64` (PC 32-bit: `-x86`), extract, letak folder `MALAYCITY` di Desktop atau `D:\`, **bukan** dalam Program Files.
2. Buka `malaycity.exe`. Tetingkap launcher keluar terus dengan logo M, kemudian halaman yang sama macam telefon. Dia mula muat turun sendiri (~2 GB). Boleh ditutup: buka semula, dia sambung.
   Tulis pasal WebView2? Tekan Yes, pasang dari laman Microsoft, buka semula (pemasang membuat ini sendiri).
3. Seret bar atas: tetingkap ikut. Butang `-` = kecilkan, `X` = tanya dulu, ESC = balik.
4. Gear > **SA-MP**: alamat server (contoh `127.0.0.1:7777`; kosong = server ujian dicari sendiri). Gear > **Graphics**: Full Screen / Window, Resolution, FPS Limit.
   Gear > **Voice**: pilih mikrofon, tekan **TEST** dan bercakap; bar bergerak, selepas 4 saat kau dengar suara sendiri. Seret Microphone Volume kalau perlahan.
5. Balik ke skrin utama: bilangan pemain server keluar di atas kotak nama. Tulis nama, tekan **PLAY**.

## Dalam game (P3)
6. Skrin loading: cip M bergerak tanpa tersangkut sampai server menjawab.
7. Pilih kelas: klik `<` `>` dan **SPAWN** dengan tetikus.
8. **T** = chat. Taip, **ENTER** = hantar, **ESC** = batal, anak panah atas = ayat lepas, **PAGE UP / DOWN** = baris lama, **CTRL + V** = tampal.
9. **TAB** = senarai pemain. Tahan W semasa ia terbuka: kau masih berjalan. Roda tetikus menatal. Klik dua kali pada nama. TAB atau ESC = tutup. Klik kotak carian, taip nama.
10. Taip `/s10`: enam jenis dialog satu per satu. **ENTER** = butang kiri, **ESC** = butang kanan, anak panah atau klik = tanda baris, **klik dua kali** = butang kiri.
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

## Kekunci kawalan (P2)
Perlu server ujian satu klik (`tools/test_server`). Skrip PAWN: `source/samp/test/mc_keys.pwn`, dah dimuat dalam server tu.
1. Taip `/keys`. Tekan apa-apa kekunci, tahan, lepas: chat tulis nama kekunci SA-MP, kekunci PC, dan berapa lama kau tahan. Masa tu mesti sama dengan tangan kau.
2. `/keys field` = padang terbang, tangan kosong. Cuba W A S D, SPACE lari, SHIFT lompat, ALT jalan perlahan, C tunduk, klik tengah toleh belakang.
3. `/keys gun 24`, tahan klik kanan: kamera ke bahu, klik kiri tembak, lepas = senjata turun. `/keys gun 34`: teropong, roda tetikus zum.
4. `/keys car 411`: F naik, W S A D, SPACE brek tangan, H hon, Q / E toleh, V kamera, F turun. Cuba lagi dengan G = penumpang.
5. `/keys drive 522` motor (anak panah bawah = angkat tayar), `596` polis (ketuk H = siren), `530` forklift (numpad 8 / 2), `497` helikopter, `513` kapal terbang
   (2 = asap), `520` Hydra (2 = roda, numpad 8 / 2 = muncung).
6. Gamepad kalau ada: cucuk, tekan apa-apa butang. Anak panah kanan = Y, kiri = N, bawah = H, atas = G, R3 = 2.
7. Tekan SHIFT lima kali laju-laju: Windows tak patut keluarkan tetingkap "Sticky Keys".
