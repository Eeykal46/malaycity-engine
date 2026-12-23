# Data game di iPhone (MALAYCITY iOS)

**Cara lama (salin fail sendiri ke `gamedata`, extract OBB, assets.zip) TIDAK DIPAKAI LAGI.** Arahan user 8 Dis 2026
(malam): sama macam app Android, data datang dari launcher.

## Sekarang
- **Launcher** (dibuka setiap kali app dibuka) semak `malaycity.com/mobile/manifest.json` dan muat turun fail lepas ke
  **Files > On My iPhone > MALAYCITY** (`Documents/` app): `texdb/`, `models/`, `anim/`, `audio/`, `data/`, `fonts/`,
  `Text/`, `SAMP/`, `stream.ini`, `Adjustable.cfg`. Tekstur **PVR sahaja** (varian DXT/ETC Android tak dimuat turun).
  Muat turun boleh sambung semula; skrin tak auto-kunci semasa muat turun.
- **Fail APK GTA** (Fonts, Text, Textures, data, audio, scache*, `assetfile.txt`) ada dalam app sendiri: CI ambil
  masa build dari repo awam `kuzia15/samp-mobile` (GTA-2.10), tak masuk repo ni.
- **Simpanan permainan dan tetapan GTA** (`GTASAsf*.b`, `gta_sa.set`, `Adjustable.cfg`): terus dalam folder MALAYCITY,
  macam folder `files/` Android.
- **Log:** `MALAYCITY/log.txt` (run ni), `log_previous.txt` ... `log_previous_5.txt` (lima run lepas), `crash.txt`, `files.txt` (semua fail data
  yang enjin jumpa).
  Hantar sebagai **fail** (lampiran), bukan screenshot.

## Nota
- Jangan ubah, pindah atau namakan semula fail dalam folder MALAYCITY. Kalau ada fail rosak: launcher > tetapan >
  **Semak & baiki fail**.
- Folder `gamedata/` dan `save/` (cara lama) diabaikan oleh app. `gamedata/` boleh dipadam untuk jimat ruang.
- Repo `malaycity-engine` tak simpan data game (hak cipta Rockstar).
