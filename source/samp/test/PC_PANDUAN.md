# Panduan uji PC, fasa P1 (30 Dis 2026)

P1 = `malaycity.exe` buka GTA di Windows dari source yang sama dengan Android dan iPhone, sampai boleh jalan di peta. **Tanpa server dulu**: launcher
dan UI = P3, SA-MP cara PC = P4.

Perlu: Windows 10 atau 11 (32-bit atau 64-bit), ruang kosong 3 GB.

## Langkah (satu-satu)
1. Muat turun artifact `MALAYCITY-pc` (pautan dalam chat), extract. Letak folder `MALAYCITY` di Desktop atau `D:\`, **bukan** dalam Program Files.
2. Buka `download.bat`. Tunggu sampai tulis `The game data is complete.` (~2 GB). Kalau tertutup atau internet putus: buka semula, dia sambung.
   Windows tulis "Windows protected your PC"? Tekan **More info** > **Run anyway** (app kita belum ada tandatangan).
3. Buka `malaycity.exe`. Skrin penuh, menu GTA keluar. Klik **Start Game** dengan tetikus.
4. Cutscene: tekan **SPACE** sampai habis. (Sebelum tu skrin gelap sekejap = loading, belum ada gambar di PC.)
5. Kekunci macam GTA PC: **W A S D** jalan, tetikus = kamera, **SPACE** lari, **SHIFT** lompat, **F** naik kereta, **tahan klik kanan** bidik, klik kiri tembak,
   **V** tukar kamera, **ESC** menu. Senarai penuh: `source/controls/README.md`.
6. Tutup: **ALT + F4**.

Nak dalam tetingkap: buka `malaycity.ini` dengan Notepad, tulis `window=1280x720`, simpan, buka game semula.

## Betul kalau
- Gambar menu dan dunia keluar, tak hitam, warna macam di telefon.
- Bunyi ada: menu, kereta, senjata, radio.
- Jalan licin (nombor FPS dalam `data\log.txt`, baris `status:`).
- ALT + TAB keluar masuk game tak rosak.

## Belum ada (bukan bug)
- Gambar loading, launcher, chat, dialog, butang spawn.
- Tetingkap tak boleh ditarik besar kecil.

## Uji kekunci (P2), dibuat sekali dalam ujian akhir P7
Perlu chat (P4) dan server ujian satu klik (`tools/test_server`). Skrip PAWN: `source/samp/test/mc_keys.pwn`, dah dimuat dalam server tu.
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
