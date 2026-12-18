# Panduan uji S11: teks skrin + TextDraw

Keputusan user 16 Dis: uji telefon sekali di hujung (server SA-MP awam besar); panduan ni untuk ujian akhir + rujukan.
Server ujian laptop (`mc_test`): konsol `phase S11a`, notis masuk `CONNECTED · MALAYCITY TEST S11a`.

S11 dipecah tiga (kerja separuh-separuh): **S11a** GameText, masa, jam HUD, cuaca, skrin lebar (18 Dis, bahagian ni);
**S11b** TextDraw papar / sorok / tukar teks (belum); **S11c** pilih + klik TextDraw (butang ESC, demo UI dulu) + model
preview (belum).

## S11a: GameText, masa, jam HUD, cuaca, skrin lebar (18 Dis 2026)

| Benda | R5 (PC) | Client Android lama | Kita (S11a) |
|---|---|---|---|
| GameTextForPlayer (RPC 73) | teks 1-200 aksara; `CLEAR_PRINTS` dulu (satu mesej pada satu masa); aksara kawalan jadi ruang; `CMessages::AddBigMessage`, baris = gaya | sama, teks 0-200, gaya 0-7 sahaja; `~k~~NAMA~` jadi `(LABEL)`, tilde ganjil dibaiki, ruang di hujung dibuang | sama macam client lama (GTA mudah alih tak kenal nama kekunci PC: `~k~` jadi simbol butang PS2, jadi label dalam kurungan, contoh `(FIRE)`). Teks lebih 200 atau gaya di luar 0-7 diabaikan (log) |
| SetPlayerTime (29) | jam GTA + jam yang ditahan | sama | sama |
| TogglePlayerClock (30) | 1 = jam HUD nampak + masa berjalan (1 minit setiap saat); 0 = jam tersorok + masa ditahan | 0 = tahan pada jam GTA sekarang | sama macam client lama. **Jam HUD tersorok bila tersambung** sampai server hidupkan (sebelum S11a jam GTA sentiasa nampak) |
| SetPlayerWeather (152) | jam mati = cuaca terus; jam hidup = beransur | sama | sama. Cuaca InitGame pun dipakai terus |
| TogglePlayerWidescreen (111) | jalur hitam (opcode 02A3), HUD GTA tersorok | sama | sama (`TheCamera.SetWideScreenOn` / `Off`); dimatikan bila server mula semula (gmx) |

- Gaya GameText 0-6 = SA-MP asas. Kedudukan + fon ikut GTA sendiri (gaya 0 besar di tengah macam "Mission passed",
  gaya 1 bawah kanan, gaya 6 di atas). GTA sendiri tentukan berapa lama sesetengah gaya kekal (docs open.mp: gaya 0
  ~9 s tak kira masa, gaya 1 pudar lepas 8 s, gaya 5 3 s). Gaya 7-15 cuma wujud dengan fixes.inc / GameText+ / komponen
  Fixes open.mp, dan semua tu guna TextDraw: nampak lepas **S11b**.
- Server open.mp yang muat komponen Fixes: GameText dihantar sebagai TextDraw (bukan RPC 73), nampak lepas S11b. Server
  SA-MP 0.3.7 / 0.3.DL biasa: RPC 73, nampak sekarang.
- Jam HUD: tak tersambung / SA-MP OFF = jam GTA biasa. Pintu #42 (`mc/doors/README.md`).
- Native `TogglePlayerWidescreen` tiada dalam samp-server 0.3.7 (open.mp sahaja). amx laptop (workflow PAWN) dikompil
  tanpa native ni supaya server 0.3.7 tetap muat gamemode: langkah 12 cuma mesej `widescreen skipped`. Skrin lebar diuji
  di CI (open.mp) + server awam yang guna open.mp.
- Log telefon: `GameText: style S, T ms: "..."` (+ ` (cleaned like the old client)` bila teks dibaiki), `GameText
  ignored: ...`, `SetPlayerTime: HH:MM (held, clock off)` / `(clock on, time passes from here)`, `TogglePlayerClock: on
  (...)` / `off (HUD clock hidden, time held at HH:MM)`, `SetPlayerWeather: N, now (clock off)` / `gradually (clock on)`,
  `ToggleWidescreen: on (...)` / `off`, `world follows InitGame: hour H:00 held (HUD clock hidden), weather N now`.
  Setiap jenis dilog 40 kali sahaja setiap sambungan (server boleh hantar GameText kerap, contoh meter laju).

### Uji (`/s11a`, lepas S10)

Telefon seorang cukup. Taip `/s11a`. Hijau `[TEST S11A] /s11a received: game text, time, clock, weather, widescreen test
starts`. Satu langkah setiap ~2.5 s. Kau tak perlu buat apa-apa, tengok sahaja (rakam skrin lagi bagus).

| Langkah | Telefon patut nampak |
|---|---|
| 1-3 | teks besar `S11A` hijau + `style 0` / `style 1` / `style 2` putih (tempat lain-lain ikut gaya) |
| 4 | gaya 3: `Press (FIRE) to shoot` |
| 5 | gaya 4: `odd tilde` putih, lepas tu `red  end` merah (tilde ganjil jadi ruang) |
| 6 | gaya 5: `trailing spaces` |
| 7 | gaya 6: `S11A style 6` di atas skrin |
| 8 | tiada teks baru (teks 201 aksara + gaya 9 diabaikan, macam SA-MP) |
| 9 | malam 22:30 + ribut terus (hujan, kilat), jam HUD **tiada** |
| 10 | jam HUD atas kanan muncul `22:30`, bergerak 1 minit setiap saat; cuaca beransur cerah |
| 11 | jam HUD hilang, masa berhenti |
| 12 | laptop SA-MP 0.3.7: mesej `widescreen skipped`; server open.mp: jalur hitam atas + bawah, HUD GTA hilang (butang sentuh kekal) |
| 13 | jalur hitam hilang (kalau ada), siang 12:00 cerah |

Akhir: hijau `[TEST S11A] done`.

Konsol laptop patut tunjuk (id kau ganti N):
- `[TEST S11A] sequence started by /s11a (id N)`
- `[TEST S11A] step 1: GameText style 0` hingga `step 7: GameText style 6`
- `[TEST S11A] step 8: GameText 201 chars + style 9 (phone ignores both, like SA-MP)`
- `[TEST S11A] step 9: ...` hingga `step 13: widescreen off, 12:00 clear again`
- `[TEST S11A] done: id N, all S11a steps sent by the server`

Ujian akhir server awam: GameText masa masuk (selamat datang, wang, misi), meter laju GameText (banyak server lama),
jam server (TogglePlayerClock), cuaca berubah, skrin lebar masa cutscene / log masuk (server open.mp).

Kalau pelik: teks tak keluar (log tiada `GameText:` = server guna TextDraw / komponen Fixes, tunggu S11b; ada `GameText:`
tapi skrin kosong = hantar log + gambar); jam HUD nampak masa tersambung tanpa TogglePlayerClock (hantar log); masa
bergerak masa jam mati atau cuaca tak berubah (hantar log + rakaman skrin).

### CI

Test_D taip `/s11a`: semua RPC sampai teras; game palsu log `FAKE game_text`, `FAKE world_time`, `FAKE world_weather N
now|gradually`, `FAKE widescreen on|off`. Komponen Fixes open.mp tak dimuat di CI (senarai komponen dalam log server),
jadi GameText = RPC 73 terus. Native TogglePlayerWidescreen dikompil hanya untuk server CI (`MC_OPENMP=1` dalam
`samp_test.yml`). Jam palsu tak berjalan, jadi log `time held at 22:30`. Ujian unit sementara (/tmp) `gta_text.cpp`: 11
kes (token `~k~`, nama tak dikenali, tilde ganjil, aksara kawalan, ruang di hujung, teks ruang sahaja).
**CI 5ed44d8 lulus kali pertama** (18 Dis 09:50): PAWN 50200993181, SA-MP test 50200993272 (5 bot 0 gagal, server
197/197), iOS 50200993170 (unit gagal 0).

### Fungsi S11a ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| GameText RPC 73 (teras `world.cpp` + `gta_text.cpp`, jambatan `world_gta.cpp`) | siap (CI 5ed44d8), tunggu uji akhir | belum build (kod sama, jambatan game_mobile sama) | belum (F6) |
| Masa 29 + jam HUD 30 (pintu #42) + cuaca 152 + InitGame | siap (CI 5ed44d8), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| Skrin lebar 111 | siap (CI 5ed44d8), tunggu uji akhir | belum build (kod sama) | belum (F6) |
