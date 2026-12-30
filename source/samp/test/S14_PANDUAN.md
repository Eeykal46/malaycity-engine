# S14 Pickup + checkpoint + peta (22 Dis 2026)

Benda yang server SA-MP letak dalam dunia: pickup (senjata, nyawa, pintu masuk rumah, ...), checkpoint merah, checkpoint
lumba, ikon pada radar + peta, dan ketikan pemain atas peta. Semua guna sistem GTA sendiri macam SA-MP PC, tiada UI baru.

Kod: teras `source/samp/core/pickups.cpp` + `map_markers.cpp`, jambatan `source/samp/game_mobile/pickup_gta.cpp` +
`map_marker_gta.cpp`, pintu #50 (`CPickup::Update`), #51 (`PlaceRedMarker` peta jeda), #52 + #53 (`Interior_c`).

## Banding

| Benda | SA-MP PC | Client Android lama | Kita (S14) |
|---|---|---|---|
| Pickup | pickup GTA sebenar (jenis SA-MP = jenis GTA) | dilukis + disemak sendiri, 0.9 m, tiada hadiah | pickup GTA sebenar: berpusing, senjata / nyawa / armor diberi, hilang + muncul semula ikut jenis |
| Bilangan | id 0-4095, GTA 620 slot | sama | sama; yang tak dapat slot tunggu slot kosong (server strim ikut jarak, jarang sampai 620) |
| Model tiada / tiada kolisi | tanda soal 18631 | tanda soal | tanda soal |
| Sentuh (131) | terus, kemudian sekali setiap 105 frame selagi berdiri di atasnya (wiki: "every few seconds") | sekali setiap 15 frame | terus, kemudian sekali setiap 2.1 s (105 frame pada 50 fps), sama di semua peranti |
| Jenis 14 | dalam kenderaan sahaja | sama | sama |
| Senjata lain dalam slot sama | tekan TAB untuk tukar | - | butang tukar senjata GTA |
| Pickup rawak GTA (rumah berperabot, senjata pemain mati) | tiada | tiada | tiada (pintu #52 + #53, ped pemain lain tak jatuhkan senjata) |
| Checkpoint (107 / 37) | silinder merah + petak merah radar | sama | sama |
| Checkpoint lumba (38 / 39) | jenis 0-8 GTA + petak merah radar | sama | sama; jenis > 8 diabai |
| Masuk / keluar checkpoint | server kira dari kedudukan | sama | sama |
| Ikon peta (56 / 144) | 100 slot, 4 gaya, jenis 0 = petak berwarna | sama | sama |
| Ikon 1, 2, 4, 56, > 63 | peta jeda crash | jadi ikon duit 52 | jadi ikon duit 52 |
| Radar penuh | ikon tak muncul | tak muncul | blip pemain jauh dikorbankan dulu, kemudian dicuba setiap saat (telefon 250 slot) |
| Klik peta (119) | klik kanan atas peta jeda | penanda peta | penanda peta jeda; z = tanah + 2.0 macam PC (22.0 bila tempat tu jauh, belum dimuat) |

Log telefon: `CreatePickup: id N model M type T at (x, y, z)`, `PickUpPickup: id N (model M, type T): RPC 131 sent`,
`DestroyPickup: id N`, `SetCheckpoint: at (x, y, z) size S`, `DisableCheckpoint`, `SetRaceCheckpoint: type T at (...)`,
`SetPlayerMapIcon: slot N icon I at (...) color C, local`, `RemovePlayerMapIcon: slot N`, `ClickMap: waypoint placed at
(x, y, z): RPC 119 sent`, `radar: no free slot for a server marker, tried again every second`, `single player disabled:
pickups of furnished interiors (Interior_c::AddPickups, Exit)`. Setiap jenis mesej ditulis 40 kali sahaja setiap sambungan.

## Uji (`/s14`)

Telefon seorang cukup, berdiri di Grove Street (tempat spawn), pandang ke utara. Taip `/s14`. Semua jalan sendiri (kau
dipindah oleh server) kecuali langkah 24.

| Langkah | Patut nampak |
|---|---|
| 1 | 6 pickup berpusing di utara: rumah hijau, hati, Desert Eagle, beg duit, tanda soal, anak panah; nyawa kau 40; kereta Sultan putih di kanan |
| 2 | kau di atas rumah 5 saat: rumah tak hilang |
| 3 | kau di atas hati: nyawa penuh, bunyi, hati hilang |
| 4 | kau dapat Desert Eagle (10 butir), pickup hilang |
| 5-7 | beg duit hilang selepas disentuh, tak muncul semula |
| 8 | tanda soal kekal |
| 9-10 | kau dalam Sultan, dipindah ke anak panah: anak panah hilang + bunyi |
| 11-12 | mesej `pickups taken: house 2 atau 3, heart 1, gun 1, money bag 1, question mark 1, arrow 1`; rumah dah tiada |
| 13-17 | silinder merah 12 m di utara + petak merah di radar; mesej "the server sees you in the checkpoint"; silinder lebih kecil di timur laut; hilang |
| 18-21 | checkpoint lumba dengan anak panah ke timur, lepas tu garisan tamat 12 m di timur, lepas tu gelang di udara; hilang |
| 22-23 | radar: petak merah jambu di timur, hospital di barat laut, rumah, 2 ikon duit, tin semburan; satu silinder merah dekat; lepas tu rumah jadi lencana polis, petak hilang |
| 24 | **kau buat**: buka menu jeda, buka peta: semua ikon tadi ada; ketik satu tempat = penanda merah |
| 25 | tutup menu: selepas 5 saat kau dipindah ke tempat yang kau ketik |

Akhir: `[TEST S14] done`. Kalau pelik: pickup tak berpusing atau tak nampak, dapat duit / senjata yang server tak beri, ikon
hilang masa peta dibuka, tempat pindah tak sama dengan tempat diketik.

Di server awam: jalan masuk rumah / kedai (pickup), tempat kerja (checkpoint), `/gps` atau `/locate` (checkpoint / ikon),
lumba, admin klik peta untuk teleport.

## CI S14

- Ujian satu fasa: Actions > SA-MP test > Run workflow > phase = `s14` (4 minit); ujian penuh guna fail yang sama
  (`tools/net_test/phase/s14.client` + `s14.server`).
- Bot Test_D: game palsu tiru `CPickups` GTA (620 slot, semakan setiap 6 frame, nyawa / Desert Eagle diberi, jenis 2 / 3 / 14),
  silinder, checkpoint lumba, 250 slot radar; klik peta dua kali (dekat + jauh). Server kira setiap callback.
- Tanpa server ("Offline checks"): `tools/marker_check/marker_check.cpp`, 27 semakan (700 pickup serentak, radar penuh, id /
  jenis / kedudukan salah, paket pendek, id sama dicipta semula, nombor pickup lama, putus sambungan).

**CI 5912654 lulus** (22 Dis): PAWN 51025448756 (amx 17533615287), iOS 51025448615 (unit gagal 0, tiga unit bertampal baru, IPA
17533666356, dSYM 17532319123), uji satu fasa s14 51024582420 (lulus kali pertama), SA-MP test penuh 51031802977 (d557bbf: kod
sama, dua semakan S13 dibaiki sebab bergantung pada masa paparan nilai seretan; ujian penuh 5912654 gagal pada satu semakan
S13 tu sahaja).

## Fungsi S14 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Pickup (`pickups.cpp`, `pickup_gta.cpp`, pintu #50, #52, #53) | siap (CI 5912654), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
| Checkpoint + lumba, ikon peta, klik peta (`map_markers.cpp`, `map_marker_gta.cpp`, pintu #51) | siap (CI 5912654), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
