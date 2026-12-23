# S17 Bunyi + lain (23 Dis 2026)

Bunyi yang server mainkan sendiri: bip checkpoint, lagu GTA, hon, radio polis, dan **lagu / radio internet** (login music, radio
kelab, radio kereta server). Tiada skrin baru: tajuk lagu keluar di pulau notifikasi yang sama.

Kod: teras `mc/samp/core/sounds.cpp`, `audio_stream.cpp`, `http_stream.cpp`, `audio_decoder.cpp`, jambatan
`mc/samp/game_mobile/sound_gta.cpp` + `audio_out.cpp`, pintu #141 sampai #144, pustaka baru `dr_mp3` + `libogg` / `libvorbis`
(`mc/samp/vendor/README.md`).

## Banding

| Benda | SA-MP PC | Client Android lama | Kita (S17) |
|---|---|---|---|
| PlayerPlaySound 1000 sampai 1999 (bip, hon, klik) | arahan skrip 018C di tempat tu | sama | sama |
| PlayerPlaySound 2 sampai 999 (lagu GTA) | lagu suasana misi | sama | macam PC; lagu yang tiada dalam telefon = senyap, tak crash |
| PlayerPlaySound 2000 ke atas (suara / bunyi misi) | 03CF + 03D7 + 03D1 | sama | macam PC, **tapi perlu fail `audio/SFX/SCRIPT.osw`** (lihat bawah) |
| PlayerPlaySound 1 / 0 | angin + bunyi bandar senyap / semua berhenti | 0 sahaja | macam PC |
| PlayCrimeReportForPlayer (radio polis) | sebut jenayah, kawasan dan kenderaan suspek | ada, tapi sebut kenderaan kau sendiri | macam PC, perlu `SCRIPT.osw` juga |
| SetPlayerShopName (kedai piza, burger, ayam, Ammu-Nation) | skrip kedai SA-MP jalan | sama | sama |
| PlayAudioStreamForPlayer | bass.dll: MP3, OGG, WAV, radio Shoutcast / Icecast, senarai main PLS / M3U | BASS | sama jenis, penyahkod sendiri (bass.dll berlesen) |
| Kuat bunyi stream | ikut slider Radio GTA x 0.7; di satu tempat x 0.8 dan makin jauh makin perlahan; senyap dalam menu GTA | tetap 50% (tetapan app), jarak + jeda sama | macam PC, ikut slider **Radio** telefon (0 sampai 100) |
| Lagu GTA dari server (contoh 1187, muzik log masuk) masa putus | app ditutup | berhenti | berhenti bila keluar server |
| Radio kereta GTA masa stream | dimatikan | tak dimatikan (dua-dua berbunyi) | dimatikan; stesen yang kau pilih diingat dan hidup semula lepas stream |
| Lagu habis / alamat rosak | radio kereta kekal senyap sampai server henti | radio kereta memang hidup | radio kereta terus hidup semula |
| Radio putus (telefon tukar WiFi / data) | berhenti | berhenti | sambung sendiri (sampai 6 kali), fail sambung dari tempat terakhir |
| Tajuk lagu | baris kiri bawah + baris chat `Audio stream: <alamat>` | tiada | pulau notifikasi: `Now playing: <lagu>` + nama stesen. Tiada baris chat (peraturan projek) |
| Jenis lagu yang sah (dokumen open.mp): MP3 dan OGG, senarai main PLS | ya | ya | ya, tambah WAV + M3U. Pautan mesti `http://`: **`https://` belum disokong**, dibuat dalam S19 sebab user guna dua-dua (`docs/SAMP_TERTINGGAL.md` G5 + H). AAC, Opus, FLAC, HLS tak main. Sebab ditulis dalam log |

Log telefon: `PlayerPlaySound N at (x, y, z): sound | music track | mission sound, loading | stop | ...`, `PlayCrimeReport: crime N ...`,
`SetPlayerShopName "NAMA": shop script can start`, `Audio stream: <alamat>`, `audio stream: <host> opened: MP3, radio, station X`,
`audio stream: playing, 44100 Hz stereo, 1.2 s after the request`, `audio stream: now playing "..."`, `audio stream stopped: sebab`,
dan sebab gagal (`HTTP 404 from ...`, `format not supported: AAC`, `https is not supported`, `host not found: ...`).

## Fail bunyi yang tiada dalam telefon

Senarai fail launcher (`malaycity.com/mobile/manifest.php`, dibaca 23 Dis) ada `audio/SFX/FEET`, `GENRL`, `PAIN_A` dan 16 pek lagu.
**`audio/SFX/SCRIPT.osw` + `SCRIPT.osw.idx` tiada.** Tanpa fail tu: PlayerPlaySound 2000 ke atas dan radio polis senyap, log
tulis `audio/SFX/SCRIPT.osw is not in the game data`. Tambah dua fail tu (dari data GTA SA mobile 2.10 asal) ke hosting + manifest
kalau nak bunyi tu; kod tak perlu diubah. Stesen radio GTA dalam manifest pun fail kosong 15 KB, jadi radio kereta memang senyap.

## Uji (`/s17`)

Taip `/s17` (~87 saat, jalan sendiri). Slider **Radio** dalam tetapan bunyi GTA jangan 0. Guna fon telinga untuk langkah 2 dan 12.

| Langkah | Patut dengar |
|---|---|
| 1 | bip di dua-dua telinga |
| 2 | klik kamera di kanan |
| 3 | lagu kelab GTA (6 saat) |
| 4 | lagu berhenti; hon kuat (senyap kalau tiada `SCRIPT.osw`) |
| 5 | angin + bunyi bandar pudar |
| 6 | bunyi bandar balik, kau dalam Sultan merah |
| 7 | radio polis: "... suspect last seen in a red ..." (perlu `SCRIPT.osw`) |
| 9 | radio polis tanpa kenderaan (perlu `SCRIPT.osw`) |
| 10 | dalam kedai piza: jalan ke kaunter, boleh beli |
| 11 | radio internet, tajuk lagu di pulau atas. **Kau cuba**: buka menu GTA = senyap, tutup = bunyi balik |
| 12 | bunyi datang dari satu tempat 10 m di timur |
| 13 / 14 | makin jauh: perlahan, lepas tu senyap |
| 15 | senarai main (di laptop: radio kedua) |
| 16 | alamat yang tak wujud: senyap, tak apa-apa |
| 17 | radio lagi |
| 18 | senyap terus |

Akhir: `[TEST S17] done` dan radio main lagi. `/s17 stop` = henti. `/s17 http://alamat` = cuba alamat kau sendiri (mesti `http://`).
`/s17radio` = dua radio internet awam. Kalau pelik: bunyi tersekat-sekat, radio kereta GTA berbunyi sekali, bunyi tak berhenti
lepas keluar server, app tersangkut masa stream mula (thread game tak pernah tunggu internet, jadi tak patut).

Di server awam: lagu masa log masuk, `/radio`, boombox (bunyi di satu tempat), bip checkpoint, bunyi menu server.

## CI S17

- Ujian satu fasa: Actions > SA-MP test > Run workflow > phase = `s17` (4 minit); ujian penuh guna fail yang sama
  (`tools/net_test/phase/s17.client` + `s17.server` + `s17.radio`). Server radio kecil (`tools/net_test/radio_server.py`) main nada
  440 / 660 / 880 Hz; nada, kuat dan jarak yang sampai ke peranti bunyi palsu diukur, permintaan HTTP disemak.
- phase = `s17radio`: dua radio internet awam sebenar (tak masuk ujian penuh, stesen luar boleh mati).
- Tanpa server ("Offline checks"): `tools/stream_check`, 153 semakan: server radio dalam ujian sendiri yang lambat, putus, hantar
  separuh, chunked, 302 berpusing, senarai main dalam senarai main, tajuk pelik, 26 permintaan sekali gus.
- Fuzz: `stream_fuzz` (jawapan HTTP + fail lagu rosak) dan benih teras `sounds`.
- Workflow "GTA code": `sound_check.cpp` 46 semakan atas kod bunyi GTA **sebenar** (radio kereta senyap dalam 3 frame dan ingat stesen,
  ayat radio polis untuk 212 kenderaan, lagu yang tiada = tak tersekat, angin pudar, setiap nombor 1000 sampai 1999 tak crash);
  `audio_out_check` 42 semakan keluaran stream atas OpenAL Soft game sebenar (kuat, kiri / kanan, tiada klik antara penimbal, HRTF).

**CI 3707056 lulus** (23 Dis): PAWN 51262433848 (amx 17632053365), SA-MP test penuh 51265311954 (job `fuzz` juga), satu fasa s17 51265309953,
sama dengan pengesan memori 51265313825 (address) dan thread 51265316651, iOS 51265311638, unit gagal 0, IPA 17635624740, dSYM 17636272706.
Kod GTA sebenar (workflow "GTA code") 51265311650. Dua radio internet awam sebenar (SomaFM, Radio Paradise) dari mesin CI: 51265319449, bunyi 0.1 sampai 0.2 saat lepas diminta. Belum dengar di telefon.

## Fungsi S17 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| PlayerPlaySound, radio polis, nama kedai (`sounds.cpp`, `player_state.cpp`, `sound_gta.cpp`, pintu #141 sampai #144) | siap (CI 3707056), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
| Audio stream (`audio_stream.cpp`, `http_stream.cpp`, `audio_decoder.cpp`, `audio_out.cpp`, `vendor/xiph/mc_vorbis.c`) | siap (CI 3707056), tunggu uji akhir | belum build (kod sama) | belum (F6; soket Windows sudah ditulis, belum dibina) |
| SCMEvent 96 (mod kenderaan, bengkel) | siap sejak S8a | belum build (kod sama) | belum (F6) |
