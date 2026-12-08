# Panduan: letak data game dalam iPhone (MALAYCITY iOS)

Keputusan 8 Dis 2026: **tiada OBB, tiada muat turun.** App cuma baca fail lepas dalam
**Files > On My iPhone > MALAYCITY > gamedata**. Semua langkah di bawah dibuat di iPhone sahaja.

Repo `malaycity-engine` tak simpan data game (hak cipta Rockstar). Data datang dari salinan pemain sendiri.

## Susunan akhir

```
gamedata/
  assets/   fail GTA dari APK: assetfile.txt, scache*.txt, Fonts/, Text/, Textures/, audio/, data/,
            images/, json/, social club/, socialclub/, xml/
  main/     isi main OBB (main.8.com.rockstargames.gtasa.obb) yang dah diextract
  patch/    isi patch OBB (patch.8.com.rockstargames.gtasa.obb) yang dah diextract
```

- Folder `main` dan `patch` **diasingkan, jangan digabung.** Dalam game asal, kalau fail sama ada dalam kedua-dua OBB,
  versi **main** yang dipakai (`LIBZipFile.cpp` cari ikut susunan arkib, main didaftar dulu dalam `FileMgr.cpp`).
  App cari ikut susunan yang sama: `assets` → `main` → `patch`.
- App Files tak gabung folder: kalau folder sama nama ditampal dan dipilih **Replace**, folder lama diganti terus.
- Nama folder asal hasil extract (`main.8.com.rockstargames.gtasa`, `patch.8.com.rockstargames.gtasa`) pun diterima.
- Huruf besar/kecil nama fail tak penting.
- Fail `.obb` atau `.zip` yang tertinggal dalam `gamedata` tak dibuka. Padam untuk jimat ruang.

## A. Fail APK (dari repo projek MALAYCITY_FULL)

Sumber: `mobile/app/src/main/assets` dalam repo private `Eeykal46/MALAYCITY_FULL` (baca sahaja). Ambil fail GTA
sahaja: semua yang tersenarai dalam `assetfile.txt` dalam folder tu (122 fail, ±17 MB).
Bukan GTA (buang): folder `cef`, `launcher`, `mcui`, dan fail `settings.ini`.
`Textures/fonts/JapaneseFont.png` tiada dalam repo (cuma perlu untuk bahasa Jepun).

**Cara cepat (8 Dis 2026):** Claude sediakan `assets.zip` (7.1 MB) dalam chat: 122 fail yang tersenarai dalam
`assetfile.txt`, saiz disemak sama dengan repo, fail terus di akar zip. Simpan ke Files, tekan sekali (jadi folder
`assets`), pindah folder tu ke `gamedata`. Zip ni **tak** disimpan dalam repo ni.

Cara manual:

1. Safari (log masuk GitHub): buka `https://github.com/Eeykal46/MALAYCITY_FULL`, tekan butang **Code**, pilih
   **Download ZIP** (±84 MB). Kalau butang tak nampak: **aA** > **Request Desktop Website**.
2. Files > **Downloads**: tekan `MALAYCITY_FULL-main.zip` sekali. Folder `MALAYCITY_FULL-main` keluar.
3. Buka `MALAYCITY_FULL-main` > `mobile` > `app` > `src` > `main`. Tekan lama folder **assets** > **Copy**.
4. Files > On My iPhone > MALAYCITY > **gamedata**: tekan lama ruang kosong > **Paste**.
5. Buka `gamedata/assets`, padam folder `cef`, `launcher`, `mcui` dan fail `settings.ini`.
6. Padam `MALAYCITY_FULL-main.zip` dan folder `MALAYCITY_FULL-main` dalam Downloads.

## B. Main OBB

Perlu ruang kosong ±2 GB masa extract.

1. Dalam `gamedata`, tekan lama `main.8.com.rockstargames.gtasa.obb` > **Rename**. Tukar hujung `.obb` jadi `.zip`,
   tekan **Done**, pilih **Use ".zip"**.
2. Tekan fail `.zip` tu sekali. Files extract jadi folder baru.
3. Buka folder baru tu: patut terus nampak folder macam `texdb`, `audio`, `data`, `models`. Kalau ada satu folder lagi
   di dalam, beritahu dulu sebelum sambung.
4. Tekan lama folder baru > **Rename** > `main`.
5. Padam fail `main.8...zip` (data dah ada dalam folder `main`).

## C. Patch OBB

Sama macam B, dengan `patch.8.com.rockstargames.gtasa.obb`, dan folder akhir dinamakan `patch`.
**Jangan** tampal isi patch ke dalam `main`.

## D. Semak

Buka app. Kalau data tak lengkap, mesej keluar dan sebut bahagian mana yang tiada:
- "The game files from the APK are missing": `gamedata/assets/assetfile.txt` tiada.
- "The extracted OBB data is missing": `texdb/menu/menu.pvr.dat` tiada dalam `main`, `patch` atau akar `gamedata`.

## E. Log (Files > On My iPhone > MALAYCITY)

- `log.txt`: run sekarang. Setiap baris ada masa (saat sejak app dibuka) dan nama thread. Isi:
  bilangan + saiz data setiap tempat (apk, main, patch, akar), amaran folder salinan "Keep Both" (`data 2`), fail sama
  nama dan yang mana dipakai, setiap fail yang game buka dan dari mana (atau `TIADA`), maklumat GL dan format tekstur,
  frame pertama, setiap 5 saat FPS + memori + sentuhan + ralat GL, thread, gamepad, kitar hayat, dan crash.
- `log_sebelum.txt`: log run sebelum ni (crash tak hilang bila app dibuka semula).
- `fail.txt`: senarai penuh fail data yang app jumpa (jenis, sumber, saiz, laluan).

Hantar fail-fail ni sebagai **lampiran** dalam chat (butang + > fail), bukan screenshot.
