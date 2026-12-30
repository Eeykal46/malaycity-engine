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
5. Jalan: **W A S D**, tetikus = kamera, **SHIFT** lari, **SPACE** lompat, klik kiri tumbuk, **TAB** naik kereta, **ESC** menu.
6. Tutup: **ALT + F4**.

Nak dalam tetingkap: buka `malaycity.ini` dengan Notepad, tulis `window=1280x720`, simpan, buka game semula.

## Betul kalau
- Gambar menu dan dunia keluar, tak hitam, warna macam di telefon.
- Bunyi ada: menu, kereta, senjata, radio.
- Jalan licin (nombor FPS dalam `data\log.txt`, baris `status:`).
- ALT + TAB keluar masuk game tak rosak.

## Belum ada (bukan bug)
- Gambar loading, launcher, chat, dialog, butang spawn. Kekunci macam GTA PC (F naik kereta) = P2.
- Tetingkap tak boleh ditarik besar kecil.

## Kalau ada masalah, hantar
Dari folder `MALAYCITY\data`: `log.txt`, dan `crash.txt` kalau ada. Tulis apa kau buat sebelum tu, dan jenis PC (GPU). Game tersekat? Tunggu 20 saat dulu sebelum
tutup: log akan tulis tempat dia tersekat (`*** FROZEN`).

## Yang dah diuji tanpa PC dia
Windows 11 di mesin GitHub (tiada GPU, dilukis CPU): `tools/pc/drive.py`, workflow "PC screens". Wine di Linux. Butiran `platform/pc/README.md`.
