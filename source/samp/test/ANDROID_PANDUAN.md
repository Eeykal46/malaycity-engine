# Panduan uji app Android (F5, 27 Dis 2026)

App Android MALAYCITY baru (`com.eeykal46.malaycity`): satu APK untuk telefon 32-bit dan 64-bit, Android 5.0 ke atas. Duduk sebelah app
Android lama, tak ganti dan tak ganggu data dia. Beri user **satu langkah setiap mesej**, tunggu dia jawab. Semua fungsi SA-MP sama
dengan iOS: senarai apa nak dicuba dalam server ada di `UJIAN_AKHIR.md` (pusingan yang sama untuk kedua-dua telefon).

## Pasang

1. Di telefon Android, buka pautan APK (GitHub, perlu log masuk akaun GitHub), muat turun `MALAYCITY-android.apk`.
2. Buka fail tu. Android tanya: benarkan pasang dari pelayar ni → **Settings** → hidupkan → balik → **Install**. Play Protect mungkin tanya:
   **More details** → **Install anyway** (app belum ada dalam Play Store).
3. APK seterusnya terus ditindih atas yang lama. Jangan buang app dulu: buang app = data 2 GB kena muat turun semula.

## Langkah

| # | Buat | Patut nampak |
|---|---|---|
| 1 | Buka app guna WiFi | skrin MALAY CITY yang sama dengan iPhone, muat turun ~2.0 GB (sekali sahaja, tekstur GPU telefon tu sahaja) |
| 2 | Tengah muat turun: tekan Home 20 saat, buka semula | muat turun tak bermula semula dari 0 |
| 3 | Isi nama | papan kekunci tak tutup kotak nama |
| 4 | Gear → SA-MP → taip alamat server → PLAY | skrin muat cip M (wayar merah menyala satu-satu, logo M penuh dari bawah, tak pernah tersangkut lama), kemudian terus ke game, `Connected` dan chat server keluar. Tiada gambar atau bar Rockstar |
| 5 | Pilih kelas, SPAWN, jalan, pusing kamera | gambar penuh skrin, tiada butang di bawah kamera / takuk |
| 6 | Jalan sambil tekan butang lain (dua jari) | kedua-duanya jalan serentak |
| 7 | Sentuh chat, taip ayat, hantar | bar chat nampak masa papan kekunci terbuka |
| 8 | Tekan Back / leret dari tepi | panel yang terbuka ditutup dulu; tiada panel = menu GTA |
| 9 | Home 20 saat, buka semula; kemudian kunci skrin, buka | masih dalam game, bunyi ada, masih dalam server |
| 10 | Main 10 minit | FPS licin, telefon tak terlalu panas |

## Bila ada masalah

Buka app **Files** telefon (atau "Fail Saya") → menu tepi (≡) → **MALAYCITY** → hantar `log.txt` (kalau app dah dibuka semula:
`log_previous.txt`), dan `crash.txt` kalau ada. Dalam app Claude: tekan lampirkan fail → menu tepi → MALAYCITY, terus pilih. Tulis model
telefon dan apa yang dibuat sebelum tu. Setiap bug dibaiki di Android **dan** iOS sekali (arahan user 27 Dis 2026).

## Dah diuji tanpa telefon

`tools/android_screen_check` (workflow **Android screens**): APK sebenar dimainkan dalam emulator, 64-bit di Android 14 dan 32-bit di
Android 11, lawan server open.mp sebenar: muat turun penuh, PLAY, pilih kelas, jalan + chat dua jari, dialog, textdraw, Back, Home,
kunci skrin, app ditutup Android, crash. Emulator tiada GPU telefon sebenar, jadi FPS, rupa tekstur dan bunyi hanya telefon boleh sahkan.
