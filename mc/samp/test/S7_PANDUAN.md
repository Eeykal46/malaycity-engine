# Panduan uji S7: keadaan kenderaan (S7a)

Server ujian sama dengan S3-S6 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777, NPC `MC_Walker` dengan
`maxnpc 1` + folder `npcmodes`). Gamemode `mc_test` kini fasa **S7a**: konsol tulis `phase S7a`, pulau telefon
`MALAYCITY TEST S7a`, garis debug bawah skrin `MALAYCITY SA-MP S7a`. Uji S6 dulu (`S6_PANDUAN.md`), lepas tu `/s7`.

Beri user **satu langkah setiap mesej** (tunggu dia kata siap).

S7 dibuat separuh-separuh. **S7a (batch ni, 14 Dis 2026 malam)**: keadaan kenderaan dari server + kerosakan + mati
(ikut client R5 / client Android lama `CVehiclePool::Process`, `VehicleParamsEx`, `DamageVehicle`).
- **SetVehicleParamsEx / ForPlayer / CarDoors / CarWindows** (RPC 24, juga RPC 161 versi lama): enjin, lampu,
  penggera (20 s), kunci pintu, bonet, but, anak panah objektif + blip radar (warna SA-MP), siren, 4 pintu, 4 tingkap.
  Nilai belum ditetap (-1) tak diubah. Enjin + lampu dipakai setiap frame macam R5: mod biasa = enjin hidup bila ada
  pemandu (kecuali server kata 0 / 1); `ManualVehicleEngineAndLights` = enjin + lampu ikut server sahaja (belum ditetap
  = mati).
- **Kerosakan** (RPC 106 dua arah): `UpdateVehicleDamageStatus` / `RepairVehicle` dari server = panel (bampar, sayap,
  cermin depan), pintu (bonet, but, 2 pintu depan), lampu, tayar dipasang terus (kurang rosak = baiki dulu). Kerosakan
  dalam StreamIn (164) dipakai bila kenderaan muncul. **Kau pemandu**: bila kerosakan kereta kau berubah (langgar),
  telefon hantar RPC 106, server panggil `OnVehicleDamageStatusUpdate` dan hantar ke pemain lain.
- **Kebal**: kenderaan yang bukan kau pandu tak boleh rosak / tayar tak pecah di telefon kau (macam SA-MP PC: kerosakan
  ikut sync pemandu dia). Kau pandu = boleh rosak.
- **Mati** (RPC 136): kereta nyawa 0 / meletup, atau tenggelam (bukan bot, dalam 200 m) = telefon lapor sekali, server
  panggil `OnVehicleDeath`. Bangkai dibuang 15 s lepas meletup kalau server belum respawn dulu.
- **Nombor plat** (RPC 123): kod warna `{RRGGBB}` dibuang, huruf besar, 8 aksara. **LinkVehicleToInterior** (RPC 65).

Belum (S7b): treler (148 / 149 / sync 210), kenderaan tanpa pemandu (sync 209), `DisableRemoteVehicleCollisions` (167).
Belum (di luar senarai S7): blip pudar kenderaan kosong dalam 200 m ("car scanner" app lama, warna 1004). Tiada pintu
baru, tiada UI baru.

## Uji S1 hingga S7a sekali (satu sesi server)

Ikut `S6_PANDUAN.md` "Uji S1 hingga S6c sekali" sampai langkah 12 (S6c), **jangan `/q`**, lepas tu langkah 3-6 di
bawah.

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru, salin `mc_test.amx` ke
   folder `gamemodes` (ganti yang lama). Folder `npcmodes` sama dengan S6 (tak perlu salin lagi kalau dah ada
   `mc_drive.rec`).
2. Jalankan `samp-server.exe`. Konsol: `phase S7a`, `[TEST S6] vehicles created: 1 (Infernus), 2 (Sultan), 3 (NRG-500)`.

## iPhone

3. Pasang IPA baru, SA-MP ON, MAIN, `CLASS 01`, **SPAWN** (atau terus dari S6c). Mula rakam skrin. Taip `/s7`, hantar.
   Hijau `[TEST S7] /s7 received: the vehicle state test starts`. Skrip pindah kau sendiri (tak perlu jalan). Setiap
   langkah ada mesej biru:

   | Langkah | Telefon patut nampak | Kau buat |
   |---|---|---|
   | 1 | **Buffalo hitam** 6 m di depan kau (panel kerusi butang G terbuka: biasa) | - |
   | 2 | **bunyi enjin hidup**, **lampu depan menyala**, **bonet + but terbuka**, **anak panah** atas kereta + **blip** di radar | - |
   | 3 | **2 pintu depan terbuka**, **2 tingkap depan turun** (kaca hilang) | - |
   | 4 | pintu + tingkap tutup, enjin + lampu mati, bonet + but tutup, anak panah + blip hilang, **penggera berbunyi** (hon + lampu berkelip), pintu **berkunci** | (pilihan) ketik **Driver seat** pada panel: kau cuba buka pintu, tak boleh |
   | 5 | penggera berhenti. **Kerosakan**: bampar depan + belakang tercabut, **bonet tercabut**, cermin depan retak, but + pintu pemandu kemek, 2 lampu depan pecah, **2 tayar depan pancit** | - |
   | 6 | Buffalo **hilang** (dunia maya 10) | - |
   | 7 | Buffalo **muncul semula dengan kerosakan sama**, masih berkunci | - |
   | 8 | (server 0.3.7: tiada beza lagi; plat ditukar bila respawn) | - |
   | 9 | **Buffalo baru** (respawn): tiada kerosakan, tak berkunci, **plat `MC S7A`** | (pilihan) zum dekat plat belakang |
   | 10 | Buffalo **hilang** (interior 5, kau interior 0) | - |
   | 11 | Buffalo muncul, kau **terus duduk tempat pemandu**, enjin hidup | **langgar sesuatu** (dinding / tiang / kereta lain) dalam 8 s: bampar / bonet / lampu rosak |
   | 12 | kau **keluar** (RemovePlayerFromVehicle) | - |
   | 13 | kau menghadap ke timur, Buffalo **25 m di depan**: api di enjin, **meletup** ~5 s kemudian | jangan dekat |
   | 14 | ~10 s lepas meletup: bangkai hilang (server 0.3.7 respawn Buffalo baru di tempat asal), lepas tu Buffalo hilang (DestroyVehicle), hijau `[TEST S7] done` | - |

   Tengok juga (rakaman): bonet / pintu terbuka **kekal** (tak tertutup sendiri), kereta yang **bukan** kau pandu tak
   kemek bila kau tembak / tumbuk (kebal), anak panah objektif ikut kereta.
4. Konsol laptop (apa server nampak):
   - langkah 2: `step 2: server params engine 1, lights 1, alarm 0, locked 0, bonnet 1, boot 1, objective 1`.
   - langkah 4: `step 4: server params engine 0, lights 0, alarm 1, locked 1, bonnet 0, boot 0, objective 0`.
   - langkah 5: `step 5: damage set: panels 03310000, doors 00020204, lights 05, tyres 0A`.
   - `OnVehicleStreamIn vehicle N for id M` (langkah 1, 7, 9), `OnVehicleSpawn vehicle N (respawned)` (langkah 9).
   - langkah 11 (bila kau langgar): `OnVehicleDamageStatusUpdate vehicle N by id M: panels ..., doors ..., lights ...,
     tyres ...` (nombor ikut kerosakan kau); langkah 12: `damage from the driver (OnVehicleDamageStatusUpdate K)` dengan
     K 1 atau lebih.
   - langkah 13: `OnVehicleDeath vehicle N killer M (nama kau)`; langkah 14: `OnVehicleDeath 1 time(s)`.
5. (Pilihan) taip `/s7` lagi untuk ulang.
6. Akhir sekali `/q`. Hantar: `log.txt` telefon (Files > MalayCity), rakaman skrin langkah 1-14, isi konsol laptop.

## Baris log telefon yang dicari

- `SetVehicleParams id N: engine 1, lights 1, alarm 0, locked 0, bonnet 1, boot 1, objective 1, siren -, doors
  -/-/-/-, windows -/-/-/-` (`-` = belum ditetap; server 0.3.7 mungkin hantar 0), langkah 3 `doors 1/1/0/0,
  windows 0/0/1/1`, langkah 4 `alarm 1, locked 1`.
- `SetVehicleDamageStatus id N: panels 03310000, doors 00020204, lights 05, tyres 0A`; langkah 7:
  `StreamInVehicle id N damage: panels 03310000, doors 00020204, lights 05, tyres 0A`.
- `SetVehicleNumberPlate id N: "{33CCFF}mc S7a" -> "MC S7A"`.
- `LinkVehicleToInterior id N interior 5`, `LinkVehicleToInterior id N interior 0`.
- `vehicle N: we drive it, it can be damaged (invulnerable off)`, lepas langgar
  `vehicle N damage changed (panels ..., doors ..., lights ..., tyres ...): RPC 106 sent`, keluar
  `vehicle N: invulnerable again (not driven by us)`.
- `SetVehicleHealth id N 0.0`, `vehicle N destroyed (health 0): RPC 136 sent`.
- `vehicle N wreck removed (15 s after it was destroyed)`: hanya kalau server lambat respawn (open.mp
  `vehicle_respawn_time` lebih 15 s, macam CI). samp-server 0.3.7 respawn dulu: `StreamOutVehicle id N` +
  `StreamInVehicle id N` baru.

## Kalau pelik

- Langkah 2 tiada bunyi enjin / lampu: cari `SetVehicleParams id` dalam log. Tiada = server tak hantar (hantar
  konsol). Ada = hantar rakaman + log.
- Bonet / but / pintu tak terbuka: hantar rakaman + nama kereta (model tiada bonet / pintu itu = betul tak buka).
- Tingkap tak turun di langkah 3: hantar rakaman (gambar dekat tingkap).
- Penggera tak berbunyi di langkah 4: hantar rakaman + log (`alarm 1`).
- Kerosakan langkah 5 tak nampak / lain: hantar rakaman + log (`SetVehicleDamageStatus`). Crash di langkah 5: hantar
  log (baris terakhir).
- Langkah 7 kereta muncul tanpa kerosakan: cari `StreamInVehicle id N damage` dalam log.
- Plat tak berubah di langkah 9: cari `SetVehicleNumberPlate` dalam log. `empty, ignored` = teks kosong.
- Langkah 11 langgar tapi konsol tiada `OnVehicleDamageStatusUpdate`: cari `RPC 106 sent` dalam log. Tiada = kerosakan
  tak berubah (langgar lebih kuat) atau kau bukan pemandu (`we drive it` tiada).
- Kereta lain kemek bila kau tembak / langgar (bukan kau pandu): hantar rakaman + log (`invulnerable`).
- Langkah 13 kereta tak meletup: hantar rakaman. Konsol tiada `OnVehicleDeath`: cari `RPC 136 sent` dalam log.
- Kau mati masa letupan: hantar rakaman (jarak 25 m patut selamat).

## Uji tanpa telefon (CI)

Workflow `SA-MP test` (open.mp Linux + bot): bot `Test_D` taip `/s7` lepas S6c (~416 s selepas spawn). Server
`vehicle_respawn_time` 30 s (asal 10 s) supaya bangkai tak di-respawn server sebelum client buang sendiri (15 s).
Pencetus `crash` 2 s lepas mesej langkah 11: game palsu rosakkan kereta yang dipandu (panel `00310000`, pintu
`00000002`, lampu `05`, nyawa 750), teras nampak perubahan lalu hantar RPC 106. Semakan `Test_D`: StreamIn Buffalo
(model 402, id 4), params langkah 2 / 3 / 4 sampai game palsu (enjin + lampu, bonet + but, objektif, pintu 2-5, tingkap
0-3, penggera, kunci), kerosakan langkah 5 dipasang dua kali (RPC 106 + StreamIn semula langkah 7), params dihantar
semula lepas StreamIn (`locked 1`), plat `MC S7A` dua kali (RPC 123 + lepas respawn), interior 5 / 0, PutPlayerInVehicle,
kebal mati bila pandu + hidup semula bila keluar, `crash` = RPC 106, nyawa 0 = RPC 136, bangkai dibuang, done.
`MC_Walker`: StreamIn Buffalo, params langkah 2, kerosakan langkah 5, plat, Test_D pemandu (sync 200) + enjin hidup,
**kerosakan dari RPC 106 Test_D** (server hantar ke pemain lain), RPC 136 sendiri + bangkai dibuang. Server: id 4,
params langkah 2 / 4, kerosakan langkah 5, OnVehicleStreamIn 4 kali atau lebih, OnVehicleSpawn, OnVehicleDamageStatusUpdate
dengan kerosakan `crash`, langkah 12 sama, OnVehicleDeath sekali (dua client lapor, server terima satu), done. Rupa
(pintu, tingkap, kerosakan, api, letupan, penggera, anak panah) hanya telefon boleh sahkan.

Beza server: open.mp hantar RPC 123 terus bila `SetVehicleNumberPlate` (plat berubah di langkah 8) dan respawn
kenderaan musnah ikut `vehicle_respawn_time`; samp-server 0.3.7 hantar plat bila StreamIn sahaja (wiki: perlu respawn).

## Fungsi S7a ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras S7a (`mc/samp/core/vehicle_state.cpp`: RPC 24 / 161 / 106 / 123 / 65 terima, RPC 106 / 136 hantar, setiap frame kebal + mati + bangkai 15 s + enjin / lampu + objektif; `vehicles.cpp`: kerosakan StreamIn 164) | siap (CI 92ed7ec), tunggu uji | belum build (kod sama) | belum build (kod sama) |
| Jambatan S7a (`mc/samp/game_mobile/vehicle_state_gta.cpp`: CDamageManager + SetupDamageAfterLoad, OPEN_CAR_DOOR_A_BIT, tingkap, LOCK_CAR_DOORS, penggera, siren, blip objektif, FORCE_CAR_LIGHTS, SET_CAR_PROOFS, tenggelam, plat, SET_VEHICLE_AREA_VISIBLE) | siap (CI 92ed7ec), tunggu uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
