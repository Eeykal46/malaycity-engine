# S15 Zon geng + label 3D + sempadan dunia (23 Dis 2026)

Tiga benda yang hampir semua server SA-MP guna: kawasan geng berwarna di radar dan peta, tulisan 3D dalam dunia (pintu
rumah, kedai, ATM, plat kereta, nama kerja), dan sempadan yang pemain tak boleh lepasi (DM, battle royale). Tiada UI baru:
semua ni kandungan server, rupa ikut SA-MP PC.

Kod: teras `source/samp/core/gang_zones.cpp`, `labels.cpp`, `world_bounds.cpp` + susun atur teks `nametags.cpp`
(`label_layout`), jambatan `source/samp/game_mobile/gang_zone_gta.cpp`, `nametags_gta.cpp` (`draw_labels`),
`world_bounds_gta.cpp`, pintu #138 (`CRadar::DrawRadarGangOverlay`).

## Banding

| Benda | SA-MP PC | Client Android lama | Kita (S15) |
|---|---|---|---|
| Zon (108) | id 0-1023, atas gambar radar + peta jeda | sama | sama; id salah diabai (PC rosakkan memori), zon terbalik dibetulkan |
| Tepi zon | potongan GTA: sebahagian zon hilang pada sesetengah sudut | koordinat dibundar supaya jarang jadi | dipotong sendiri: tepat pada semua sudut |
| Kelip (121 / 85) | semua zon serentak, tukar warna setiap 0.5 saat | sama | sama |
| Banyak zon | satu panggilan lukis setiap zon | sama | 64 zon satu panggilan |
| Radar pudar | - | zon tak ikut pudar | zon ikut pudar bersama radar |
| Label (36 / 58) | 2048 (label pemain = 1024 + id), kod warna, banyak baris, tengah | sama | sama |
| Saiz tulisan | fon kecil PC | besar sikit | sama dengan nametag (9.5 px skrin 390) |
| Garis hitam + telus | garis hitam hanya bila warna label tak telus | warna sentiasa penuh, sentiasa ada garis | macam PC |
| Jarak lukis | dari kamera | dari pemain | macam PC |
| Dilekat pada pemain | atas kepala, naik ikut jarak; pada diri sendiri tak nampak | atas kepala, tinggi tetap | macam PC |
| Dilekat pada kenderaan | tempat ikut badan kenderaan bila dia berpusing | tak ikut pusingan | macam PC |
| Di belakang dinding | sorok kalau skrip minta (testLOS) | sama, disemak setiap 0.15 saat | sama, disemak setiap 0.15 saat |
| `~k~` dalam label | nama kekunci PC | nama butang | nama butang, contoh `(YES)` |
| Sempadan (17) | melompat balik ke dalam, senjata jadi tangan kosong, mesej "Stay within the world boundries" | ditolak tanpa lompat (tak berkesan masa berjalan) | macam PC; kalau tak boleh lompat (membidik) diangkat terus selepas setengah saat |
| Sempadan masa memandu | kereta ditolak balik | sama | sama (keretapi: mesej sahaja) |
| Dalam bangunan | sempadan tak dikuatkuasa | sama | sama |

Ejaan "boundries" memang ejaan asal SA-MP, bukan salah kita.

Log telefon: `GangZoneShow: zone N (x, y) to (x, y) color RRGGBBAA`, `GangZoneHide`, `GangZoneFlash: zone N between A and B`,
`GangZoneStopFlash`, `Create3DTextLabel: label N on player / vehicle P at (x, y, z) color C distance D LOS: "teks"`, `3D text
label N "teks" drawn: D m away, screen x, y` (sekali setiap label), `Delete3DTextLabel`, `SetPlayerWorldBounds: x A to B, y C
to D`, `world bounds: player at (x, y) is outside, pushed back`. Setiap jenis mesej ditulis 40 kali sahaja setiap sambungan
(sempadan 20).

## Uji (`/s15`)

Telefon seorang cukup, berdiri di Grove Street (tempat spawn), pandang ke utara. Taip `/s15`. Semua jalan sendiri (~65 saat);
langkah 12 dan 15 kau boleh cuba sendiri.

| Langkah | Patut nampak |
|---|---|
| 1 | radar: petak hijau besar keliling kau, biru muda di barat, merah kecil di timur laut. Buka menu jeda > peta: petak yang sama |
| 2 | petak hijau berkelip merah, dua kali sesaat |
| 3 | hijau berhenti berkelip, biru hilang, merah jadi putih |
| 4 | semua petak hilang |
| 5 | tulisan di utara: tengah tiga baris (biru, putih, hijau), kiri `Press (YES) here`, kanan separuh telus tanpa garis hitam. Label merah 14 m di depan hanya nampak bila kau dekat 5 m |
| 6 | tulisan tengah bertukar: merah, lepas tu putih |
| 7 | dinding muncul: `seen through the wall` nampak, `behind the wall` tak nampak |
| 8 | dinding hilang: dua-dua nampak |
| 9 | tulisan atas Sultan putih (kanan), atas MC_Walker kalau dia ada, `player label` di kiri. Label pada diri kau tak nampak |
| 10 | Sultan dialih, tulisannya ikut |
| 11 | semua tulisan hilang |
| 12 | **kau cuba** (8 saat): lari ke mana-mana arah; lepas 4 m kau melompat balik ke dalam, senjata hilang dari tangan, tulisan "Stay within the world boundries" di tengah skrin |
| 13 | kau diletak 3 m di luar: tercampak balik ke barat |
| 15 | **kau pandu** (8 saat): Sultan ke timur; lepas 10 m kereta ditolak balik |
| 16 | tiada sempadan: kau kekal 15 m di timur |

Akhir: `[TEST S15] done`. Kalau pelik: petak keluar dari bulatan radar, petak tak sama tempat antara radar dan peta, tulisan
bergegar atau nampak di belakang kamera, kau boleh lepas sempadan, atau tercampak terlalu tinggi (dalam PC pun hilang sikit
nyawa bila mendarat).

Di server awam: kawasan geng di radar, tulisan rumah / kedai / ATM, `/plate` atau nama kerja atas kepala, arena DM.

## CI S15

- Ujian satu fasa: Actions > SA-MP test > Run workflow > phase = `s15` (4 minit); ujian penuh guna fail yang sama
  (`tools/net_test/phase/s15.client` + `s15.walker` + `s15.server`). Dua bot: Test_D dan MC_Walker, setiap satu nampak label
  pada yang lain (langkah 9 dan 10) dan tak nampak label pada diri sendiri.
- Bot Test_D: kamera palsu + dinding palsu (garis pandang), kenderaan berpusing (label ikut), game palsu bergerak ikut laju
  yang teras beri. Server semak kedudukan pemain dan Sultan lepas ditolak.
- Tanpa server ("Offline checks"): `tools/label_check/label_check.cpp`, 46 semakan (20 000 zon rawak pada radar yang berpusing
  lawan kiraan luas baris demi baris, id / nombor / paket salah, lekatan, garis pandang, susun atur + kod warna, peraturan
  sempadan).
- Rupa tulisan: `tools/nametag_check` boleh lukis label (`label x y RRGGBBAA teks`, `|` = baris baru).
- Zon di radar + peta: `tools/zone_check/run.sh <folder>` jalankan jambatan sebenar `gang_zone_gta.cpp` di mesin pembangun dan banding
  setiap piksel dengan rujukan (1000 zon radar berpusing, 400 zon radar pudar, zon sebesar dunia, 1024 zon peta jeda).

**CI b662f9e lulus** (23 Dis): PAWN 51215253330 (amx 17614345076), SA-MP test penuh 51215253314 (job `fuzz` juga), satu fasa
s15 dengan dua bot 51216037972, sama dengan pengesan memori 51216052518 (address) dan thread 51216067558 (f58a126, kod client
sama), iOS 51209226333 pada b84c5e6 (kod app sama, lepas tu hanya skrip ujian + alat berubah; unit gagal 0, Radar.cpp bertampal,
IPA 17610608191, dSYM 17611810658). Ujian penuh 5877cf4 dan b84c5e6 gagal satu semakan yang sama, label pada MC_Walker: mula-mula
labelnya hanya 5 m, lepas tu bot itu berdiri di belakang kamera Test_D. Dua-dua memang betul tak dilukis; skrip ujian yang
dibaiki, bukan client.

## Tulisan lebih laju

Garis hitam sekarang siap dalam gambar fon (dulu setiap aksara dilukis 7 kali, sekarang 2 kali) dan jarak antara dua aksara
diingat. Nametag, gelembung chat dan label guna kod yang sama; rupa nametag dibanding piksel demi piksel dengan yang lama:
beza paling besar 2 daripada 255.

## Fungsi S15 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Zon geng (`gang_zones.cpp`, `gang_zone_gta.cpp`, pintu #138) | siap (CI b662f9e), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
| Label 3D (`labels.cpp`, `nametags_gta.cpp`) | siap (CI b662f9e), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| Sempadan dunia (`world_bounds.cpp`, `world_bounds_gta.cpp`) | siap (CI b662f9e), tunggu uji akhir | belum build (kod sama) | belum (F6) |
