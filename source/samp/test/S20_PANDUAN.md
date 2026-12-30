# S20 Tetapan sa-mp.cfg, 60 FPS, kekunci F4, alamat server (23 Dis 2026)

- **Tab SA-MP dalam launcher** (gambar yang kau pilih): `Server Address`, `SA-MP Client`, `FPS Limit`.
- **60 FPS**: GTA mobile asal kunci diri pada 30 FPS. Dalam SA-MP had tu dibuang; sekarang ikut pilihan kau (30, 60, dan 90 / 120
  kalau skrin telefon 120 Hz).
- **Tetapan disimpan**: `/timestamp`, `/fontsize` dan lain-lain kekal walaupun app ditutup (`SAMP/sa-mp.cfg`, format sama dengan PC).
- **Kekunci F4 SA-MP PC** = taip `/f4`: lepas mati nanti kau pilih kelas semula.
- Dalam game tiada panel atau butang baru.

Kod: teras `config_file.cpp` (baca + tulis fail), `client_settings.cpp`, `frame_limit.cpp`, `client_commands.cpp`, `local_player.cpp`
(`local_player_change_class`); launcher `platform/shared/launcher/samp_settings.js` + `Bridge/MCBridge.swift`; lapisan iOS
`SDL_ios.cpp` (`mc_samp_platform_set_fps`). Pintu baru #146 (had FPS), #147 + #148 (dua pembetulan 60 FPS client lama yang tertinggal).

## Launcher: Settings > SA-MP

| Baris | Buat apa |
|---|---|
| Server Address | alamat server awam, contoh `203.0.113.10:7777`. Tiada port = 7777. Nama domain pun boleh. Tekan Done = `SERVER SAVED`. Kosong = cari server ujian dalam WiFi yang sama. Alamat pelik = kotak bergegar, tak disimpan |
| SA-MP Client | OFF = GTA asal tanpa SA-MP |
| FPS Limit | 30 / 60; 90 dan 120 hanya keluar pada telefon 120 Hz (iPhone 13 Pro ada) |

Kiraan pemain di skrin utama ikut server yang kau taip.

## Arahan dalam chat (tak dihantar ke server)

| Taip | Jadi apa |
|---|---|
| `/fpslimit 60` | had FPS, 20 sampai 120 |
| `/pagesize 15` | bilangan baris chat, 5 sampai 20 (biasa 9). Deretan kekunci terbuka turun sendiri di bawah chat; tertutup, satu kekunci kekal di kiri chat, atas butang tembak kiri GTA |
| `/f4` | pulau `Returning to class selection after next death`; mati seterusnya = pilih kelas. Sekali sahaja |
| `/timestamp`, `/fontsize`, `/nametagstatus`, `/audiomsg`, `/headmove` | dari S19 dan sebelum tu, sekarang disimpan |

## Banding

| Benda | SA-MP PC | Client Android lama | Kita (S20) |
|---|---|---|---|
| Fail tetapan | `sa-mp.cfg` | `settings.ini` | `SAMP/sa-mp.cfg`, kunci sama; fail dari PC boleh disalin terus |
| Had FPS | 20 sampai 90, biasa 48 | 20 sampai 120, biasa 60 | 20 sampai 120, biasa 60. Skrin 60 Hz tahan sendiri pada 60; skrin 120 Hz: app jadualkan setiap frame |
| Baris chat | 10 sampai 20 | 6, ikut tetapan | 5 sampai 20, biasa 9 |
| Kekunci F4 | ada, notis dalam chat | tiada | `/f4`, notis pulau |
| Kunci yang telefon tak guna (`ime`, `multicore`, `directmode`, `audioproxyoff`, `nohudscale`) | ada | tiada | dibaca dan dikekalkan dalam fail, tiada kesan |

Log telefon: `sa-mp.cfg read: fpslimit 60, pagesize 9, ...`, `setting pagesize=15`, `FPS limit 60, screen 120 Hz` (skrin 60 Hz: `... screen 60 Hz, the screen sets the pace`),
`F4: class selection after the next death`, `network: server 203.0.113.10:7777, client 0.3.7, ...`.

## Uji (`/s20`)

Taip `/s20` (~40 saat, server ujian kita).

| Langkah | Patut nampak |
|---|---|
| 1 | 20 baris chat. **Kau taip** `/pagesize 15`, `/fontsize 1`, `/timestamp`: chat berubah terus |
| 2 | **kau taip** `/f4`: pulau notis. Taip lagi = tiada apa |
| 3 | kau mati, skrin pilih kelas dibuka: pilih, tekan SPAWN |
| 4 | kau mati lagi: kali ni hidup semula terus |

Akhir: `[TEST S20] done`. Tutup app, buka semula: tetapan chat masih sama. Launcher > SA-MP > FPS Limit pun tunjuk nilai terakhir.

Ujian server awam: `UJIAN_AKHIR.md`.

## CI S20

- Ujian satu fasa: Actions > SA-MP test > Run workflow > phase = `s20`. Bot mula dengan `sa-mp.cfg` gaya PC, tukar tetapan, `/f4`, mati dua kali.
- Tanpa server: `tools/client_check` (fail dibaca / ditulis / rosak, setiap arahan, `/f4` = RPC 128 ganti 52, rentak frame pada 30, 48, 60,
  90, 120 FPS: tepat, tiada frame lambat lebih 1.2 ms).
- Kod GTA sebenar: `tools/gta_harness/actor_check.cpp` dengan pintu #146 sampai #148.
- Rupa: `tools/demo/check_launcher.py` (24 semakan tab launcher), `tools/demo/check_chat.py` (bilangan baris, panel kekunci di bawah chat, fon).

**CI lulus** (23 Dis): SA-MP test penuh 51348007896 (479c082), s20 + pengesan memori 51348005510 (address) + thread 51348009589, PAWN 51345324178
(amx 17668280522), kod GTA sebenar 51343774720 (ce361b9, kod sama), iOS 51345323637 (b598e7c, kod telefon sama), unit gagal 0, IPA 17666564837,
dSYM 17669140188. Satu sesi panjang semua fasa S3 sampai S20 dengan pengesan memori (51352285905): 1417 semakan, 0 gagal, 0 masalah memori.
Belum tengok di telefon.

## Fungsi S20 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| `sa-mp.cfg`, arahan, `/f4`, rupa chat | siap, tunggu uji akhir | belum build (kod sama) | belum (F6) |
| Had FPS (pintu #146 sampai #148 + `frame_limit.cpp`) | siap, tunggu uji akhir | belum build (kod sama; lapisan mesti ada `mc_samp_platform_set_fps`: `ANativeWindow_setFrameRate`) | belum (F6; had 90 macam PC) |
| Tab SA-MP launcher (`samp_settings.js`) | siap, tunggu uji akhir | belum (F5: skrip sama; `LauncherActivity` simpan `sampAddress` + `sampFps`, beri `screenHz`; jangan buang `SAMP/sa-mp.cfg` + `chatlog.txt` masa bersihkan fail tambahan) | belum (F6: skrip sama) |
