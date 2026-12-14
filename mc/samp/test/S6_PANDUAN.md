# Panduan uji S6: kenderaan (S6a)

Server ujian sama dengan S3-S5 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777, NPC `MC_Walker` dengan
`maxnpc 1` + folder `npcmodes`). Gamemode `mc_test` kini fasa **S6a**: konsol tulis `phase S6a`, pulau telefon
`MALAYCITY TEST S6a`, garis debug bawah skrin `MALAYCITY SA-MP S6a`.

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

Belum (**S6b**, batch seterusnya): pemain lain dalam kenderaan (sync 200 / 211 diterima: pemain lain duduk + pandu,
animasi naik / keluar pemain lain), butang **G** naik sebagai penumpang (demo UI dulu). S7: kerosakan, kunci pintu,
enjin / lampu (`SetVehicleParamsEx`), treler, kenderaan tanpa pemandu. Tiada UI baru, tiada pintu baru.

## Uji S1 hingga S6a sekali (satu sesi server)

Ikut `S5_PANDUAN.md` "Uji S1 + S2 + S3 + S4 + S5a + S5b + S5c sekali", lepas tu langkah 3-7 di bawah. Jangan taip
`/q` sebelum S6 habis: `/q` tutup app.

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru, salin `mc_test.amx` ke
   folder `gamemodes` (ganti yang lama), dan folder `npcmodes` artifact ke folder server (ganti semua).
2. Jalankan `samp-server.exe`. Konsol: `phase S6a`,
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
   | 6 | kereta **melonjak ke atas** ~2 m lalu mendarat | - |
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
7. (Pilihan) taip `/s6` lagi untuk ulang. Akhir sekali `/q`. Hantar: `log.txt` telefon (Files > MalayCity), rakaman
   skrin langkah 1-10, isi konsol laptop.

## Baris log telefon yang dicari

- `StreamInVehicle id 1 model 411 at (2484.0, -1669.5, 13.4) angle 90, colors 3/3, health 1000, interior 0` (id 2
  model 560, id 3 model 522).
- `enter vehicle 1 as driver: RPC 26 sent`, `in vehicle 1 (model 411) as driver`,
  `in-car sync sent (packet 200): vehicle 1 at (...), speed N km/h, health 1000` (sekali, awal).
- `SetVehicleHealth id 1 500.0`, `SetVehiclePos id 1 (...)`, `SetVehicleZAngle id 1 180.0`,
  `SetVehicleVelocity (0.000, 0.000, 0.200)`.
- `RemovePlayerFromVehicle`, `exit vehicle 1 by RemovePlayerFromVehicle: no RPC 154 (like SA-MP PC)`,
  `on foot again (left vehicle 1)`.
- `PutPlayerInVehicle 2 seat 0`, `in vehicle 2 (model 560) as driver`, `PutPlayerInVehicle 2 seat 1`,
  `in vehicle 2 (model 560) as passenger, seat 1`, `passenger sync sent (packet 211): vehicle 2 seat 1 at (...)`.
- `exit vehicle 2: RPC 154 sent`, `on foot again (left vehicle 2)`.
- Langkah 4 pilihan (NRG-500): `enter vehicle 3 as driver: RPC 26 sent`, `exit vehicle 3: RPC 154 sent`.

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

Beza server: open.mp `PutPlayerInVehicle` hantar `SetPlayerPos` dulu bila pemain sudah dalam kenderaan (langkah 9):
telefon keluar serta-merta dulu (log `move while in a vehicle: out of the vehicle to (...)`, game palsu `FAKE set
position while in vehicle 2: out of the vehicle`), lepas tu masuk kerusi baru. samp-server 0.3.7 hantar RPC 70 sahaja:
telefon keluar dari kerusi lama dalam `put_in_vehicle` (task kereta dibatal segera) lalu masuk kerusi baru. Kesan GTA
(animasi, asap, fizik, kamera) hanya telefon boleh sahkan.

## Fungsi S6a ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras S6a (`mc/samp/core/vehicles.cpp`: RPC 164/165/159/160/147/91/70/71, RPC 26/154 hantar + terima (terima: log sahaja, animasi S6b), paket 200 + 211 hantar) | siap (CI 12231ca), tunggu uji | belum build (kod sama) | belum build (kod sama) |
| Jambatan GTA (`mc/samp/game_mobile/vehicle_gta.cpp`: cipta / buang kenderaan, kedudukan / sudut / nyawa / laju, masuk terus / keluar, task naik / keluar, data sync; `player_gta.cpp`: SetPlayerPos dalam kenderaan) | siap (CI 12231ca), tunggu uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
