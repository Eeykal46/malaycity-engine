# M4 Voice chat (28 Dis 2026)

Pemain bercakap dan dengar satu sama lain, macam SampVoice di PC. App guna **protokol SampVoice biasa**, jadi server cuma perlu plugin SampVoice
yang rasmi (3.1 atau SampVoice Plus), tanpa ubah apa-apa. Server tanpa plugin tu: tiada apa berlaku.

| Bahagian | Keadaan |
|---|---|
| **M4a: dengar orang lain** | siap untuk Android 32 + 64-bit dan iPhone, diuji dengan bot; **tunggu uji telefon** |
| M4b: mikrofon + butang TALK | belum. Telefon sekarang dengar sahaja (server nampak "microphone no") |
| M4c: tetapan voice, sekat pemain, ikon atas kepala, radio perlahan bila orang bercakap | belum |
| M4d: kesan suara (echo, radio, robot ...) | belum: suara tetap kedengaran, tanpa kesan |

Bila ada orang bercakap, pulau atas skrin tunjuk gelombang + nama + ID + nama saluran (contoh `AHMAD_ZAKI ID 7 NEAR`).

## Uji di telefon (perlu seorang yang bercakap dari PC)

1. **Server ujian**: letak `mc_voice.amx` (artifact "amx" workflow PAWN) dalam `gamemodes/`. `server.cfg`: `gamemode0 mc_voice 1` dan
   `plugins sampvoice` (Windows) atau `plugins sampvoice.so` (Linux). Hidupkan. Konsol mesti tulis `[VOICE] ready, stream for everyone made`.
2. **PC**: GTA SA + SA-MP 0.3.7 + SampVoice (pemasang client yang sama dengan plugin server). Masuk server. Chat: `microphone yes`.
3. **Telefon**: buka app, isi alamat server, PLAY, masuk. Chat: `SampVoice yes, microphone no`.
4. Di telefon taip **`/voicetest`**. Setiap 8 saat satu langkah; chat beritahu orang PC bila nak tekan **B** (atau **Z**) dan bercakap:

| Langkah | Telefon patut dengar |
|---|---|
| 1 | kuat, tengah |
| 2 | dari **kiri** (guna fon telinga) |
| 3 | dari **kanan** |
| 4 | perlahan (30 m) |
| 5 | **senyap** (100 m) |
| 6 | kuat, tengah (tekan **Z** = semua orang) |
| 7 | dari kereta di kiri |
| 8 | dari boombox di kanan |
| 9 | bergerak kiri ke kanan |
| 10 | **senyap** (dibisukan server) |
| 11 | plugin Plus: perlahan 40%. Plugin 3.1: sama kuat dengan langkah 1 (pepijat plugin 3.1, bukan app) |
| 12 | **senyap** (dunia maya lain) |

Cuba juga: tekan Home masa dia bercakap, balik ke app (suara mesti sambung terus); buka menu GTA (suara mesti terus ada); masuk kereta. `/voicestop` = henti.

Selain server ujian, mana-mana server awam yang ada SampVoice pun boleh.

## Kalau tak bunyi: baca `log.txt`

Baris mula `[SAMP] voice:`. Cari baris **terakhir** yang ada, ia beritahu di mana suara terhenti:

| Baris | Maksud |
|---|---|
| `this server has no voice chat (no SampVoice plugin)` | server tiada plugin, atau versi 4.x (tak serasi) |
| ada `Control[ServerInfo]` tapi tiada `ready` | port UDP voice server tertutup (hosting / firewall). Selepas 15 saat: `unreachable over UDP` |
| `ready, ..., sound device NOT running yet` | bunyi telefon belum hidup |
| ada `ready`, tiada `Speaker started` | orang tu tak hantar suara, terlalu jauh, dunia / interior lain, atau dibisukan |
| `Speaker ended: ... pkts=55 ... played=yes, vol=0.02` | suara sampai dan dimainkan, tapi `vol` kecil = jauh |
| `Speaker ended: ... played=no` | sampai tapi tak dimainkan: hantar log ni |
| `stalls=` / `plc=` besar | internet tersekat-sekat (paket lewat / hilang) |
| `12.3 s of voices played in the last 30 s, peak 40%` | bunyi memang keluar ke pembesar suara telefon |

Alamat server dan kunci voice tak ditulis dalam log.

## Yang diuji tanpa telefon

- **Dua client sebenar + plugin sebenar** (`tools/net_test/voice_test.sh`, CI "SA-MP test" kumpulan "M4 voice"): satu bercakap ke mikrofon palsu (nada 440 Hz), satu
  mendengar; nada, kiri / kanan, kuat, putus-putus dan masa lewat diukur untuk 12 langkah di atas. Plugin SampVoice Plus 1.8.1 dan keluarga 3.x (3.2.0-omp).
  Dari tekan kekunci sampai bunyi keluar: ~0.23 saat (rangkaian tempatan).
- **Pencampur bunyi** (`tools/voice_check/voice_check.cpp`): ketepatan nada, kiri / kanan, kelajuan, tiada bunyi "tik" bila suara mula / putus, tak pecah
  atas bunyi game yang kuat, 32 orang serentak = ~1% satu teras.
- **Server jahat** (`tools/voice_check/packets.sh`, CI kerja fuzz): ratusan ribu paket voice rosak dengan pengesan memori; tiada crash, suara sah masih kedengaran.
- Pengesan thread + memori atas client penuh; app ditinggalkan 3 dan 14 saat semasa orang bercakap; pulau di 31 saiz skrin.
- **Belum**: telefon sebenar, samp-server 0.3.7-R2 sebenar (diuji atas open.mp), suara manusia, data 4G yang tersekat-sekat.

Kod: `mc/samp/core/voice.cpp` (sambungan, kedudukan, senarai penutur), `voice_sound.cpp` (bunyi, ganti BASS), jambatan `game_mobile/voice_gta.cpp`, pustaka
`mc/samp/vendor/{sampvoice,opus,rnnoise}`. Kajian + pelan: `docs/KAJIAN_VOICE.md`.
