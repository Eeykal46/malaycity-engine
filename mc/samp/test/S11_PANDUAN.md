# Panduan uji S11: teks skrin + TextDraw

Keputusan user 16 Dis: uji telefon sekali di hujung (server SA-MP awam besar); panduan ni untuk ujian akhir + rujukan.
Server ujian laptop (`mc_test`): konsol `phase S11b`, notis masuk `CONNECTED · MALAYCITY TEST S11b`.

S11 dipecah tiga (kerja separuh-separuh): **S11a** GameText, masa, jam HUD, cuaca, skrin lebar (18 Dis pagi);
**S11b** TextDraw papar / sorok / tukar teks (18 Dis, fon 0-4); **S11c** pilih + klik TextDraw (butang ESC, demo UI
dulu) + model preview fon 5 (belum).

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

## S11b: TextDraw papar / sorok / tukar teks (18 Dis 2026)

| Benda | R5 (PC) | Client Android lama | Kita (S11b) |
|---|---|---|---|
| PlayerShowTextDraw (RPC 134) | 2304 slot (global 0-2047, pemain id + 2048); id sama = ganti | sama (id disemak) | sama. Format open.mp NetCode: bendera kotak / kiri / kanan / tengah / proporsional, saiz huruf, warna ABGR, saiz teks, kotak, bayang, garis, latar, fon, kedudukan 640 x 448, model, putaran, zum, warna kenderaan, teks |
| PlayerHideTextDraw (135) | textdraw dibuang | sama | sama |
| PlayerTextDrawSetString (105) | teks baru; fon 4 = tekstur dimuat semula | sama | sama; hanya textdraw yang dipapar |
| Teks | 800 aksara atau lebih = kosong; tilde ganjil = `Error: unmatched tilde` | ruang hujung dibuang, `~k~` jadi label, tilde ganjil dibaiki | 800+ = kosong (R5); fon 0-3 dibersih macam client lama (sama dengan GameText S11a): `~k~~PED_FIREWEAPON~` jadi `(FIRE)`, tilde ganjil jadi ruang, ruang hujung dibuang |
| Fon 0-3 | CFont: skala lebar w / 640 x huruf_w, tinggi h / 448 x huruf_h x 0.5; kedudukan x w / 640, y h / 448; orientasi kanan > tengah > kiri; wrap = saiz teks x, centre = saiz teks y (kedua-dua ikut lebar skrin); kotak = latar CFont; garis kalau ada, kalau tidak bayang | sama, tapi skala satu nilai | sama dengan R5 (CFont mudah alih: skala lebar + tinggi berasingan lewat kelas terbitan, bukan hook) |
| Fon 4 (sprite) | `txd:tekstur` (< 64 aksara, tiada `/` `\`) dari TXD PC, CSprite2d warna huruf | cari nama dalam pangkalan tekstur (banyak cubaan) | pangkalan tekstur mudah alih `txd` (TXD PC models/txd), `samp`, `mobile`, `gta3`, `gta_int`, `menu`, `player`, `cutscene`, nama induk = txd (tekstur nama sama dalam beberapa TXD); tiada = tiada lukisan |
| Fon 5 (model) | gambar model 3D | snapshot | **S11c** (belum dilukis, log sahaja) |
| Papan skor | textdraw tak dilukis bila papan skor dibuka | tiada | sama (senarai pemain TAB dibuka = textdraw tersorok) |

- Dilukis dalam pintu 2D #2 (`mc_samp_draw_2d`) lepas nametag, sebelum `CFont::RenderFontBuffer`: textdraw di atas HUD,
  butang sentuh dan GameText. Turutan id macam R5; teks CFont dibuffer, kotak + sprite terus (lapisan sama dengan PC).
- Bukan R5: penjajaran kanan guna `SetRightJustifyWrap(0)` (PC guna nilai sisa HUD GTA): kotak teks kanan bermula dari
  tepi kiri skrin, teks tak dibalut.
- Log telefon: `TextDraw show: global textdraw N, font F at (X, Y), letter ..., text size ..., align ..., box on|off
  (RRGGBBAA), shadow S, outline O, proportional P, selectable 0|1, color ..., background ..., text "..."` (+ `(cleaned
  like the old client)` / `(text N chars: 800 or more, shown empty like SA-MP)` / `, sprite txd "T" texture "X"`),
  `TextDraw hide: ...`, `TextDraw set string: ...: "..."`, `TextDraw sprite N: "txd:tekstur" found (texture database
  D)` atau `not found ...`. Setiap jenis 60 kali sahaja setiap sambungan (meter laju tukar teks kerap).

### Uji (`/s11b`, lepas S11a)

Telefon seorang cukup, tengok sahaja. Taip `/s11b`. Hijau `[TEST S11B] /s11b received: the textdraw test starts`. Satu
langkah setiap 2.5 s:

| Langkah | Telefon patut nampak |
|---|---|
| 1 | tengah skrin: `S11B global text` putih (`global` merah) dengan garis hitam, dalam kotak gelap |
| 2 | atas kanan: `player TD right` biru dengan bayang (fon tajuk GTA), `TD` hijau |
| 3 | teks tengah jadi dua baris: `S11B updated` / `second line` |
| 4 | bawah kiri: segi empat merah jambu (sprite `LD_SPAC:white`) |
| 5 | teks atas kanan: `Press (FIRE) to fire` |
| 6 | teks tengah hilang (900 aksara = kosong macam SA-MP), kotak pun hilang |
| 7 | teks atas kanan + tengah disorok, segi empat merah jambu tinggal |
| 8 | tiada textdraw |

Akhir: hijau `[TEST S11B] done`.

Ujian akhir server awam: skrin log masuk / daftar textdraw (latar penuh, logo sprite, kotak), meter laju, wang, jam,
HUD server, nama zon. Banding dengan pemain PC: kedudukan, saiz huruf, kotak, warna.

Kalau pelik: textdraw tiada (log tiada `TextDraw show` = server belum hantar; ada tapi skrin kosong = hantar log +
gambar); sprite tiada (log `not found in the texture databases` = nama tekstur lain dalam pangkalan mudah alih: hantar
log nama `txd:tekstur`); saiz / kedudukan lain dari PC (hantar gambar kedua-dua telefon + PC kalau boleh).

### CI

Test_D taip `/s11b`: game palsu panggil `textdraw_layout` teras (fungsi tulen sama dengan telefon) untuk skrin 1280 x
720 dan log susun atur setiap textdraw dipapar / bertukar: tajuk fon 1 skala `1.00 x 1.61` di `(640.0, 321.4)` centre
`400.0`; textdraw pemain id 2048 fon 3 skala `0.80 x 1.29` di `(1200.0, 160.7)` wrap `200.0` orientasi 2 (kanan);
sprite `(100.0, 482.1)-(228.0, 585.0)`. Teras log semua medan RPC 134 (warna RRGGBBAA macam PAWN), tukar teks,
pembersihan `(FIRE)`, teks 900 aksara kosong, sorok. Lukisan CFont / CSprite2d + tekstur sebenar (`textdraw_gta.cpp`)
= jambatan iOS (dibina CI iOS), disahkan masa uji akhir.
**CI 60091cc lulus kali pertama** (18 Dis 11:04): PAWN 50211034589, SA-MP test 50211034371, iOS 50211034387 (IPA
17189515059).

### Fungsi S11b ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| TextDraw 134 / 135 / 105 (teras `textdraws.cpp`, susun atur `textdraw_layout`) | siap (CI 60091cc), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| Lukis fon 0-3 + kotak + sprite fon 4 (jambatan `textdraw_gta.cpp`, pintu #2) | siap (CI 60091cc), tunggu uji akhir | belum build (kod sama) | belum (F6) |
