# Kajian voice chat: source mana paling bagus (28 Dis 2026)

Permintaan user 28 Dis 11:44: "cuba kau kaji source dulu tengok source mana lagi bagus samp voice kau check betul2".
**28 Dis 12:46 dia kata "mula". M4a (dengar orang lain) dan M4b (mikrofon + TALK) siap: Android 32 + 64-bit dan iPhone**, panduan uji + apa yang diuji: `source/samp/test/M4_PANDUAN.md`. Cara ia dibina: bahagian "Apa yang dibina" di bawah.

## Keputusan user (28 Dis 12:43)

"tak pa kita ikut macam samp voice buat , kalau kita custom buat sendiri nanti takut lag atau tak bunyi" = **cara SampVoice biasa**: port UDP voice sendiri, protokol 3.1 dalam app, plugin server rilis rasmi **tanpa diubah**.
Tiada tunnel lewat port game (M4e dibuang). Hosting mesti bagi satu port UDP tambahan. Ciri tambahan Plus (protokol 12) kemudian, lepas 3.1 jalan di telefon.

## Pilihan

**SampVoice Plus** (Walter-Correa), untuk teras client DAN plugin server, dengan bahagian bunyi ditukar dari BASS ke OpenAL + SDL. Sebab:
- Satu-satunya yang ada teras client bukan Windows (`client/core`, C++20, tiada panggilan Windows, SA-MP atau UI; empat antara muka dalam `Platform.hpp`).
- Cakap protokol 11 (SampVoice 3.x: plugin server dia sekarang, app lama, client PC) dan 12 (Plus). Plugin server boleh ditukar bila-bila tanpa ubah app.
- Plugin server: samp-server 0.3.7-R2 / R3 / 0.3.DL dan open.mp. Skrip lama `Sv*` jalan tanpa ubah: diuji atas open.mp, belum atas 0.3.7-R2.
- Risiko: baru (1.0.0 = 24 Nov 2026, 1.8.1 = 16 Dis 2026), seorang pembuat, iPhone tak pernah dicuba. Jadi: kunci pada satu commit, dan laluan protokol 11 mesti sentiasa jalan.

## Perbandingan

| Source | Versi dibaca | Lesen | Protokol | Server | Client | Keputusan |
|---|---|---|---|---|---|---|
| [CyberMor 3.1](https://github.com/CyberMor/sampvoice) | v3.1 `60a511a`, 2020 | MIT | 11 | 0.3.7-R2 | Windows | Yang server dia guna. Jalan, tapi ada masalah A |
| CyberMor 4.2 | `fda4c36`, 2024 | MIT | 4 (`0xDEADC0DE`) | 0.3.7-R2 + program voice berasingan | Windows | Tidak: app lama tak boleh sambung |
| [AmyrAhmady](https://github.com/AmyrAhmady/sampvoice) | v3.2.0-omp `dfd51d2`, Jul 2026 | MIT | 11 | open.mp sahaja | Windows | Bagus kalau dia pindah ke open.mp. **Diuji hidup** (di bawah) |
| [SampVoice Plus](https://github.com/Walter-Correa/SampVoice-Plus) | 1.8.1 `43f35c8`, Dis 2026 | MPL-2.0 | 11 + 12 | 0.3.7-R2 / R3 / DL + open.mp | Windows + SDK Android | **Pilihan**, lulus ujian hidup |
| [Voice Bridge](https://github.com/devbluen/omp-Voice-Bridge) | 1.3.4 `43a9cec`, Nov 2026 | MIT | 11 + sendiri | 0.3.7-R2 / DL + open.mp | Windows | Plugin server lulus ujian hidup, client tak boleh untuk telefon |
| [omp-voice](https://github.com/staark-dev/omp-voice) | `52a55f6`, Jun 2026 | MIT | sendiri, disulitkan | 0.3.7 R5 + open.mp + relay | Windows | Tidak: tak serasi dengan apa-apa |
| Kazzuy (4.x untuk open.mp), SakaZuki113 (3.1 untuk DL + R5), drylian, U4PLUS (server Android) | Okt-Nov 2026 | MIT | 4 / 11 | - | Windows | Fork, tiada kelebihan untuk kita |
| App lama MALAYCITY `voice_new` | Dis 2026 | dari 3.1 | 11 | - | Android | Jangan salin: masalah B |

### A. Plugin 3.1 asal (yang dia guna sekarang), dibaca dalam kod
- `Network.cpp` `bindAddr.sin_port = NULL`: **port UDP rawak setiap kali server hidup** (log dia: 59170). Firewall hosting tak boleh buka satu port sahaja.
- `main.cpp` `AmxUnload` kosong: skrip yang dah ditutup tak dibuang dari senarai callback. **Lepas `gmx` / `unloadfs`, tekan butang voice boleh jatuhkan server.** Versi open.mp betulkan
  15 Okt 2024 (`9372a87`: "crash issue when the server restarts and someone presses the mic button"). Aduan sama di forum open.mp sejak 2021.
- Tiada tapis dunia maya / interior: pemain di koordinat sama tapi dunia lain saling dengar. Tiada had paket. Alamat UDP pemain disimpan sekali sahaja (port berubah = suara hilang).
- Crash bersama Pawn.RakNet (isu #43, #171). Client Windows R3 crash (isu #179, terbuka).

### B. App lama (`voice_new`)
- BASS (pustaka tertutup) + ImGui + alamat `libGTASA`: tiga-tiga dilarang dalam projek ni.
- **Bug:** rakam dan main pada 44100 Hz (`kFrequency1`) tapi opus 48000 Hz. Antara app lama bunyi betul; dengan client PC suara lari ~1.5 semiton (PC dengar tinggi, app lama dengar rendah), dan
  setiap bingkai "100 ms" sebenarnya 108.8 ms. App baru mesti 48000 Hz tepat.
- Tunggu 3 bingkai (300 ms) sebelum main; Plus mula 2 (200 ms) dan ubah sendiri 1-4 ikut rangkaian.

## Apa yang disemak
- **Server dia:** `v0.3.7-R2` dengan plugin SampVoice 3.1 (log server ujian Windows yang dia tampal dalam chat lama, sebelum 6 Ogos 2026; ayat log sama tepat dengan kod v3.1, v4 lain). Tak perlu tanya lagi.
- **Paket sama byte demi byte** antara 3.1 server, 3.1 client, versi open.mp, Plus (0-22) dan app lama.
- **Diuji hidup:** open.mp + sampvoice v3.2.0-omp, dua client ujian (teras `source/samp` + protokol 11), nada 440 / 660 Hz dalam opus, rangkaian loopback terasing. Dekat 4 m: 60 bingkai sampai,
  nada 99%, lambat 3 ms. 100 m, dunia lain, interior lain, mute: senyap. Global dan dua orang serentak: sampai. `gmx`: server hidup, voice disambung semula (cakap lepas `gmx` belum dicuba).
- **Teras client Plus dibina** (13 fail: `common`, `client/core`, `client/mobile`): Linux gcc + clang, Android arm64-v8a, armeabi-v7a (NDK 27, API 21): 0 ralat, 0 amaran. Tiada simbol BASS:
  semua lewat jadual 26 fungsi (`BassApi.hpp`). Satu panggilan khas Linux (`recvmmsg`) ada pengganti. iPhone: perlu CI Mac.
- **Plugin server Plus dan Voice Bridge:** tiada DNS, http, `system` / `exec` dalam kod; `.so` rilis Plus tak import `connect`, `getaddrinfo`, `system`.
- **Server SampVoice Plus 1.8.1 dan Voice Bridge 1.3.4 diuji hidup** (12:18-12:24, atas permintaan user 12:17; cubaan pertama dihalang semakan keselamatan automatik). open.mp terbaru + plugin rilis rasmi, dua client
  ujian, **skrip dikompil dengan `sampvoice.inc` 3.1 asal**, port tetap 7778:

  | Semakan | SampVoice Plus | Voice Bridge |
  |---|---|---|
  | Dekat 4 m, global, dua orang serentak | 30 / 30 bingkai, 0 hilang | 30 / 30, 0 hilang |
  | 100 m, dunia lain, mute | senyap | senyap |
  | Interior lain, koordinat sama | senyap | **masih dengar** (asal; perlu `VB_SetStreamWorld`) |
  | Lepas `gmx`, tekan butang voice, semua semakan diulang | sama, server hidup | sama, server hidup |
  | Port UDP client bertukar tengah main | suara terus sampai | suara terus sampai |
  | Client protokol 12 (kita) + protokol 11 | saling dengar; server kenal "SampVoice Plus 1.8.1, mobile" | saling dengar (tambahan diabaikan) |

  Lambat dalam mesin yang sama < 1.5 ms (versi open.mp asal 3-12 ms). **Belum diuji:** samp-server 0.3.7-R2 sebenar, mic sebenar, ramai pemain, kesan bunyi.

## Protokol 11 (untuk bina)
- **Masuk:** selepas isi RPC 25 (ClientJoin) tambah 6 byte: `u32 0xDEADBEEF, u8 11, u8 ada_mic`. Protokol 12: tambah lagi 10 byte `u32 'SVP1' (0x53565031), u32 kebolehan, u16 versi`.
- **Kawalan = paket RakNet 222** (RELIABLE, HIGH): `u8 222, u16 jenis, u16 panjang, isi`. Server -> client: 0 info server (`u32 kunci, u16 port`), 1 sedia (`u32 bitrate, u8 mute`), 2/3 mute, 4/5 rakam,
  6/7/8 kekunci, 9 stream global, 10 di titik, 11 kenderaan, 12 pemain, 13 objek, 14 jarak, 15 kedudukan, 16 padam, 19/20 parameter, 21/22 kesan. Client -> server: 17 tekan, 18 lepas (`u8 kekunci`).
- **Suara = UDP sendiri** ke port tadi: `u32 crc32c (byte 4-23), u32 kunci, u32 jenis (0 keep-alive, 1 suara), u32 stream, u16 pemain, u16 panjang, u32 nombor`, kemudian opus (maks 1400 byte).
  48 kHz mono, 100 ms, 24 kbit/s asal. Keep-alive setiap 1-2 saat; server jawab "sedia" selepas yang pertama.
- Nombor 237-239 dalam pelan M4 lama = suara ped (`SetPlayerVoice`), bukan voice chat.

## Di server dia
- Mula dengan plugin 3.1 yang ada: app baru sambung terus. Lepas tu tukar ke `plugins/sampvoice` Plus (buang yang lama), `server.cfg`: `sampvoice.port 7778` dan `sampvoice.legacy_color_format 1`
  (warna skrip lama 0xAARRGGBB). Buka UDP 7778 di firewall / panel hosting.

- **Hosting (user 28 Dis 12:32: "nanti aku nak sewa hosting samp pastikan support tak?")**, mesti ada: satu **port UDP tambahan** pada IP yang sama, nombor sama di luar dan dalam (client guna IP game + port yang
  server beritahu); boleh upload plugin + ubah `server.cfg`; anti-DDoS lepaskan port tu; Linux glibc 2.30+ (Ubuntu 20.04 / Debian 11 ke atas) dengan `.so`, atau Windows dengan `.dll`. VPS / VDS paling pasti.
  Disemak 28 Dis: TridentSky (port voice siap, tapi Amerika), noctis.id (VDS root di Singapura, voice tak disebut). Kalau kekal plugin 3.1: `BrandSilva/sampvoice` = 3.1 dengan port tetap (`sv_port`, Linux R2).

- **Hosting yang bagi plugin voice sendiri** (user 12:34: "dulu aku pernah sewa hosting dia bagi plugin dia sendiri"): kemungkinan besar 3.1 yang diubah supaya port tetap. Berasaskan 3.x = app kita serasi (log server ada
  `[sv:dbg:network:bind] : voice server running on port N`); berasaskan 4.x = tidak. Paling baik: minta nombor port voice tu dan letak plugin Plus kita dengan `sampvoice.port` yang sama.

- **Hosting tanpa port tambahan** (user 12:38: "kalau server hosting tu tak support voice kita boleh ke buat plugin bagi support tak perlu tanya dia?"): **boleh, diuji 12:40.** Suara ikut sambungan game (port game sahaja),
  cara "tunnel" Voice Bridge (MIT). Dua client ujian tanpa soket voice langsung, open.mp + Voice Bridge 1.3.4: 30 / 30 bingkai setiap semakan, lambat ~20 ms (port sendiri 0.4 ms), log server "voice is going through the
  game connection (tunnel)". Paket 222: masuk + `u32 'VBG1', u8 1, u8 mic, u16 versi, u32 0`; status `0x181 {2,1,0,0}`; hantar `0x182 u32 nombor + opus` (UNRELIABLE); terima `0x107` = paket suara biasa; `0x10F` = sampul berurutan.
  - Syarat: hosting bagi upload plugin sendiri. Tak bagi langsung = tukar hosting / VPS, jangan cari jalan belakang.
  - Had: client SampVoice biasa (app lama, PC) tak boleh guna; suara kongsi laluan game dan tick server, jadi port sendiri tetap lebih baik untuk ramai pemain. Belum diuji atas 0.3.7-R2.
  - **Tak dibuat** (keputusan user 12:43). SampVoice Plus tiada tunnel; kalau satu hari nanti perlu, catatan ni cukup untuk mula.

## Apa yang dibina (M4a, 28 Dis)
- Teras SampVoice Plus, opus dan rnnoise disalin tanpa ubah ke `source/samp/vendor/` oleh `tools/vendor/update_voice.sh` (bukan submodul: projek seorang, boleh hilang). Kita panggil **C API** dia sahaja (`svplus_mobile.h`).
- BASS: SDK tu minta fungsi bunyi ikut nama; kita beri fungsi sendiri (`source/samp/core/voice_sound.cpp`), jadi tiada BASS dan tiada OpenAL untuk suara. Suara dicampur terus atas bunyi game dalam panggilan bunyi SDL
  (`mc_audio_set_mixer`, `platform/shared/openal/alc_sdl.c`): sama di semua platform, tiada kelewatan tambahan. Kelewatan dari kekunci ke bunyi ~0.23 saat = 100 ms satu bingkai + 100 ms penimbal awal + peranti.
- `source/samp/core/voice.cpp`: 16 bait di hujung ClientJoin, paket 222, `svp_frame` setiap frame (juga masa memuat dan dalam menu), nama pemain, pulau `spk`, log tanpa alamat server.
- Teras nampak mikrofon yang sentiasa terbuka; mikrofon telefon sebenar dibuka hanya bila kekunci ditekan (tutup 10 saat selepas senyap).
- **Warna saluran:** plugin 3.1 hantar warna skrip terus, client PC baca 0xAABBGGRR; Plus hantar 0xAARRGGBB. App ikut jenis server, jadi warna sama dengan PC.
- **Pepijat orang lain yang dijumpai:** (1) plugin 3.1: `SvStreamParameterSet` / `Slide` diterima tapi tak pernah dihantar ke client (`Stream.cpp`: hanya `ResetParameter` memanggil `ApplyForPlayer`), Plus betul;
  (2) SampVoice Plus: `rnnoise_init` atas keadaan yang ada = bocor 0.7 KB setiap kali, dibaiki dari luar (`compat/rnnoise_restart.c`); (3) Plus: satu bendera biasa (`serverMicroSynced_`) dibaca dua thread, tak berbahaya.

## Apa yang dibina (M4b, 28 Dis)
- `platform/shared/microphone/mc_microphone.cpp`: satu thread sendiri buka / tutup peranti, jadi butang TALK tak sekat suara pemain lain. Peranti senyap 2.5 saat = dibuka semula.
- **Android (dan PC nanti)**: SDL2 (OpenSL ES), 48000 Hz mono. **iPhone: bukan SDL.** SDL matikan sesi audio dulu (bunyi game terputus) dan benarkan Bluetooth HFP (bunyi game jatuh ke kualiti
  panggilan telefon). `MCMicrophone.swift` tukar kategori terus ke Play and Record + A2DP semasa bunyi game jalan, dan AudioQueue sendiri; balik ke Playback bila mikrofon ditutup.
- Kebenaran telefon ditanya kali pertama TALK ditekan (`RECORD_AUDIO`, `NSMicrophoneUsageDescription`), bukan masa app dibuka. Bit "ada mikrofon" dalam ClientJoin = telefon ada mikrofon, walaupun belum
  dibenarkan: plugin 3.1 baca bit tu sekali sahaja masa masuk, dan skrip biasa tak buat saluran bercakap untuk pemain tanpa mikrofon.
- Butang TALK (`#tk` mcui, `talk_button.h`): rupa ikon lama dari `texdb/samp` hosting dia (voicepassive / voiceactive / voicemuted), dilukis semula sebagai SVG; perangai `voicebutton.h` lama. Ikon tu dibaca dengan
  workflow "Hosting check" `inputs[textures]=samp ^voice`.
- Kekunci: B kalau server daftar, kalau tak yang pertama. Server dengan beberapa saluran (contoh Z = semua orang): telefon guna B sahaja, sama dengan app lama; `svp_get_key_channels` ada nama saluran setiap
  kekunci kalau nanti nak butang tukar saluran.

## Susunan kerja (M4)
1. **M4a** SIAP (di atas).
2. **M4b** SIAP (di atas).
3. **M4c** Sambung tab Voice (Sound, Microphone, Blacklist), pulau penutur, ikon atas kepala, radio kereta diperlahankan. Buang `voice` dari `mcHideSettings`.
4. **M4d** Kesan (telefon, radio, gema) dan ciri protokol 12.
- Setiap langkah: iOS, Android 32 + 64-bit sekali, skrip PAWN + panduan. MPL-2.0: fail asal kekal dengan kepala lesennya, kredit dalam `KREDIT.md`.
