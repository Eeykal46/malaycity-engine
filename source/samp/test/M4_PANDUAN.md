# M4 Voice chat (28 Dis 2026)

Pemain bercakap dan dengar satu sama lain, macam SampVoice di PC. App guna **protokol SampVoice biasa**, jadi server cuma perlu plugin SampVoice
yang rasmi (3.1 atau SampVoice Plus), tanpa ubah apa-apa. Server tanpa plugin tu: tiada apa berlaku.

| Bahagian | Keadaan |
|---|---|
| **M4a: dengar orang lain** | siap untuk Android 32 + 64-bit dan iPhone, diuji dengan bot; **tunggu uji telefon** |
| **M4b: mikrofon + butang TALK** | siap untuk Android 32 + 64-bit dan iPhone, diuji dengan bot; **tunggu uji telefon** |
| M4c: tetapan voice, sekat pemain, ikon atas kepala, radio perlahan bila orang bercakap | belum |
| M4d: kesan suara (echo, radio, robot ...) | belum: suara tetap kedengaran, tanpa kesan |

Bila ada orang bercakap, pulau atas skrin tunjuk gelombang + nama + ID + nama saluran (contoh `AHMAD_ZAKI ID 7 NEAR`).

## Butang TALK

Bulat hitam gelang oren dengan ikon mikrofon, di kanan skrin (tempat dan rupa app lama). Nampak hanya di server yang ada voice chat **dan** daftar kekunci
bercakap (`SvAddKey`). Ia tekan kekunci **B** (0x42), atau kekunci pertama yang server daftar kalau B tiada.

| Buat | Jadi |
|---|---|
| tekan kali pertama | telefon tanya kebenaran mikrofon. Benarkan, kemudian pulau atas tulis `Microphone ready` |
| **tahan** | bercakap (ikon oren + gelombang). Jari boleh tergelincir keluar butang. Lepas = berhenti |
| **ketik dua kali cepat** | kunci: bercakap tanpa tahan (cahaya merah, pulau `Mic Locked 0:12`). Ketik sekali lagi = buka. Paling lama 10 minit |
| ikon bertanda pangkah | server bisukan kau, atau telefon tak benarkan mikrofon (buka dalam Settings telefon) |

Buka menu GTA, putus sambungan atau keluar ke Home = mikrofon dilepaskan sendiri. Mikrofon telefon ditutup 10 saat selepas berhenti bercakap.

**Tab Voice dalam launcher** (gear > Voice), sama di Android, iPhone dan PC sejak 31 Dis:

| Baris | Apa dia buat |
|---|---|
| Voice Chat | OFF = tak dengar sesiapa, mikrofon mati |
| Microphone | mikrofon yang dipakai. Cucuk fon kepala berwayar atau mikrofon USB, ia keluar sendiri dalam 3 saat. Bluetooth tak keluar (nota bawah) |
| Microphone Volume | 0-200 %, kuat suara kau di telinga orang lain |
| Microphone Test | tekan TEST, cakap 4 saat, kemudian dengar suara sendiri. Tekan sekali lagi = berhenti. Kali pertama telefon tanya kebenaran |
| Voices Volume | kuat suara orang lain |

Mikrofon fon telinga Bluetooth sengaja tak disenaraikan di telefon: bila ia dibuka, telefon tukar semua bunyi game ke kualiti panggilan.
Bunyi game tetap keluar penuh di fon tu, dan suara kau diambil dari mikrofon telefon.

## Uji dengan dua telefon

1. **Paling mudah (Windows)**: `MALAYCITY_test_server.zip` (`tools/test_server`), extract, buka `START.bat`. Atau **server ujian** sendiri: letak `mc_voice.amx` (artifact "amx" workflow PAWN) dalam `gamemodes/`. `server.cfg`: `gamemode0 mc_voice 1` dan
   `plugins sampvoice` (Windows) atau `plugins sampvoice.so` (Linux). Hidupkan. Konsol mesti tulis `[VOICE] ready, stream for everyone made`.
2. Dua telefon buka app, isi alamat server, PLAY, masuk, SPAWN. Chat: `SampVoice yes, microphone yes`.
3. Telefon A: tekan TALK sekali, tekan **Allow** (iPhone: **OK** / **Allow**). Pulau: `Microphone ready`.
4. Telefon A: **tahan TALK** dan bercakap. Telefon B patut dengar, dan nama A naik di pulau B. Jauhkan dua telefon tu (atau guna fon telinga), kalau tak bunyi
   berpusing-pusing (echo) sebab mikrofon A dengar pembesar suara B.
5. Tukar: B yang bercakap.
6. Telefon A: tahan TALK sambil berjalan dengan jari lain. Kemudian ketik dua kali (kunci), bercakap, ketik sekali (buka).
7. iPhone: dengar bunyi game masa TALK mula ditekan dan 10 saat selepas dilepas: patut tak terputus lama, dan fon telinga Bluetooth kekal bunyi penuh.

## Uji 12 langkah (seorang bercakap dari PC atau telefon lain)

1. Server ujian macam di atas.
2. **Yang bercakap**: PC (GTA SA + SA-MP 0.3.7 + SampVoice, pemasang client yang sama dengan plugin server) atau telefon kedua. Chat: `microphone yes`.
3. **Yang mendengar**: telefon.
4. Telefon yang mendengar taip **`/voicetest`**. Setiap 8 saat satu langkah; chat beritahu orang yang satu lagi bila nak tekan **B** (telefon: TALK) atau **Z** (PC
   sahaja) dan bercakap:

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

Orang lain tak dengar **kau**: cari baris ni mengikut urutan, yang pertama tiada = tempat masalah.

| Baris | Maksud |
|---|---|
| `SampVoice mark added to ClientJoin (..., microphone yes)` | server tahu telefon ada mikrofon |
| `Control[AddKey] vk=0x42` | skrip server daftar kekunci bercakap (tiada = tiada butang TALK) |
| `microphone: the player allowed it` | kebenaran telefon |
| `Activation key 0x42 down -> sent` | butang TALK sampai ke server |
| `microphone: open, ...` lalu `microphone: first sound 180 ms after it was asked for` | mikrofon telefon hidup |
| `Local speaker streams: [Near (pos)]` | skrip server sambungkan kau ke saluran (tiada = masalah skrip) |
| `Microphone transmission stopped (frames=35, pre=[peak=-8.7dB ...])` | 35 bingkai (3.5 saat) dihantar. `peak` bawah -45 dB = hampir senyap |
| `microphone: closed, 12.4 s recorded, loudest 34%` | `only silence came` = app lain sedang guna mikrofon |

Alamat server dan kunci voice tak ditulis dalam log.

## Yang diuji tanpa telefon

- **Dua client sebenar + plugin sebenar** (`tools/net_test/voice_test.sh`, CI "SA-MP test" kumpulan "M4 voice"): satu bercakap ke mikrofon palsu (nada 440 Hz), satu
  mendengar; nada, kiri / kanan, kuat, putus-putus dan masa lewat diukur untuk 12 langkah di atas. Plugin SampVoice Plus 1.8.1 dan keluarga 3.x (3.2.0-omp).
  Dari tekan kekunci sampai bunyi keluar: ~0.23 saat (rangkaian tempatan).
- **Butang TALK** dalam ujian yang sama: soalan kebenaran telefon, ditahan, dikunci dengan ketik dua kali, tanda pangkah bila server bisukan. Dalam emulator Android
  (`tools/android_screen_check`): jari sebenar pada TALK sambil jari kedua berjalan, soalan Android dijawab, mikrofon dibuka, server nampak kekunci B.
- **Mikrofon** (`tools/voice_check/microphone_check.cpp`): peranti lambat dibuka, gagal, senyap, ditekan-lepas 300 kali. iPhone: sesi audio sebenar dalam
  simulator (`tools/ios_microphone_check`).
- **Pencampur bunyi** (`tools/voice_check/voice_check.cpp`): ketepatan nada, kiri / kanan, kelajuan, tiada bunyi "tik" bila suara mula / putus, tak pecah
  atas bunyi game yang kuat, 32 orang serentak = ~1% satu teras.
- **Server jahat** (`tools/voice_check/packets.sh`, CI kerja fuzz): ratusan ribu paket voice rosak dengan pengesan memori; tiada crash, suara sah masih kedengaran.
- Pengesan thread + memori atas client penuh; app ditinggalkan 3 dan 14 saat semasa orang bercakap; pulau + butang TALK di 31 saiz skrin (tak bertindih dengan butang GTA,
  chat, kill feed atau butang kerusi penumpang).
- **Belum**: telefon sebenar, samp-server 0.3.7-R2 sebenar (diuji atas open.mp), suara manusia, data 4G yang tersekat-sekat.

Kod: `source/samp/core/voice.cpp` (sambungan, kedudukan, senarai penutur, TALK), `talk_button.h`, `voice_sound.cpp` (bunyi, ganti BASS), jambatan
`game_mobile/voice_gta.cpp`, mikrofon `platform/shared/microphone` + Android `Microphone.java`, iPhone `platform/ios/platform/MCMicrophone.swift`, PC `platform/pc/cpp/mc_pc_microphone.cpp`, butang `#tk` dalam `source/ui/mcui/index.html`, pustaka
`source/samp/vendor/{sampvoice,opus,rnnoise}`. Kajian + pelan: `docs/KAJIAN_VOICE.md`.
