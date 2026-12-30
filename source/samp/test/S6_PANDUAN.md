# Panduan uji S6: kenderaan (S6a + S6b + S6c)

Server ujian sama dengan S3-S5 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777, NPC `MC_Walker` dengan
`maxnpc 1` + folder `npcmodes`). Gamemode `mc_test` kini fasa **S6c**: konsol tulis `phase S6c`, pulau telefon
`MALAYCITY TEST S6c`, garis debug bawah skrin `MALAYCITY SA-MP S6c`. Uji S6a (`/s6`) dulu, lepas tu S6b (`/s6b`),
lepas tu S6c (`/s6c`, butang G).

Beri user **satu langkah setiap mesej** (tunggu dia kata siap).

S6 dibuat separuh-separuh. **S6a (batch ni, 14 Dis 2026)**: kenderaan server + kau sendiri dalam kenderaan.
- **Kenderaan server muncul / hilang** ikut strim (RPC 164 / 165): model, kedudukan, sudut, warna 0-127, nyawa,
  interior. Pengurus kereta GTA tak buang kenderaan server. Belum: warna 128-255 + komponen + paintjob + siren (S8),
  kerosakan pintu / panel / lampu / tayar (S7), keretapi + trem (S8, belum dicipta langsung).
- **Naik sendiri** (butang kereta GTA, animasi buka pintu): telefon hantar RPC 26 bila mula naik, server panggil
  `OnPlayerEnterVehicle`. **Keluar sendiri** (butang kereta): RPC 154, server panggil `OnPlayerExitVehicle`.
- **Sync pemandu** (paket 200): kedudukan, putaran, laju, nyawa kenderaan, nyawa + perisai kau, senjata, kekunci
  (minyak, brek / undur, brek tangan, hon, tembak, masuk / keluar), siren, gear kapal terbang, condong motosikal.
  **Sync penumpang** (paket 211): kerusi, kedudukan, nyawa, perisai, senjata, kekunci.
- **Arahan server**: `SetVehiclePos` (159), `SetVehicleZAngle` (160), `SetVehicleHealth` (147), `SetVehicleVelocity` /
  `SetVehicleAngularVelocity` (91, kenderaan yang kau naiki), `PutPlayerInVehicle` (70: terus duduk, tiada animasi),
  `RemovePlayerFromVehicle` (71: keluar dengan animasi; tiada RPC 154 jadi `OnPlayerExitVehicle` tak dipanggil, sama
  SA-MP PC).
- **Pemain sendiri dikeluarkan serta-merta** (sama SA-MP PC): `SetPlayerPos` / `SetPlayerPosFindZ` semasa dalam
  kenderaan (ke kedudukan baru), `SpawnPlayer` (keluar dulu baru spawn), `ClearAnimations` (ped di pintu). Dulu
  (S2-S5) diabaikan.
- Baiki S5c: butang tembak tak lagi dipaksa nampak bila telefon baca kekunci (contoh masa bergari).

**S6b (batch kedua, 14 Dis 2026)**: pemain lain dalam kenderaan (ikut client R5 / client Android lama
`CRemotePlayer`).
- **Sync pemandu 200 diterima**: ped pemain lain terus duduk tempat pemandu (tiada animasi, macam SA-MP PC bila
  pemain masuk strim sambil memandu), kenderaan ikut sync: laju dari sync setiap paket + tolakan kecil ke kedudukan
  sync (lompat terus bila jauh: lebih 8 m mendatar, 0.5 m menegak; kapal terbang / heli / bot 2 m), putaran dilicinkan
  ke kuaternion sync setiap frame, pedal + stereng dari kekunci (minyak, brek / undur, brek tangan; tayar berpusing,
  roda depan membelok), nyawa kenderaan dari sync (asap), hon, siren, condong motosikal. Heli / kapal terbang / bot
  dipegang ikut laju + kedudukan ramalan (GTA tiada tujahan untuk ped skrip). Sync senyap lebih 1 s (pemain tu lambat /
  AFK): pedal dilepas, brek tangan bila hampir berhenti.
- **Sync penumpang 211 diterima**: ped duduk di kerusi sync (kerusi mesti wujud dan kosong: macam fixes.inc), pindah
  kerusi / kenderaan = keluar dulu, masuk kerusi baru.
- **Sync on-foot 207 semasa ped dalam kenderaan** = keluar terus di sebelah kiri kenderaan (R5), kecuali aksi khas
  masuk / keluar kenderaan (3 / 4) atau animasi keluar masih jalan.
- **RPC 26 / 154 dari server** (pemain lain tekan butang kereta) = animasi GTA: lari ke pintu, buka, duduk
  (pemandu atau penumpang, pintu terdekat); keluar: buka pintu, keluar, tutup. Sync kenderaan yang sampai semasa
  animasi naik ditunggu 3 s, selepas animasi keluar 2.5 s (tak tarik ped balik ke kerusi).
- Pemain sendiri lapor aksi khas `ENTER_VEHICLE` (3) dalam sync 207 semasa animasi naik (dah ada sejak S5b; game palsu
  CI kini sama).

**S6c butang G (batch ketiga, 14 Dis 2026, user pilih demo 3b1 "panel tab gaya launcher + ikon stereng / kerusi")**:
ganti kekunci G SA-MP PC (naik sebagai penumpang) untuk skrin sentuh.
- **Titik pintu merah** (berdenyut, 2 cincin sonar) pada kenderaan server terdekat yang boleh dinaiki bila 8-15 m.
- **Panel kerusi** bila kurang 8 m (jarak butang G client Android lama): `// NAMA KENDERAAN` (ditaip), `3 SEATS`
  (kerusi penumpang kosong; `FULL` bila penuh), baris **Driver seat** (ikon stereng) dan **Passenger seat** (ikon
  kerusi). Wayar merah dari titik pintu ke baris aktif, panel muncul dengan glitch macam skrin launcher. Panel tak
  ikut kamera (senang ketik); titik + wayar ikut pintu.
- **Ketik Passenger seat** = lari ke pintu penumpang, buka, duduk (task GTA sama client R5 bila tekan G: 3 s tak
  sampai = duduk terus). **Ketik Driver seat** = naik tempat pemandu (ada pemandu = dia ditarik keluar, macam F SA-MP).
  Telefon hantar RPC 26 bila animasi naik bermula (penumpang / pemandu), server panggil `OnPlayerEnterVehicle`.
- Semasa naik: baris jadi **"Entering..."** + bar merah, baris lain malap (juga bila naik dengan butang kereta GTA).
  Duduk = panel tutup (glitch keluar, wayar tarik balik).
- Panel tiada bila: dalam kenderaan, mati, pilih kelas, jetpack, beku (`TogglePlayerControllable 0`), bar chat /
  dialog / papan skor terbuka. Kenderaan meletup, terbalik, kawalan jauh (RC) atau kawasan dalaman lain diabaikan
  (sama syarat butang kereta GTA).
- Ikon dari user: `source/ui/mcui/i/wheel.png` + `seat.png` (PNG hitam lutsinar; tukar ikon = ganti fail, nama sama).

Belum: kenderaan dirampas (carjack) pemain lain di telefon mangsa, keretapi (S8). S7a (siap, `S7_PANDUAN.md`):
kerosakan, kunci pintu, enjin / lampu (`SetVehicleParamsEx`), mati. S7b: treler, kenderaan tanpa pemandu (sync 209).
Tiada pintu baru dalam S6a + S6b + S6c.

## Uji S1 hingga S6c sekali (satu sesi server)

Ikut `S5_PANDUAN.md` "Uji S1 + S2 + S3 + S4 + S5a + S5b + S5c sekali", lepas tu langkah 3-7 (S6a), 8-10 (S6b) dan
11-13 (S6c) di bawah. Jangan taip `/q` sebelum S6c habis: `/q` tutup app.

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru, salin `mc_test.amx` ke
   folder `gamemodes` (ganti yang lama), dan folder `npcmodes` artifact ke folder server (ganti semua: `mc_walk.amx`
   + `recordings` dengan `mc_walk.rec`, `mc_show.rec`, `mc_aim.rec`, `mc_drive.rec`).
2. Jalankan `samp-server.exe`. Konsol: `phase S6c`,
   `[TEST S6] vehicles created: 1 (Infernus), 2 (Sultan), 3 (NRG-500)`, kemudian `[TEST S3] walker MC_Walker spawned`.

## iPhone

3. Pasang IPA baru, SA-MP ON, MAIN, kekal `CLASS 01`, **SPAWN**. Tengok jalan sebelah utara spawn (jalan MC_Walker):
   **3 kenderaan** berderet, muka ke barat: **Infernus merah**, **Sultan putih**, **NRG-500 hitam**. Jalan jauh sikit
   lalu balik: kenderaan masih ada (pengurus kereta GTA tak buang).
4. (Pilihan, cuba bebas) naik NRG-500 dengan butang kereta, pandu keliling, keluar dengan butang kereta, letak balik
   dekat situ. Konsol laptop tulis `[TEST S6] OnPlayerEnterVehicle id N vehicle 3 (model 522) passenger 0`,
   `[TEST S6] state id N: 1 (on foot) -> 2 (driver), vehicle 3`, `[TEST S6] OnPlayerExitVehicle id N vehicle 3`.
5. Berdiri dekat Infernus. Ketik log chat, taip `/s6`, hantar. Hijau `[TEST S6] /s6 received: the vehicle test
   starts`. Setiap langkah ada mesej biru:

   | Langkah | Telefon patut nampak | Kau buat |
   |---|---|---|
   | 1 | mesej "get in the red Infernus" | jalan ke **Infernus merah**, tekan **butang kereta**: animasi buka pintu, duduk tempat pemandu (ada 10 s) |
   | 2 | mesej "drive forward a little" | **pandu ke depan sikit** (minyak), lepas tu berhenti (ada 7 s) |
   | 3 | **asap** keluar dari bonet (nyawa kereta 500) | - |
   | 4 | kereta **melompat balik** ke tempat kau naik tadi | - |
   | 5 | kereta **pusing, muka ke selatan** | - |
   | 6 | kereta **melonjak ke atas** ~2 m **sambil berpusing** (SetVehicleAngularVelocity, amx 15 Dis ke atas) lalu mendarat | - |
   | 7 | kau **keluar sendiri** dengan animasi buka pintu | - |
   | 8 | kau terus **duduk tempat pemandu Sultan putih** (tiada animasi), kamera di belakang | - |
   | 9 | kau **pindah ke kerusi penumpang** depan Sultan | - |
   | 10 | mesej "get out yourself" | tekan **butang kereta**: keluar dengan animasi (ada 6 s) |
   | 11 | - | - |

   Akhir: hijau `[TEST S6] done`. Kalau di langkah 1 kau tak sempat naik, skrip masukkan kau terus ke Infernus
   (konsol langkah 2 tulis `not in a vehicle: PutPlayerInVehicle 1`) dan urutan diteruskan.
6. Konsol laptop (apa server nampak dari telefon):
   - langkah 1-2: `OnPlayerEnterVehicle id N vehicle 1 (model 411) passenger 0`,
     `state id N: 1 (on foot) -> 2 (driver), vehicle 1`,
     `step 2: state 2 (driver), vehicle 1, seat 0, pos (...), health 1000, OnPlayerEnterVehicle 1`.
   - langkah 3: `moved X m` (X lebih 1 kalau kau pandu: sync 200 sampai server).
   - langkah 4: `vehicle health 500` (telefon terima RPC 147 dan lapor balik dalam sync 200).
   - langkah 5: `X m from the start` dengan X kurang dari 2 (kereta jatuh 0.5 m ke tanah).
   - langkah 6: `z angle 180` (sudut dari putaran dalam sync 200; 179 atau 181 pun betul).
   - langkah 8: `state 1 (on foot) ... OnPlayerExitVehicle 0` (0 memang betul: RemovePlayerFromVehicle tak panggil
     OnPlayerExitVehicle).
   - langkah 9: `state 2 (driver), vehicle 2, seat 0`. Langkah 10: `state 3 (passenger), vehicle 2, seat 1`.
   - lepas kau keluar: `OnPlayerExitVehicle id N vehicle 2`, langkah 11: `state 1 (on foot) ... OnPlayerExitVehicle 1`.
7. (Pilihan) taip `/s6` lagi untuk ulang. Jangan `/q` lagi: terus S6b (langkah 8).

## S6b: pemain lain dalam kenderaan (iPhone)

8. Lepas `[TEST S6] done`, keluar dari kereta (kalau masih dalam). Berdiri di **tepi jalan MC_Walker** (selatan 3
   kenderaan tadi), jangan di tengah jalan: Sultan akan lalu di situ. Taip `/s6b`, hantar. Hijau `[TEST S6B] /s6b
   received: the other player in a vehicle test starts`. Dengan NPC (laptop biasa):

   | Langkah | Telefon patut nampak |
   |---|---|
   | 1 | **Sultan putih pindah** ke jalan MC_Walker hujung timur, muka ke barat |
   | 2 | MC_Walker **terus duduk tempat pemandu** Sultan (tiada animasi naik: betul, PutPlayerInVehicle). 2 s kemudian Sultan **pecut ke barat** ~30 m (tayar berpusing), brek, berhenti |
   | 3 | **asap putih nipis** dari enjin (nyawa 600 dalam sync MC_Walker), lepas tu Sultan **undur** balik ke timur, berhenti di tempat mula |
   | 4 | mesej "passenger step skipped" (NPC tiada sync penumpang) |
   | 5 | MC_Walker **keluar terus** dari Sultan (tiada animasi keluar: sama SA-MP PC untuk pemain lain), lompat ke hujung barat jalan (rakaman jalan NPC mula di situ) dan jalan macam biasa |
   | 6 | mesej "steps 6-7 skipped" (NPC tak boleh tekan butang kereta), lepas tu hijau `[TEST S6B] done` |

   Tengok betul-betul masa langkah 2-3 (rakam skrin): Sultan bergerak **licin** (tak tersentak-sentak, tak bergegar),
   **tak tenggelam / terapung** atas jalan, tak berpusing sendiri, MC_Walker duduk dengan tangan di stereng, kereta
   berhenti betul-betul (tak meluncur jauh). Masa undur: muka kereta kekal ke barat.
9. Konsol laptop (apa server nampak dari NPC):
   - `[TEST S6] state id 0: 1 (on foot) -> 2 (driver), vehicle 2` (MC_Walker id 0).
   - langkah 3: `walker state 2 (driver), vehicle 2, seat 0, Sultan at (2478.0, -1674.0, 13.2) 29.5 m from the start,
     health 600` (jarak 28-30 betul).
   - langkah 4: `... 0.0 m from the start, health 600` (kurang 1 m betul). Langkah 6: `walker state 1 (on foot)`.
10. (Pilihan, perlu peranti kedua) Penumpang + animasi naik / keluar pemain lain: NPC tak boleh. Peranti kedua (telefon
    lain dengan app kita, atau PC GTA SA + SA-MP 0.3.7) masuk server dengan nama **`MC_Walker`**, dan `server.cfg`
    `maxnpc 0` (supaya NPC tak ambil nama tu; mula semula server). Orang di peranti kedua ikut mesej biru
    `[TEST S6B] walker: ...` (pandu, naik, keluar). Kau taip `/s6b`: langkah 4 MC_Walker **pindah ke kerusi
    penumpang**, langkah 6 dia **lari ke pintu, buka, duduk** (animasi naik), langkah 7 dia **keluar dengan animasi**.
    Konsol: langkah 5 `walker state 3 (passenger), vehicle 2, seat 1`, langkah 7 `OnPlayerEnterVehicle 1`, langkah 8
    `walker state 1 (on foot) ... OnPlayerExitVehicle 1`.

## S6c: butang G, panel kerusi (iPhone)

11. Lepas `[TEST S6B] done`, mula rakam skrin. Taip `/s6c`, hantar. Hijau `[TEST S6C] /s6c received: the G seat panel
    test starts`. Skrip pindah kau sendiri (tak perlu jalan):

    | Langkah | Telefon patut nampak | Kau buat |
    |---|---|---|
    | 1 | kau berdiri di jalan, **Sultan putih 11 m di depan**: **titik merah kecil berdenyut** pada pintu Sultan, tiada panel | - |
    | 2 | kau di **sisi Sultan**: titik membesar, **wayar merah** keluar, **panel** muncul (glitch): `// SULTAN`, `3 SEATS`, baris **Driver seat** (stereng putih) + **Passenger seat** (merah, kerusi hitam, berdenyut) | **ketik Passenger seat** (ada 10 s): kilat merah + riak, "Entering...", kau **lari ke pintu penumpang, buka, duduk**; panel tutup bila duduk |
    | 3 | kau **keluar** (RemovePlayerFromVehicle), panel muncul semula | - |
    | 4 | mesej "tap Driver seat" | **ketik Driver seat** (ada 10 s): kau naik tempat pemandu dengan animasi |
    | 5 | kau keluar lagi, lepas tu hijau `[TEST S6C] done` | - |

    Tengok juga (rakaman): titik + wayar **ikut pintu** bila kamera pusing (licin, tak melompat), panel **tak lari**
    dan tak tutup chat / panel kekunci / butang GTA, ketik baris panel **tak** gerakkan kamera atau tumbuk. Cuba juga
    sendiri: jalan jauh (lebih 8 m) = panel tutup, titik kekal; jalan lagi jauh (lebih 15 m) = titik hilang; jalan
    dekat motosikal NRG-500 = `NRG-500`, `1 SEAT`.
12. Konsol laptop (apa server nampak):
    - langkah 2-3: `OnPlayerEnterVehicle id N vehicle 2 (model 560) passenger 1`,
      `state id N: 1 (on foot) -> 3 (passenger), vehicle 2`,
      `step 3: state 3 (passenger), vehicle 2, seat 1, OnPlayerEnterVehicle 1` (kerusi 1-3 betul).
    - langkah 4: `step 4: state 1 (on foot)`.
    - langkah 5: `OnPlayerEnterVehicle id N vehicle 2 (model 560) passenger 0`,
      `step 5: state 2 (driver), vehicle 2, seat 0, OnPlayerEnterVehicle 1`.
13. Akhir sekali `/q`. Hantar: `log.txt` telefon (Files > MalayCity), rakaman skrin S6a langkah 1-10 + S6b langkah
    2-5 + S6c langkah 1-5, isi konsol laptop.

## Baris log telefon yang dicari

- `StreamInVehicle id 1 model 411 at (2484.0, -1669.5, 13.4) angle 90, colors 3/3, health 1000, interior 0` (id 2
  model 560, id 3 model 522).
- `enter vehicle 1 as driver: RPC 26 sent`, `in vehicle 1 (model 411) as driver`,
  `in-car sync sent (packet 200): vehicle 1 at (...), speed N km/h, health 1000` (sekali, awal).
- `SetVehicleHealth id 1 500.0`, `SetVehiclePos id 1 (...)`, `SetVehicleZAngle id 1 180.0`,
  `SetVehicleVelocity (0.000, 0.000, 0.200)`, `SetVehicleAngularVelocity (0.000, 0.000, 0.050)`.
- `RemovePlayerFromVehicle`, `exit vehicle 1 by RemovePlayerFromVehicle: no RPC 154 (like SA-MP PC)`,
  `on foot again (left vehicle 1)`.
- `PutPlayerInVehicle 2 seat 0`, `in vehicle 2 (model 560) as driver`, `PutPlayerInVehicle 2 seat 1`,
  `in vehicle 2 (model 560) as passenger, seat 1`, `passenger sync sent (packet 211): vehicle 2 seat 1 at (...)`.
- `exit vehicle 2: RPC 154 sent`, `on foot again (left vehicle 2)`.
- Langkah 4 pilihan (NRG-500): `enter vehicle 3 as driver: RPC 26 sent`, `exit vehicle 3: RPC 154 sent`.
- S6b: `SetVehiclePos id 2 (2507.50, -1674.00, 13.40)`,
  `in-car sync from MC_Walker (id 0): vehicle 2 at (2507.50, -1674.00, 13.20), speed 0.0 km/h, health 1000`,
  `MC_Walker (id 0) put in vehicle 2 (model 560) as driver (sync 200)`,
  `MC_Walker (id 0) on foot again (sync 207): out of vehicle 2`. Kalau Sultan sempat jauh dari sync:
  `remote vehicle 2 of player 0: moved to the sync position (X m away)` (sekali-sekala OK; banyak = hantar log).
- S6b dengan peranti kedua: `passenger sync from MC_Walker (id 0): vehicle 2 seat 1`,
  `MC_Walker (id 0) put in vehicle 2 (model 560) as passenger, seat 1 (sync 211)`,
  `MC_Walker (id 0) enters vehicle 2 (model 560) as driver: enter animation`,
  `MC_Walker (id 0) exits vehicle 2: exit animation`.
- S6c: `G seat panel: door marker on vehicle 2 (Sultan) 11.x m away`,
  `G seat panel: vehicle 2 (Sultan) 2.x m away, 3 of 3 passenger seats free, driver seat free`,
  `G seat panel: Passenger seat tapped for vehicle 2 (Sultan) 2.x m away: enter task given (...)`,
  `enter vehicle 2 as passenger: RPC 26 sent`, `G seat panel: entering vehicle 2 (Sultan) as passenger`,
  `in vehicle 2 (model 560) as passenger, seat N`; langkah 4: `G seat panel: Driver seat tapped for vehicle 2 (Sultan)`,
  `enter vehicle 2 as driver: RPC 26 sent`, `in vehicle 2 (model 560) as driver`. Ketik ditolak:
  `G seat panel: ... tap for vehicle N ignored: <sebab>` (hantar log).

## Kalau pelik

- Kenderaan tak nampak: cari `StreamInVehicle` dalam log. `could not be created` = model gagal dimuat (hantar log).
  Tiada langsung = amx lama (konsol tiada `vehicles created`) atau kau jauh dari jalan tu.
- Butang kereta tak keluar dekat kenderaan: hantar gambar skrin.
- Naik tapi konsol tiada `OnPlayerEnterVehicle`: cari `RPC 26 sent` dalam log. Ada dalam log tapi konsol tiada =
  server tolak (hantar log + konsol).
- Konsol `moved 0.0 m` walaupun kau pandu: cari `in-car sync sent (packet 200)` dalam log.
- Konsol `vehicle health 1000` di langkah 4: cari `SetVehicleHealth id 1 500.0` dalam log.
- Konsol langkah 8 masih `state 2 (driver)`: kau tak keluar masa RemovePlayerFromVehicle. Hantar rakaman + log
  (`RemovePlayerFromVehicle`).
- Langkah 9 kau tak pindah ke kerusi penumpang: cari `PutPlayerInVehicle 2 seat 1` (`seat not usable` = kerusi
  berpenghuni / tiada).
- Kereta melompat tinggi / terbalik masa muncul: hantar rakaman (ketinggian z + 0.25 macam client lama).
- Crash masa naik / keluar / kenderaan hilang: hantar log (baris terakhir) + apa kau buat masa tu.
- S6b konsol `[TEST S3] walker left` / `id 0 left` masa langkah 2: `samp-npc` tutup sebab `mc_drive.rec` tiada (salin
  folder `npcmodes` baru, langkah 1). Konsol langkah 3 `walker state 1 (on foot)`: NPC tak main rakaman pemandu
  (`mc_walk.amx` lama).
- S6b MC_Walker dalam Sultan tapi kereta tak bergerak di telefon: cari `in-car sync from MC_Walker` dalam log.
  Tiada = server tak hantar (hantar konsol). Ada tapi kereta kaku = hantar rakaman + log.
- S6b Sultan bergegar / melompat-lompat / tenggelam: hantar rakaman + log (cari `moved to the sync position`; ketinggian
  z rakaman 13.2 ialah anggaran, mungkin perlu dibetulkan).
- S6b MC_Walker kekal dalam kereta lepas langkah 5: cari `on foot again (sync 207)` dalam log.
- S6c tiada titik / panel langsung: cari `G seat panel` dalam log. Tiada = kenderaan tak dikira boleh dinaiki (hantar
  log + gambar skrin) atau `mcui` lama (IPA lama). Ada dalam log tapi skrin kosong: hantar gambar skrin + log (cari
  `mcui JS` / `MC.recv(gp) failed`).
- S6c titik jauh dari pintu (contoh atas bumbung / bawah tanah): hantar gambar skrin + nama kenderaan.
- S6c ketik baris tiada kesan: ketik kena game (kamera pusing / tumbuk) = kawasan sentuh panel salah, hantar rakaman.
  Kilat merah ada tapi kau tak lari ke kereta: cari `tap for vehicle` dalam log (sebab ditolak) atau `GTA refused`.
- S6c kau lari ke kereta tapi konsol tiada `OnPlayerEnterVehicle ... passenger 1`: cari `RPC 26 sent` dalam log.

## Uji tanpa telefon (CI)

Workflow `SA-MP test` (open.mp Linux + bot): bot `Test_D` taip `/s6` lepas S5c (~270 s selepas spawn). Pencetus
`on:` (`tools/net_test/samp_test.cpp`): `enter` di langkah 1 (game palsu cari kenderaan terdekat, task naik 1.5 s),
`drive` di langkah 2 (pandu 3 s, 5 m/s ikut arah kereta), `exit` di langkah 10 (task keluar 1 s). Semakan `Test_D`:
StreamIn 164 + kenderaan palsu dicipta, RPC 26 dihantar, sync 200, RPC 147 / 159 / 160 / 91 sampai game palsu,
RemovePlayerFromVehicle tanpa RPC 154, PutPlayerInVehicle kerusi 0 + 1, sync 211 kerusi 1, RPC 154 lepas keluar sendiri,
done. `MC_Walker`: StreamIn kenderaan + RPC 26 / 154 Test_D dari server (animasi = S6b). Server: kenderaan 1 / 2 / 3,
OnPlayerEnterVehicle passenger 0, langkah 2 driver + OnPlayerEnterVehicle 1, langkah 3 bergerak 1 m ke atas, langkah 4
nyawa 500, langkah 5 kurang 2 m, langkah 6 sudut 170-189, langkah 8 on foot + OnPlayerExitVehicle 0, langkah 9 driver
kenderaan 2, langkah 10 penumpang kerusi 1, OnPlayerExitVehicle kenderaan 2, langkah 11 on foot + 1, done.

S6b: bot `Test_D` taip `/s6b` lepas S6a (~332 s). Bot `MC_Walker` (bukan NPC: server suruh lewat mesej) dimasukkan
ke Sultan (pemandu), pencetus `drive` bila mesej `[TEST S6B] walker: drive now`, `enter` / `exit` bila `enter now` /
`exit now`. Semakan `Test_D` (nampak MC_Walker): sync 200 = `put in vehicle 2 (model 560) as driver (sync 200)` + game
palsu ped duduk, kekunci 8 (pandu), nyawa 600 dalam sync, sync 211 = kerusi 1, sync 207 = `on foot again`, aksi khas
`ENTER_VEHICLE`, RPC 26 = task naik palsu 1.5 s lalu duduk, RPC 154 = task keluar palsu 1 s. Semakan `MC_Walker`
(nampak Test_D semasa S6a): RPC 26 / 154 = animasi, sync 200 / 211 / 207, nyawa 500, kekunci 8; dan kerja dia sendiri
(PutPlayerInVehicle 0 / 1, SetVehicleHealth 600, RemovePlayerFromVehicle tanpa RPC 154, RPC 26 + 154 sendiri). Server:
langkah 3 pemandu + Sultan bergerak, langkah 4 nyawa 600, langkah 5 penumpang kerusi 1, langkah 6 atas kaki, langkah 7
pemandu + OnPlayerEnterVehicle 1, langkah 8 atas kaki + OnPlayerExitVehicle 1, done. Game palsu tiada fizik: pergerakan
licin, animasi, asap hanya telefon boleh sahkan.

S6c: bot `Test_D` taip `/s6c` lepas S6b (~380 s). Pencetus `tap:passenger` 2 s lepas mesej langkah 2 dan
`tap:driver` 2 s lepas langkah 4: bot ketik baris panel macam pemain (`mc_ui_receive("gseat", "[id,1]")`, id dari
keadaan `UI gp` terakhir yang teras hantar ke mcui). Game palsu: nama kenderaan (Infernus / Sultan / NRG-500), kerusi
kosong ikut pemain lain, titik pintu ikut kedudukan kenderaan, task naik palsu 1.5 s (penumpang = kerusi kosong
pertama). Semakan `Test_D`: `gp` near 0 (titik sahaja) lepas langkah 1, near 1 lepas langkah 2, `gq` dihantar, ketik
diterima + task naik penumpang, RPC 26 penumpang, `gp` e 1 ep 1 (Entering...), duduk kerusi 1, ketik pemandu, RPC 26
pemandu, `gp` e 1 ep 0, duduk pemandu, done. `MC_Walker`: animasi naik penumpang Test_D (RPC 26). Server:
OnPlayerEnterVehicle kenderaan 2 passenger 1, langkah 3 penumpang + OnPlayerEnterVehicle 1, langkah 4 atas kaki,
langkah 5 pemandu + OnPlayerEnterVehicle 1, done. Rupa panel (animasi, kedudukan, ketik kena panel bukan game) diuji
dalam pelayar Chromium dengan mesej C++ palsu (`MC.recv`), dan hanya telefon boleh sahkan atas game sebenar.

Beza server: open.mp `PutPlayerInVehicle` hantar `SetPlayerPos` dulu bila pemain sudah dalam kenderaan (langkah 9):
telefon keluar serta-merta dulu (log `move while in a vehicle: out of the vehicle to (...)`, game palsu `FAKE set
position while in vehicle 2: out of the vehicle`), lepas tu masuk kerusi baru. samp-server 0.3.7 hantar RPC 70 sahaja:
telefon keluar dari kerusi lama dalam `put_in_vehicle` (task kereta dibatal segera) lalu masuk kerusi baru. Kesan GTA
(animasi, asap, fizik, kamera) hanya telefon boleh sahkan.

## Fungsi S6 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras S6a (`source/samp/core/vehicles.cpp`: RPC 164/165/159/160/147/91/70/71, RPC 26/154 hantar + terima (terima: log sahaja, animasi S6b), paket 200 + 211 hantar) | siap (CI 12231ca), tunggu uji | belum build (kod sama) | belum build (kod sama) |
| Jambatan GTA (`source/samp/game_mobile/vehicle_gta.cpp`: cipta / buang kenderaan, kedudukan / sudut / nyawa / laju, masuk terus / keluar, task naik / keluar, data sync; `player_gta.cpp`: SetPlayerPos dalam kenderaan) | siap (CI 12231ca), tunggu uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Teras S6b (`vehicles.cpp`: terima 200 / 211, RPC 26 / 154 = animasi, 207 = keluar, tunggu animasi; `remote_players.cpp`: nyawa nametag dari 200 / 211) | siap (CI S6b), tunggu uji | belum build (kod sama) | belum build (kod sama) |
| Jambatan S6b (`source/samp/game_mobile/remote_vehicle_gta.cpp`: ped duduk / keluar, TASK_ENTER_CAR / TASK_LEAVE_ANY_CAR, kenderaan ikut sync dengan status main semula + pedal dari kekunci, pembetulan R5, heli / kapal terbang / bot) | siap (CI S6b), tunggu uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Teras S6c (`source/samp/core/seat_panel.cpp`: kenderaan terdekat, titik 8-15 m / panel < 8 m, ketik "gseat" disemak, log) | siap (CI 62c749c), tunggu uji | belum build (kod sama) | belum build (kod sama; PC guna kekunci G juga, F6) |
| Jambatan S6c (`source/samp/game_mobile/seat_gta.cpp`: boleh dinaiki ikut GTA, nama GXT, kerusi kosong, titik pintu ke skrin, task naik R5 3 s) | siap (CI 62c749c), tunggu uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
| UI S6c (`source/ui/mcui` `#gx`: titik + wayar + panel 3b1, ikon `i/wheel.png` + `i/seat.png`) | siap (uji Chromium), tunggu uji | belum (mcui sama, WebView Android) | belum (UI PC) |
