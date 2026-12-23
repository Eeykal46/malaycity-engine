# S19 Arahan client, ikon AFK, chatlog, lagu https, peluru kena objek (23 Dis 2026)

- **Ikon AFK**: pemain lain yang berhenti main sekejap (menu jeda, keluar app, talian putus) dapat ikon jeda merah di **kiri nama**.
  Rupa = gaya **B** pilihan kau (jubin launcher).
- **Arahan client** SA-MP yang kau taip sendiri dalam chat (tak dihantar ke server).
- **chatlog.txt**: semua baris chat disimpan dalam telefon.
- **Lagu `https://`**: server boleh bagi alamat `http` atau `https`.
- **Tembak objek server** (papan sasaran, pintu, tong): skrip server sekarang tahu objek mana yang kena.

Kod: teras `client_commands.cpp`, `client_settings.cpp`, `chat_log.cpp`, `debug_text.cpp`, ikon dalam `nametags.cpp` + `font.cpp`, bila
AFK dalam `remote_players.cpp`, https dalam `http_stream.cpp` + pustaka baru `mc/samp/vendor/mbedtls` (`mc/samp/vendor/README.md`),
peluru objek dalam `mc/samp/game_mobile/combat_gta.cpp`. Tiada pintu baru.

## Arahan

| Taip | Jadi apa |
|---|---|
| `/timestamp` | jam `[18:29:24]` di depan setiap baris chat; taip lagi = hilang |
| `/fontsize 3` | tulisan chat lebih besar. Boleh -3 sampai 5; 0 = biasa |
| `/nametagstatus` | ikon AFK mati / hidup |
| `/audiomsg` | pulau "Now playing" mati / hidup |
| `/mem` | had memori model GTA dalam telefon kau |
| `/dl` | data setiap kenderaan dalam 20 m (id, model, nyawa, kedudukan): untuk pembuat skrip |
| `/ctd` | id benda yang kamera kau pandang (kalau server minta): untuk pembuat skrip |
| `/testdw` | 8 baris contoh dalam kill feed |
| `/hudscalefix` | diterima, tiada apa berubah (HUD telefon memang muat skrin) |
| `/save`, `/rs`, `/interior`, `/headmove`, `/q`, `/rcon` | dah ada sebelum ni |

Pilihan ni hilang bila app ditutup; S20 simpan dalam `sa-mp.cfg`. `/pagesize` + `/fpslimit` pun S20.

## Banding

| Benda | SA-MP PC | Client Android lama | Kita (S19) |
|---|---|---|---|
| Bila ikon AFK keluar | tiada sync 3 saat (1.5 saat kalau dia tengah bergerak) | sama | sama |
| Rupa ikon | ikon kelabu kecil (fon SA-MP) | gambar | jubin launcher, dua palang merah |
| Pemain yang dah jeda sebelum kau jumpa dia | ikon terus ada | ikon terus ada | keluar 3 saat selepas dia masuk kawasan nampak (elak ikon berkelip pada orang biasa) |
| `/fontsize` | semua tulisan (chat, dialog, senarai pemain) | tiada | log chat sahaja |
| `/dl`, `/ctd`, `/timestamp`, `/mem`, `/audiomsg` | ada | tiada | macam PC |
| `chatlog.txt` | `Documents/GTA San Andreas User Files/SAMP`, ditimpa setiap kali buka | tiada | `SAMP/chatlog.txt` dalam folder data, ditimpa setiap kali buka, UTF-8 |
| Lagu `https://` | bass.dll lama: tak disahkan | ikut BASS, sijil tak disemak | ada, TLS 1.2 + 1.3, **sijil disemak** (nama, tarikh, pihak yang keluarkan) |
| Peluru kena objek | `OnPlayerWeaponShot` jenis 3 / 4 | tiada (server nampak macam kena dinding) | macam PC |

**Penting untuk hosting lagu kau:** sijil mesti betul: belum luput, untuk nama yang sama, dan rantai penuh (`fullchain.pem`, bukan
`cert.pem` sahaja). Kalau tak, lagu tak main dan log tulis sebabnya. Pelayar kadang terima rantai yang tak penuh, app ni tidak.

Log telefon: `MC_Walker (id 1) is idle: no sync for 1.5 s`, `... is not idle any more`, `/timestamp: on`, `/fontsize: 3`,
`https: 113 trusted root certificates loaded`, `audio stream: <host> opened: MP3, radio, station X, TLS 1.3`,
`no secure connection to <host>: its certificate has expired`, `bullet sync sent (packet 206) #1: weapon 24, hit object 12 at (...)`.

## Uji (`/s19`)

Taip `/s19` (~55 saat, jalan sendiri).

| Langkah | Patut nampak |
|---|---|
| 1 | peti di kiri, tong sampah hijau di kanan. **Kau cuba** (Desert Eagle): tembak dua-dua, chat jawab `you hit the crate` / `you hit the bin` |
| 2 | 40 baris chat, duit $1919, teks `all at once` dan label keluar serentak; tiada baris hilang (01 sampai 40) |
| 3 | perlu telefon / PC kedua bernama `MC_Walker`: dia buka menu jeda, ikon merah keluar di kiri nama dia, hilang bila dia tutup menu |
| 4 | **kau cuba** `/dl` (teks biru atas Sultan) dan `/ctd` (teks merah pada benda di tengah skrin); taip lagi = hilang |
| 5 | alamat `https` bersijil luput: senyap, tak apa-apa |
| 6 | radio internet beralamat `https`, terus main (`/s17 stop` = henti) |

Akhir: `[TEST S19] done`, lepas tu cuba `/timestamp`, `/fontsize 3`, `/fontsize 0`, `/nametagstatus`, `/audiomsg`, `/mem`, `/testdw`.
Alamat kau sendiri: `/s17 https://...`. `/s19radio` = dua radio internet awam lewat `https`.

Di server awam: kawan yang buka menu jeda, lapang sasar, muzik login.
