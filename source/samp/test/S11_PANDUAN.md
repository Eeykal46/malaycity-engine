# Panduan uji S11: teks skrin + TextDraw

Keputusan user 16 Dis: uji telefon sekali di hujung (server SA-MP awam besar); panduan ni untuk ujian akhir + rujukan.
Server ujian laptop (`mc_test`): konsol `phase S11d`, notis masuk `CONNECTED · MALAYCITY TEST S11d`.

S11 dipecah (kerja separuh-separuh): **S11a** GameText, masa, jam HUD, cuaca, skrin lebar (18 Dis pagi); **S11b**
TextDraw papar / sorok / tukar teks (18 Dis, fon 0-4); **S11c** pilih + klik TextDraw + ESC (18 Dis, gaya C2 pilihan
user); **S11d** model preview fon 5 (18 Dis petang).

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
- Jam HUD: tak tersambung / SA-MP OFF = jam GTA biasa. Pintu #42 (`source/doors/README.md`).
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
| Fon 5 (model) | gambar model 3D | snapshot | **S11d** (bahagian S11d di bawah; boleh diketik sejak S11c) |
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

## S11c: pilih + klik TextDraw, ESC (18 Dis 2026)

UI gaya **C2** pilihan user (demo `tools/demo/demo_tdselect.py C2`, 18 Dis 13:39 + 13:51 "ya c2"): **tiada notis**;
kekunci **ESC** dalam panel kekunci kiri selepas TAB (susunan app lama), cincin merah + LED laju, ada masa mod pilih
sahaja. ESC muncul bila panel dibuka dengan butang panel (ikon cip); kalau panel memang terbuka, ESC terus ada.

| Benda | R5 (PC) | Client Android lama | Kita (S11c) |
|---|---|---|---|
| SelectTextDraw (RPC 83 server -> client: bit hidup + u32 warna RGBA) | kursor tetikus, HUD GTA disorok setiap frame, warna diterbalik jadi ABGR | HUD sorok, pemain dibekukan (TogglePlayerControllable) | HUD + radar sorok, kawalan pemain + butang sentuh GTA disorok lewat bit sendiri `DisablePlayerControls` 0x8000 (bukan bit skrip 0x20 TogglePlayerControllable: keadaan beku server tak terusik, tiada MakePlayerSafe); mcui lapisan telus `#tds` ambil sentuhan (native modal) |
| Hover | semua textdraw boleh pilih yang mengandungi kursor dapat warna hover | satu sahaja (id terbesar), hover lama tak dibuang (hover basi) | macam R5: semua yang mengandungi jari, warna hover ganti warna huruf (teks + sprite) |
| Klik (83 client -> server: u16 id) | butang kiri dilepas atas textdraw = id terbesar | jari diangkat = id | jari diangkat = id terbesar di bawah jari; tempat kosong = tiada apa dihantar |
| Kotak boleh pilih | fon 0-3: kiri x .. saiz teks x; tengah: lebar saiz teks y, tinggi saiz teks x; kanan: x - (saiz x - x) .. x; tinggi saiz teks y; teks kosong tiada. Fon 4 / 5: (x, y) .. (x + saiz). Int, kiri <= x < kanan | sama (float) | sama dengan R5 (`textdraw_hit_rect`, int) |
| ESC | ESC = batal: 65535 dihantar, hover buang | butang ESC panel sentiasa ada, hantar 65535 walaupun mod pilih mati (OnPlayerClickTextDraw palsu) | ESC dalam panel masa mod pilih sahaja, hantar 65535 sekali |
| CancelSelectTextDraw (83 mati) | Disable: 65535 SENTIASA dihantar (server dapat OnPlayerClickTextDraw INVALID_TEXT_DRAW) | 65535 dihantar | sama dengan R5 |
| Putus / gmx | mod pilih kekal sampai ESC | - | mod pilih mati terus (HUD + kawalan pulih), tiada 65535 |
| Panel kekunci | - | panel nampak sejak masuk game | biasa: spawn + hidup sahaja; masa mod pilih: nampak walaupun belum spawn / skrin pilih kelas |
| Chat | T masih boleh | chat ImGui biasa | ketik teks log chat = buka bar chat (kawasan sama macam biasa) |

- Sentuhan: jari pertama sahaja (jari kedua diabaikan); gerak dihantar paling kerap sekali setiap frame.
- Dialog / senarai pemain / bar chat dibuka masa mod pilih: UI tu di atas (panel kekunci tersorok sementara), tutup =
  kembali ke mod pilih.
- Log telefon: `TextDraw select: on (server SelectTextDraw), hover colour RRGGBBAA: ...`, `TextDraw select mode: GTA
  HUD, radar and touch controls hidden ...`, `TextDraw touch down at (X, Y) on WxH: global textdraw N (hover colour)` /
  `no selectable textdraw`, `TextDraw touch moved ...` (bila textdraw bawah jari bertukar), `TextDraw click: global
  textdraw N tapped at (X, Y), RPC 83 sent (server OnPlayerClickTextDraw)` (textdraw pemain: `player textdraw N (id
  M)` + `OnPlayerClickPlayerTextDraw`), `TextDraw tap at (X, Y): no selectable textdraw there, nothing sent`,
  `TextDraw select: cancelled with ESC (key panel): cancel 65535 sent ...`, `TextDraw select: off (server
  CancelSelectTextDraw): cancel 65535 sent like SA-MP ...`, `TextDraw select mode ended: GTA touch controls back, HUD
  back`. Sentuhan + klik 60 kali sahaja setiap sambungan.

### Uji (`/s11c`, lepas S11b)

Telefon seorang cukup. Taip `/s11c`. Hijau `[TEST S11C] /s11c received: the textdraw select test starts`. Setiap
langkah ketik tunggu sampai 30 s (betul = hijau `[TEST S11C] you tapped ...`, terus langkah seterusnya):

| Langkah | Buat | Patut jadi |
|---|---|---|
| 1 | ketik **LOGIN** (tengah) | HUD GTA (wang, senjata) + radar + butang sentuh GTA hilang, tiada notis; jari atas LOGIN = LOGIN biru muda; angkat = `you tapped LOGIN` |
| 2 | ketik **QUIT** (bawah LOGIN) | `you tapped QUIT` |
| 3 | ketik **segi empat merah jambu** kecil (kanan) | `you tapped the pink square` (textdraw pemain) |
| 4 | ketik **RIGHT** (kanan atas) | `you tapped RIGHT` (kawasan ketik R5: kiri teks sedikit, sampai hujung kanan teks) |
| 5 | ketik **panel gelap** di tepi butang (bukan atas butang) | `you tapped PANEL` (atas butang = butang menang, id lebih besar) |
| 6 | letak jari atas LOGIN, gelongsor ke QUIT (warna biru ikut jari), angkat di tempat kosong | tiada klik (6 s, langkah 7 sendiri) |
| 7 | buka panel kekunci (butang ikon cip), tekan **ESC** | ESC hilang, butang GTA + HUD kembali, `cancel received (INVALID_TEXT_DRAW)` |
| 8 | tunggu | mod pilih hidup semula (hover merah), ESC kembali dalam panel |
| 9 | tunggu | server batal sendiri: ESC hilang, butang GTA kembali, `cancel received` |
| 10 | ketik LOGIN | tiada apa (mod pilih mati) |
| 11 | - | semua textdraw S11c hilang |

Akhir: hijau `[TEST S11C] done`.

Ujian akhir server awam: skrin log masuk / daftar textdraw (LOGIN / REGISTER, butang anak panah pilih skin, menu kedai
/ inventori / telefon textdraw). Banding dengan PC: warna hover, kawasan ketik, ESC tutup menu (server yang tutup menu
bila OnPlayerClickTextDraw INVALID_TEXT_DRAW).

Kalau pelik: ketik tiada kesan (log `TextDraw tap at ...: no selectable textdraw there` = jari di luar kotak R5: hantar
gambar + log; log tiada langsung = lapisan sentuh tak dapat sentuhan, hantar log + video skrin); ESC tiada (panel
tertutup: tekan butang ikon cip dulu); butang GTA tak kembali lepas ESC (hantar log `TextDraw select mode ended`).

### CI

Test_D taip `/s11c` (game palsu 1280 x 720): log kotak boleh pilih R5 setiap textdraw boleh pilih (`FAKE textdraw N
selectable rect 1280x720: (L, T)-(R, B)`: panel `(400, 289)-(880, 529)`, LOGIN tengah `(520, 321)-(760, 361)`, QUIT kiri
`(520, 385)-(760, 417)`, RIGHT kanan `(1120, 160)-(1200, 200)`, segi empat id 2048 `(1000, 482)-(1080, 546)`; sama
dengan kiraan tangan dari asm R5), lalu ketik lapisan mcui macam telefon (`tdtap:x:y` = `td_touch` tekan + angkat dalam
unit 640 x 448): 5 klik sampai server ikut langkah (LOGIN, QUIT, textdraw pemain = OnPlayerClickPlayerTextDraw,
RIGHT, PANEL), gelongsor + angkat di tempat kosong = tiada klik, ESC = `td_cancel` = 65535, server hidupkan semula +
CancelSelectTextDraw = client balas 65535 sendiri (R5), ketik masa mod pilih mati = diabaikan. Server: setiap klik
tepat sekali, 2 INVALID_TEXT_DRAW, tiada klik masa gelongsor / mod pilih mati. mcui: `tools/demo/check_tdselect.py`
(mcui sebenar = demo C2 piksel sama 5 keadaan, beza 0.000; 21 semakan tingkah laku dengan native palsu: modal, ESC,
td_touch, jari kedua, chat, dialog, skrin pilih kelas, putus).
**CI f36e234 lulus kali pertama** (18 Dis 14:40): PAWN 50238492696, SA-MP test 50238492769 (server S11c 11 / 11
semakan), iOS 50238492772 (IPA 17200368669).

### Fungsi S11c ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| RPC 83 dua arah, kotak boleh pilih R5, hover, klik, ESC, batal server (teras `textdraws.cpp`) | siap (CI f36e234), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| Warna hover dilukis + HUD / kawalan GTA disorok masa mod pilih (jambatan `textdraw_gta.cpp` + `player_gta.cpp`) | siap (CI f36e234), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| UI C2: lapisan sentuh `#tds`, ESC dalam panel kekunci (mcui `index.html`, native setModal) | siap (CI f36e234 + check_tdselect), tunggu uji akhir | belum (WebView Android: setModal perlu ada) | belum (F6) |

## S11d: model preview fon 5 (18 Dis 2026)

Tiada UI baru (gambar model = textdraw server). `TextDrawSetPreviewModel` / `SetPreviewRot` / `SetPreviewVehCol` ialah
medan dalam RPC papar 134 (model i16, putaran x / y / z, zum, warna kenderaan 1 / 2), jadi server ubah = papar semula.

| Benda | R5 (PC) | Client Android lama | Kita (S11d) |
|---|---|---|---|
| Bila dilukis | dalam Draw textdraw, bila slot tekstur -1 | sekali sahaja (gagal = tak dicuba lagi) | pintu #1 (awal `CGame::Process`, sebelum kamera utama), 4 setiap frame, gagal sementara dicuba lagi setiap ~2 s |
| Pilih jenis | ped (maklumat model ped) / 400-611 kenderaan / 321-373 atau 615+ objek (tiada maklumat = 18631) / lain = tiada gambar | ped / 400-611 + 12500-12799 / lain semua objek (tiada maklumat = 18631) | sama dengan R5 (`textdraw_preview_plan` teras, diuji unit 20 kes) |
| Tukar model | gerabak 570 = enjin 538, 569 = 537; objek 1373 / 3118 / 3552 / 3553 = 18631 | - | sama dengan R5 |
| Babak | kamera RW (0, 0, 50) pandang -y, klip 0.01-300, tingkap 0.5, cahaya ambien putih | sama | sama |
| Ped | (0, zum x -2.25, 50.05; skin 162 50.15), animasi berdiri 100 | sama | sama (ped GTA sementara, tak masuk dunia) |
| Kenderaan | y = (-1 - 2 x jejari) x zum, bot -5.5 - 2.5 x jejari (tanpa zum), warna kalau kedua-dua bukan -1 | sama | sama (kenderaan GTA sementara, tak masuk dunia) |
| Objek | (-pusat x, (-0.1 - 2.25 x jejari) x zum, 50 - pusat z), 18631 pusing z 180 | sama | sama |
| Tekstur | 256 x 256 A8R8G8B8 (latar alfa 0 = telus) | 256 x 256 RGB565 (tiada alfa: latar telus jadi warna penuh) | 256 x 256 RGBA (latar alfa 0 = telus macam PC), satu penimbal kedalaman dikongsi |
| Had | 200 slot dikongsi sprite + model | 200 | 100 gambar model (~0.5 MB memori grafik setiap satu); lebih = tunggu yang lain dibuang |
| Tukar teks (105) | fon 5 kekal gambar sama | - | sama dengan R5 (tiada lukisan semula) |
| Model tiada (18631 = objek SA-MP) | tanda soal 18631 | 18631 | 18631 belum ada sampai **S12** (objek SA-MP): tiada gambar dulu |

- Gambar dilukis macam sprite fon 4 (warna huruf = warna darab, hover S11c pun kena), v terbalik (tekstur sasaran GL).
- Kolam ped / kenderaan penuh: tiada ped / kenderaan dicipta (GTA crash kalau cipta masa penuh), cuba lagi ~2 s.
- Log telefon: `TextDraw show: global textdraw N ..., font 5 ..., model M preview: rotation (x, y, z), zoom Z, vehicle
  colours A / B`, `TextDraw model preview: scene ready (...)` (sekali), `TextDraw N model preview: ped model 105
  (rotation ..., zoom ..., colours ..., background RRGGBBAA) rendered 256x256` atau `... : <sebab>, nothing drawn` /
  `model 74: SA-MP draws no preview for this model id`. 60 baris pertama sahaja (lepas tu setiap 100).

### Uji (`/s11d`, lepas S11c)

Telefon seorang cukup. Taip `/s11d`. Hijau `[TEST S11D] /s11d received: the model preview test starts`. Tengok sahaja,
satu langkah setiap 3 s:

| Langkah | Patut nampak |
|---|---|
| 1 | kiri: lelaki Grove Street (skin 105, baju hijau) atas segi empat kelabu gelap, badan condong sikit |
| 2 | tengah: Infernus merah + putih atas segi empat biru gelap, dari depan-kiri atas |
| 3 | kanan: senapang M4 **tanpa** segi empat di belakang (latar telus: nampak dunia game di belakang) |
| 4 | tengah jadi Sultan hitam, sedikit lebih besar (zum 0.8) |
| 5 | tengah jadi kepala keretapi (SA-MP lukis gerabak 570 sebagai enjin 538) |
| 6 | tengah jadi bot Speeder, seluruh bot muat |
| 7 | lelaki kiri pusing: nampak belakang dia |
| 8 | kanan kosong (model 74 tiada: SA-MP pun tak lukis apa-apa) |
| 9 | kanan masih kosong (SA-MP tunjuk objek tanda soal 18631: objek SA-MP datang dalam S12) |
| 10 | kiri tak berubah (tukar teks textdraw gambar = gambar kekal, macam SA-MP) |
| 11 | tengah hilang |
| 12 | semua gambar hilang |

Akhir: hijau `[TEST S11D] done`.

Ujian akhir server awam: menu pilih skin / kenderaan / kedai baju (mSelection, inventori), gambar kenderaan di
pengedar kereta, ikon senjata. Banding dengan PC: sudut, saiz, warna kenderaan, latar telus.

Kalau pelik: gambar terbalik atas-bawah (hantar gambar skrin: v terbalik salah untuk telefon tu), latar hitam padahal
patut telus (hantar log `scene ready` + gambar), gambar gelap sangat / terang sangat (cahaya: hantar gambar), gambar
kosong (hantar log `model preview:` baris dengan sebab), game tersangkut sekejap bila menu banyak gambar dibuka (model
dimuat serentak, 4 gambar setiap frame: hantar video + log).

### CI

Test_D taip `/s11d` (game palsu tiada RenderWare): game palsu log kotak gambar 1280 x 720 (`FAKE textdraw N layout
1280x720: model preview rect (L, T)-(R, B)`: ped `(80.0, 225.0)-(320.0, 466.1)`, kenderaan `(400.0, 225.0)-(720.0,
466.1)`, objek id 2048 `(800.0, 225.0)-(1040.0, 466.1)`) + pelan pemetaan R5 teras setiap papar (`FAKE textdraw N model
preview plan: ped model 105, rotation (-16.0, 0.0, -55.0), zoom 1.00, colours -1 / -1`, Infernus 3 / 1, M4 latar
00000000, Sultan zum 0.80 warna 0 / 1, `vehicle model 538: train carriage 570 drawn as engine 538 like SA-MP`, bot 452,
ped putaran 180, `none model 74`, `none model 18631: ... has no model info (SAMP.ide)`), tepat 9 pelan (tukar teks fon
5 tiada pelan baru, macam R5 SetText). Game palsu: ped = id 0-311 tanpa 74, model >= 18000 tiada. Lukisan sebenar
(RenderWare, GL) hanya di telefon: disahkan masa uji akhir.
**CI 51ac8d2 lulus kali pertama** (18 Dis 17:10): PAWN 50259362190, SA-MP test 50259361877 (CI tempatan: 1714 semakan,
S11d 15 client + 3 server + tepat 9 pelan), iOS 50259361819 (IPA 17209573106, `model_preview_gta.cpp` dikompil tanpa
amaran).

### Fungsi S11d ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Pelan gambar model R5 (teras `textdraws.cpp` `textdraw_preview_plan`), fon 5 kekal bila tukar teks | siap (CI 51ac8d2), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| Lukis model ke tekstur RGBA 256 x 256 (jambatan `model_preview_gta.cpp`), jadual + lukis sprite v terbalik (`textdraw_gta.cpp`) | siap (CI 51ac8d2: dikompil), tunggu uji akhir | belum build (kod sama; GLES sama) | belum (F6: PC ada D3D / GL lain) |
