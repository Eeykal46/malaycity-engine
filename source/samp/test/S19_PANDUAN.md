# S19 Arahan client, ikon AFK, chatlog, lagu https, peluru kena objek (23 Dis 2026)

- **Ikon AFK**: pemain lain yang berhenti main sekejap (menu jeda, keluar app, talian putus) dapat ikon jeda merah di **kiri nama**.
  Rupa = gaya **B** pilihan kau (jubin launcher).
- **Arahan client** SA-MP yang kau taip sendiri dalam chat (tak dihantar ke server).
- **chatlog.txt**: semua baris chat disimpan dalam telefon.
- **Lagu `https://`**: server boleh bagi alamat `http` atau `https`.
- **Tembak objek server** (papan sasaran, pintu, tong): skrip server sekarang tahu objek mana yang kena.

Kod: teras `client_commands.cpp`, `client_settings.cpp`, `chat_log.cpp`, `debug_text.cpp`, ikon dalam `nametags.cpp` + `font.cpp`, bila
AFK dalam `remote_players.cpp`, https dalam `http_stream.cpp` + pustaka baru `source/samp/vendor/mbedtls` (`source/samp/vendor/README.md`),
peluru objek dalam `source/samp/game_mobile/combat_gta.cpp`. Tiada pintu baru.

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

## CI S19

- Ujian satu fasa: Actions > SA-MP test > Run workflow > phase = `s19`; ujian penuh guna fail yang sama (`tools/net_test/phase/s19.*`).
  Dua bot: Test_D tembak peti + tong, taip arahan, dengar radio https; MC_Walker berhenti 5 saat dan ikon dia keluar pada Test_D.
- phase = `s19radio`: dua radio internet awam **sebenar** lewat https dengan akar sijil app (tak masuk ujian penuh).
- Tanpa server (`tools/net_test/offline_checks.sh`, atas x86-64, arm64 dan armv7): `tools/client_check` (masa tepat ikon AFK, balasan
  setiap arahan, teks `/dl` + `/ctd`, isi chatlog.txt) dan `tools/stream_check` (https lawan server OpenSSL dengan sijil betul dan salah).
- Kod GTA sebenar: `tools/gta_harness/actor_check.cpp` (peluru kita kena objek / peta / pemain), `camera_check.cpp` (paksi `/ctd`).
- Rupa: `tools/nametag_check/check.py` (ikon lawan gambar demo B), `tools/demo/check_chat.py` (cap masa + saiz tulisan).

**CI 13cbd0c lulus** (23 Dis): PAWN 51326233183 (amx 17658373614), SA-MP test penuh 51327058033 (commit 38ad1c1: kod sama, fail CI sahaja berubah), satu fasa s19 51326080641, radio sebenar s19radio 51326094054,
pengesan memori 51326107833 (address) + thread 51326120593, kod GTA sebenar 51326229412. iOS 51326058638, unit gagal 0, IPA 17660114286, dSYM 17662016889.
Belum tengok di telefon.

## Fungsi S19 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Ikon AFK, arahan client, chatlog, `/dl` + `/ctd` | siap (CI 13cbd0c), tunggu uji akhir | belum build (kod sama; WebView mesti `setMinimumFontSize(1)` supaya `/fontsize -3` jalan) | belum (F6) |
| Lagu https (`http_stream.cpp`, `source/samp/vendor/mbedtls`, akar sijil dalam mcui) | siap (CI 13cbd0c), tunggu uji akhir | belum build (kod sama, tambah sasaran `mc_tls`) | belum (F6: juga `bcrypt.lib`) |
| Peluru kena objek server | siap (CI 13cbd0c), tunggu uji akhir | belum build (kod sama) | belum (F6) |
