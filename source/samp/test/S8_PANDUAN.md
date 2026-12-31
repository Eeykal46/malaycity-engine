# Panduan uji S8: mod kenderaan + bengkel mod (S8a), penumpang bergari (S8b), surfing (S8c), drive-by (S8d), keretapi (S8e)

Server ujian sama dengan S3-S7 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777, NPC `MC_Walker` dengan
`maxnpc 1` + folder `npcmodes`). Gamemode `mc_test` kini fasa **S8e**: konsol tulis `phase S8e`, pulau telefon
`MALAYCITY TEST S8e`, garis debug bawah skrin `MALAYCITY SA-MP S8e`. Uji S7 dulu (`S7_PANDUAN.md`), lepas tu `/s8`,
`/s8b`, `/s8c`, `/s8d`, `/s8e`.

Beri user **satu langkah setiap mesej** (tunggu dia kata siap).

S8 dibuat separuh-separuh. **S8a (batch ni, 15 Dis 2026)**: mod kenderaan (ikut client R5 / client Android lama
`ScmEvent`, `ProcessIncommingEvent`, `CVehicle::AddComponent` / `SetPaintJob` / `SetColor` / `UpdateColor`,
`WorldVehicleAdd`).
- **Komponen + paintjob + warna dari server**: `AddVehicleComponent`, `ChangeVehiclePaintjob`, `ChangeVehicleColor`
  (RPC 96 dari server) dan `RemoveVehicleComponent` (RPC 57). Komponen + paintjob untuk kereta biasa sahaja (macam
  SA-MP). Komponen yang tak sesuai dengan model diabaikan (GTA crash kalau dipasang; jadual open.mp, macam client
  lama).
- **StreamIn** (RPC 164): warna 0-255 (warna 128-255 = palet tambahan SA-MP, dulu tak dipasang), 14 slot komponen,
  paintjob, warna badan (`ChangeVehicleColor`) dan **addsiren** (`CreateVehicle(..., addsiren 1)`: siren macam kereta
  polis, butang hon hidup / matikan siren).
- **Warna server dikekalkan** setiap frame (macam R5): Pay 'n' Spray / skrip GTA tak boleh ubah warna kenderaan yang
  ada warna server, kecuali semasa kau dalam bengkel mod.
- **Bengkel mod** (Transfender, Loco Low Co, Wheel Arch Angels): skrip SA-MP `carmod1` (dalam `SAMP/script.img`) guna
  opcode 09C6 = telefon hantar RPC 96 ke server: masuk / keluar (`OnEnterExitModShop`), komponen (`OnVehicleMod`),
  paintjob (`OnVehiclePaintjob`), warna bila keluar (`OnVehicleRespray`). Skrip server boleh tolak komponen (return 0
  dalam `OnVehicleMod`). Opcode 09D3 = **hanya pemandu mula bengkel** (penumpang tak boleh, dulu boleh). Dulu kedua-dua
  opcode kosong dalam GTA: parameter 09C6 dibaca sebagai opcode = skrip bengkel / kasino / payung terjun boleh rosak.
- **Pemain lain bawa kau masuk bengkel**: kau penumpang kereta dia = kau ikut interior bengkel tanpa kawalan, keluar =
  interior 0 + kawalan semula (macam R5).

Pintu baru #33-#36 (`source/doors/README.md`): 09C6 + 09D3 dalam `script13.cpp`, warna 128-255 dalam
`VehicleModelInfo.cpp`, siren dalam `Vehicle.cpp`. Tiada UI baru (menu bengkel = menu GTA).

Lepas S8a: S8b penumpang bergari, S8c surfing, S8d drive-by penumpang, S8e keretapi (bahagian di bawah).

## Uji S1 hingga S8a sekali (satu sesi server)

Ikut `S7_PANDUAN.md` "Uji S1 hingga S7b sekali" sampai `[TEST S7B] done`, **jangan `/q`**, lepas tu langkah 3-6 di
bawah (5 + 6 pilihan). Sebelum `/q`, satu semakan S1 yang belum ada langkah uji (tambah 15 Dis):
- **Sambung semula lepas latar belakang** (S1): tekan Home (app ke belakang), tunggu **30 s**, buka app semula. Pulau
  `RECONNECTING…` (sambungan lama dah tamat masa di server), lepas ~10-20 s skrin pilih kelas semula, tekan
  **SPAWN**. Konsol: `[TEST S1] id 1 left, reason 0` (0 = timeout) lalu `[TEST S1] <nama> (id 1) joined`. Log:
  `connection lost, reconnecting` lalu `InitGame`. Tersangkut di `RECONNECTING…` lebih 1 minit = hantar log.
Lepas tu baru `/q` (langkah 7).

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru, salin `mc_test.amx` ke
   folder `gamemodes` (ganti yang lama). Folder `npcmodes` sama dengan S6 / S7.
2. Jalankan `samp-server.exe`. Konsol: `phase S8a`, `[TEST S6] vehicles created: 1 (Infernus), 2 (Sultan), 3 (NRG-500)`.

## iPhone

3. Pasang IPA baru, SA-MP ON, MAIN, `CLASS 01`, **SPAWN** (atau terus lepas S7b). Mula rakam skrin. Taip `/s8`, hantar.
   Hijau `[TEST S8] /s8 received: the vehicle mods + mod shop test starts`. Skrip pindah kau sendiri. Setiap langkah ada
   mesej biru:

   | Langkah | Telefon patut nampak | Kau buat |
   |---|---|---|
   | 1 | **Savanna** 6 m di depan kau, warna **hijau gelap (128) + perang (200)**, bukan warna rawak | - |
   | 2 | **roda baru** (Cutter), **corak paintjob** pada badan, warna **biru muda** (135) | - |
   | 3 | roda + paintjob kekal (hidraulik dibuang: tak nampak dari luar) | - |
   | 4 | Savanna **hilang** (dunia maya 10) | - |
   | 5 | Savanna **muncul semula** dengan roda, paintjob, warna yang sama | - |
   | 6 | kau duduk **pemandu**. MC_Walker NPC laptop **tak ikut** (NPC tiada sync penumpang, dia terus jalan; bot CI / peranti kedua duduk kerusi belakang) | **ketik butang hon sekali**: **siren berbunyi** (Savanna tiada lampu siren); ketik lagi = siren mati; tekan lama = hon biasa |
   | 7 | kau dialih ke **Loco Low Co** sebagai **penumpang** (tiada pemandu): **bengkel TAK buka** (tiada skrin gelap / menu) selama 8 s | jangan buat apa-apa |
   | 8 | kau dialih ke **kerusi pemandu**: skrin gelap, kereta masuk bengkel, **menu bengkel** keluar | beli sesuatu (contoh roda, hidraulik, stereo), cuba **Respray** (warna) atau **paintjob**, lepas tu keluar menu (butang kembali sampai keluar bengkel) |
   | 9 | lepas keluar bengkel: `[TEST S8] step 9: you left the mod shop` (kalau tak masuk bengkel, tunggu 120 s) | - |
   | 10 | Savanna hilang, kau balik ke Grove Street, hijau `[TEST S8] done` | - |

   Tengok juga (rakaman): mod yang kau beli **kekal** lepas keluar bengkel, warna baru (kalau Respray) kekal, warna tak
   berkelip / bertukar ikut kereta lain (warna 128-255).
4. Konsol laptop (apa server nampak):
   - langkah 1: `step 1: Savanna N created, colors 128/200, siren 1`.
   - langkah 6 (NPC laptop): `step 6: MC_Walker is an NPC: no passenger sync, he keeps walking`.
   - langkah 3: `step 3: RemoveVehicleComponent 1087: slots nitro 1010, hydraulics 0, wheels 1079`.
   - langkah 8 (dalam bengkel): `OnEnterExitModShop id M enterexit 1 interior 2` (2 = Loco Low Co), setiap barang dibeli
     `OnVehicleMod id M vehicle N component C`, paintjob `OnVehiclePaintjob id M vehicle N paintjob P`, keluar
     `OnVehicleRespray id M vehicle N colors A/B` (SA-MP panggil ni setiap kali keluar, walau warna sama) +
     `OnEnterExitModShop id M enterexit 0 interior 0`.
   - langkah 9: `step 9: mod shop enter 1 / exit 1, OnVehicleMod K, OnVehiclePaintjob P, OnVehicleRespray 1, nitro slot S`.
   - Nitro 2x (1009) **ditolak skrip** (`component 1009: rejected (return 0)`): server 0.3.7 tak buang dari kereta kau
     (pemain lain tak nampak); server open.mp (CI) hantar RemoveVehicleComponent ke kau.
5. (Pilihan) taip `/s8` lagi untuk ulang.
6. (Pilihan, warna server dikekalkan) naik **Infernus merah** (S6a), pandu ke Pay 'n' Spray Idlewood (~600 m barat
   daya Grove Street, ikon semburan di radar), masuk sampai pintu tutup + buka. Patut: kereta dibaiki tapi **warna kekal
   merah** (warna server, macam SA-MP PC; boleh berkelip sekejap). Wang dari langkah 8 cukup. Warna bertukar terus =
   tulis dalam laporan + rakaman.
7. Akhir sekali `/q`. Hantar: `log.txt` telefon (Files > MalayCity), rakaman skrin S8 langkah 1-10, isi konsol laptop.

## Baris log telefon yang dicari

- Langkah 1: `StreamInVehicle id N model 567 at (...) angle 90, colors 128/200, ...` + `StreamInVehicle id N mods: 0
  components, paintjob -1, body colors -1/-1, siren 1`.
- Langkah 2: `vehicle N (model 567): component 1010 added (ScmEvent)` (juga 1087, 1079), `vehicle N: paintjob 1 set
  (ScmEvent)`, `vehicle N: colors 135/240 (ScmEvent)`.
- Langkah 3: `RemoveVehicleComponent: vehicle N component 1087 removed`.
- Langkah 5: `StreamInVehicle id N mods: 2 components, paintjob 1, body colors 135/240, siren 1` +
  `component 1010 added (StreamIn)`, `component 1079 added (StreamIn)`.
- Langkah 7: `mod shop check (script 09D3, carmod1): we are not the driver, no mod shop`.
- Langkah 8: `mod shop check (script 09D3, carmod1): we are the driver, the mod shop can start`, `mod shop event:
  vehicle N enters Loco Low Co (interior 2), RPC 96 sent`, `mod shop event: vehicle N component C, RPC 96 sent`,
  `mod shop event: vehicle N paintjob P, RPC 96 sent`, `mod shop event: vehicle N colors A/B, RPC 96 sent`,
  `mod shop event: vehicle N leaves the mod shop, RPC 96 sent`. Server hantar balik ke semua: `component C added
  (ScmEvent)`, `paintjob P set (ScmEvent)`, `colors A/B (ScmEvent)`.
- Peranti kedua (pemain lain, penumpang kereta kau): `mod shop: X (id ..) enters Loco Low Co with vehicle N, we are a
  passenger: interior of the shop, controls off`, keluar `... leaves the mod shop with vehicle N, we are a passenger:
  interior 0, controls on`.

## Kalau pelik

- Langkah 1 warna rawak / warna berkelip: cari `StreamInVehicle id N model 567` dalam log (`colors 128/200`?). Hantar
  rakaman + log.
- Langkah 2 tiada roda / paintjob: cari `component 1079` dan `paintjob 1` dalam log. `not valid for this model` /
  `not added (...)` = hantar log.
- Langkah 6 hon tak hidupkan siren: cari `siren 1` dalam baris `StreamInVehicle id N mods` (tiada = server tak hantar
  addsiren). Hantar rakaman (bunyi).
- Langkah 7 Savanna jatuh tembus tanah / tenggelam / terapung lama di Loco Low Co (pindah jauh ~400 m, kolisi kawasan
  tu dimuat GTA sendiri): hantar rakaman + log (baris `SetVehiclePos`).
- Langkah 7 bengkel terbuka walau kau penumpang: cari `mod shop check (script 09D3` dalam log. **Tiada langsung** =
  `SAMP/script.img` bukan skrip SA-MP: semak saiz fail tu (Files > On My iPhone > MALAYCITY > SAMP > `script.img`):
  ~190 KB = SA-MP, ~550 KB = skrip GTA asal. Beritahu saiz.
- Langkah 8 bengkel tak buka: pastikan kereta betul-betul berhenti di pintu Loco Low Co (cuba undur sikit lalu masuk
  perlahan). Cari `we are the driver` dalam log. Hantar rakaman + log.
- Langkah 8 bengkel buka tapi konsol tiada `OnEnterExitModShop`: cari `mod shop event:` dalam log. Tiada = skrip bengkel
  tiada 09C6 (semak saiz `SAMP/script.img` macam atas). Ada tapi konsol tiada = hantar log + konsol.
- Crash bila masuk / keluar bengkel atau bila beli barang: hantar log (baris terakhir) + rakaman.
- Barang yang dibeli hilang lepas keluar bengkel: hantar rakaman + log (`RemoveVehicleComponent`).

## Uji tanpa telefon (CI)

Workflow `SA-MP test` (open.mp Linux + bot): bot `Test_D` taip `/s8` lepas S7b (~554 s selepas spawn). Pencetus
`modshop` 2 s lepas mesej langkah 8: game palsu buat event skrip carmod1 (09C6) untuk kereta yang dipandu, satu setiap
0.6 s: masuk Loco Low Co (interior 2), komponen 1010 + 1009 (pasang dulu pada kereta sendiri), paintjob 2, warna 3/1,
keluar. Semakan `Test_D`: StreamIn Savanna (model 567, warna 128 / 200, siren), komponen 1010 / 1087 / 1079 +
paintjob 1 + warna 135 / 240 dari server (RPC 96), RPC 57 buang 1087, StreamIn semula dengan 2 komponen + paintjob 1 +
warna badan 135 / 240 + siren, 6 event bengkel dihantar (RPC 96), RPC 57 buang 1009 (skrip tolak), done. `MC_Walker`
(kerusi belakang dari langkah 6, 15 Dis: kerusi depan bebas untuk Test_D tukar kerusi):
mod yang sama dari server, StreamIn semula, masuk bengkel sebagai penumpang (interior 2 + kawalan mati), paintjob 2 +
warna 3 / 1 dari server, keluar (interior 0 + kawalan hidup). Server: Savanna dicipta, slot komponen lepas
RemoveVehicleComponent, OnEnterExitModShop 1 / 0, OnVehicleMod 1010 + 1009 (ditolak), OnVehiclePaintjob 2,
OnVehicleRespray 3 / 1, langkah 9 kiraan + nitro 1010, done. Bengkel sebenar (skrip carmod1 GTA, menu, 09D3), rupa
komponen / paintjob / warna 128-255 dan bunyi siren hanya telefon boleh sahkan.

## Fungsi S8 ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras S8a (`source/samp/core/vehicle_mods.cpp`: StreamIn warna 0-255 + komponen + paintjob + warna badan, RPC 96 terima jenis 1-4 + hantar, RPC 57, warna server dikekalkan; `vehicle_components.cpp`: jadual komponen sah open.mp) | siap (CI 2270a21 lulus), tunggu uji | belum build (kod sama) | belum build (kod sama) |
| Jambatan S8a (`source/samp/game_mobile/vehicle_mods_gta.cpp`: REQUEST / ADD / REMOVE_VEHICLE_MOD, GIVE_VEHICLE_PAINTJOB, warna, siren addsiren; pintu #33-#36 09C6 / 09D3 / warna 128-255 / UsesSiren) | siap (CI 2270a21 lulus, build iOS), tunggu uji | belum build (kod + patch sama) | belum (jambatan GTA PC F6) |

## S8b: penumpang bergari (15 Dis 2026)

Batch kecil ikut bajet (had mingguan 92%): gari dalam kenderaan, sama client lama (19 Nov) + SA-MP PC / R5.
- **Hantar**: kau bergari (`SetPlayerSpecialAction` CUFFED) sambil jadi penumpang = sync penumpang 211 bit 7 hidup, pemain
  lain nampak tangan kau di belakang. Log `passenger sync: cuffed bit on (packet 211 bit 7)` / `off`.
- **Papar**: pemain lain penumpang dengan bit 7 = pose gari (pintu #27 S5b) pada ped dia dalam kenderaan. Log
  `passenger NAMA (id N) cuffed (sync 211 bit 7)` / `no longer cuffed`.
- Teras sahaja (`special_action.cpp` + `vehicles.cpp`), tiada pintu / jambatan / UI baru. Belum (**S8c**): keretapi,
  surfing kenderaan, drive-by penumpang.

### Uji (lepas `[TEST S8] done`, sebelum `/q`)

1. Taip `/s8b`. Hijau `[TEST S8B] /s8b received: the cuffed passenger test starts`. Mesej biru setiap langkah:

   | Langkah | Telefon patut nampak |
   |---|---|
   | 1 | kau dipindah ke jalan timur spawn, **kereta polis** muncul depan kau |
   | 2 | kau terus **duduk kerusi penumpang depan** kereta polis |
   | 3 | **tangan bergari di belakang** sambil duduk (5 s) |
   | 4 | gari dibuka, kau masih duduk |
   | 5 | kau keluar (animasi buka pintu) |

   Akhir: hijau `[TEST S8B] done`, kereta polis hilang.
2. Konsol laptop: `[TEST S8B] step 3: state 3 (passenger), vehicle N (police N), seat 1`. Bit 7 tak dibaca server
   (0.3.7 / open.mp): bukti hantar ada dalam log telefon.
3. Log telefon: `passenger sync: cuffed bit on (packet 211 bit 7)` lepas langkah 3, `... off` lepas langkah 4.
4. **Papar pemain lain** perlu peranti kedua (pemain lain bergari dalam kereta); NPC MC_Walker tak boleh jadi penumpang.
   CI uji dengan bot: MC_Walker nampak Test_D bergari dalam kereta polis.

Kalau pelik: tangan tak bergari di langkah 3: log tiada `cuffed bit on` = gari tak sampai (hantar log); ada log tapi pose
tak nampak = pose gari pintu #27 dalam kenderaan (hantar rakaman).

### CI

Test_D `/s8b` lepas `/s8` (Test_D 680 s): `cuffed bit on` + `off` + done. MC_Walker (690 s): `passenger Test_D (id 1)
cuffed (sync 211 bit 7)` + `no longer cuffed`. Server: langkah 3 penumpang kerusi 1 + done.

### Fungsi S8b ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Gari penumpang hantar + papar (`special_action.cpp` + `vehicles.cpp`, teras sahaja) | siap (CI 0123112), tunggu uji | belum build (kod sama) | belum build (kod sama) |

## S8c: surfing kenderaan (16 Dis 2026)

Satu item (separuh-separuh): berdiri atas kenderaan yang bergerak, sama client lama (`ProcessSurfing` /
`UpdateSurfing`, 21 Okt) + SA-MP PC / R5 (`ProcessSurfing`, `ApplySurfingPhysics`).
- **Kau menumpang**: berdiri atas kenderaan server yang **ada pemandu** (atau gerabak keretapi 569 / 570) dalam 30 m =
  sync on-foot bawa id kenderaan + kedudukan kau atas kenderaan. Lepas kayu bedik = kau **dikunci** atas kenderaan
  (tak tergelincir bila dia pecut / brek); tekan kayu bedik = kau berjalan atas kenderaan. Lompat = lepas. Server
  nampak (`GetPlayerSurfingVehicleID`). Log `surfing: on vehicle N (model M, has a driver), offset (x, y, z) ...` /
  `surfing: stopped on vehicle N (sebab)`.
- **Pemain lain menumpang**: ped dia diletak atas kenderaan ikut offset sync setiap frame (ikut kenderaan, tak tertinggal
  di belakang). Log `NAMA (id N) surfing on vehicle V, offset (...)` / `stopped surfing`.
- Henti juga bila naik kenderaan, mati, `SetPlayerPos`, kenderaan dibuang (macam R5).
- Belum: objek bergerak (fasa objek), **S8d** drive-by penumpang, **S8e** keretapi.

Teras baru `surfing.cpp`, jambatan baru `surf_gta.cpp` + `remote_gta.cpp` (papar). Tiada pintu / UI baru. NPC baru
`mc_surf.rec` (folder `npcmodes/recordings`, dalam artifact amx).

### Laptop

Ganti amx + **folder `npcmodes` penuh** (ada `mc_surf.rec` baru + `mc_walk.amx` baru). Konsol `phase S8c`.

### Uji (lepas `[TEST S8B] done`, sebelum `/q`)

1. Taip `/s8c`. Hijau `[TEST S8C] /s8c received: the vehicle surfing test starts`. Mesej biru setiap langkah:

   | Langkah | Telefon patut nampak | Kau buat |
   |---|---|---|
   | 1 | kau jatuh ke atas **bumbung Sultan putih** di jalan MC_Walker | **jangan sentuh kayu bedik** |
   | 2 | MC_Walker naik pandu Sultan: pecut ke barat ~30 m, brek, undur balik. Kau **kekal atas bumbung**, ikut kereta | diam (kayu bedik dilepas) |
   | 3 | (22 s semakan, tiada mesej) | boleh cuba jalan sikit atas bumbung lepas tu lepas kayu bedik |
   | 4 | MC_Walker keluar | - |
   | 5 | kau terus **duduk pemandu** Sultan | - |
   | 6 | MC_Walker **berdiri atas bumbung** Sultan kau | pandu **perlahan** ke barat ~30 m lalu balik: dia patut **ikut atas bumbung** |
   | 7 | (30 s semakan, tiada mesej) | terus pandu perlahan dekat situ |
   | 8 | ringkasan | - |

   Akhir: hijau `[TEST S8C] done`.
2. Konsol laptop:
   - langkah 4: `[TEST S8C] step 4: you surfed on vehicle 2 for N of 22 s, you moved D m with it` (N patut 18-22, D
     ~30 bila MC_Walker NPC pandu 30 m).
   - langkah 8: `[TEST S8C] step 8: MC_Walker surfed on vehicle 2 for N of 30 s, the Sultan moved D m` (N = 30 untuk
     NPC: rakaman sentiasa hantar id surf; D = jauh kau pandu).
3. Log telefon: `surfing: on vehicle 2 (model 560, has a driver), offset (...)` masa langkah 2, `surfing: stopped on
   vehicle 2 (...)` lepas langkah 4 (pemandu keluar) atau 5 (`in a vehicle`). Langkah 6: `MC_Walker (id 0) surfing on
   vehicle 2, offset (0.00, -0.30, 1.70)`.

### Kalau pelik

- Langkah 1 kau tak sampai atas bumbung (jatuh ke tepi / tertolak): naik semula (lompat dari bonet), langkah 2-3 masih
  jalan selagi kau atas bumbung.
- Langkah 2 kau tergelincir jatuh walaupun kayu bedik dilepas: log ada `surfing: on vehicle 2`? Tiada = kenderaan tak
  dikesan bawah ped (hantar log + rakaman). Ada tapi tetap jatuh = kunci tak cukup (hantar rakaman).
- Langkah 2 kau terkunci tak boleh jalan langsung: tekan kayu bedik patut boleh jalan atas bumbung; tak boleh = hantar
  rakaman.
- Langkah 4 N kecil (bawah 15): kau jatuh awal, atau MC_Walker lambat masuk.
- Langkah 6 MC_Walker berdiri di jalan (tak atas Sultan) dan tak ikut: log tiada `MC_Walker (id 0) surfing on vehicle 2`
  = `mc_surf.rec` tiada (salin folder `npcmodes` penuh) atau Sultan bukan kenderaan 2 (konsol `note: the Sultan is
  vehicle N`). Ada log tapi tak ikut = papar (hantar rakaman).
- Langkah 6 MC_Walker terapung sikit / kaki tenggelam dalam bumbung: offset rakaman NPC anggaran (z 1.7), biasa. Pemain
  sebenar hantar offset tepat.
- Langkah 6-7 MC_Walker hilang bila kau pandu jauh: dia luar strim (rakaman NPC duduk di tempat mula), pandu dekat sahaja.

### CI

Test_D `/s8c` lepas `/s8b` (Test_D 755 s): (A) Test_D atas bumbung, MC_Walker bot pandu 3 s ("walker: drive now"):
`surfing: on vehicle 2`, `FAKE surf_lock vehicle 2: ped moved with it`, `surfing: stopped on vehicle 2`; (B) Test_D
pandu ("drive" lepas langkah 6), MC_Walker atas bumbung: `MC_Walker (id N) surfing on vehicle 2`, `FAKE remote_surf
... shown on vehicle 2 at ...`. MC_Walker (765 s): nampak Test_D menumpang (A) + dia sendiri menumpang (B). Server:
langkah 4 + 8 (10-22 / 10-30 s menumpang, bergerak 10 m ke atas) + done.

### Fungsi S8c ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras surfing (`surfing.cpp`: kenderaan di bawah + pemandu, kunci / offset, isi sync 207, henti bila naik / mati / SetPlayerPos / dibuang; log pemain lain dalam `remote_players.cpp`) | siap (CI ff252ed lulus: PAWN + SA-MP test + iOS), tunggu uji | belum build (kod sama) | belum build (kod sama) |
| Jambatan surfing (`surf_gta.cpp`: garis turun, offset songsang matriks, kunci; `remote_gta.cpp` surf_remote: ped di matriks x offset, kolisi mati) | siap (CI ff252ed lulus, build iOS), tunggu uji | belum build (kod sama) | belum (jambatan GTA PC F6) |

## S8d: drive-by penumpang (16 Dis 2026)

Ikut client lama (22 Okt, fixes.inc FIX_DriveBy) + R5:
- **Kau**: penumpang dengan **sebarang senapang atau pistol yang ada peluru** (31 Dis: macam SA-MP PC; dulu Micro Uzi, MP5 dan Tec-9
  sahaja), tekan **H** (panel kekunci) = drive-by (task GTA `TASK_DRIVE_BY`): bidik keluar tingkap dengan kamera, butang tembak =
  tembak. **H lagi** = duduk semula. Tangan kosong, peluru habis atau bergari = drive-by tamat. Sync penumpang 211 bit 6 hidup, aim 203 setiap 100 ms. Log `drive-by on (H, weapon 28)`,
  `passenger sync: drive-by bit on (packet 211 bit 6)`, `drive-by off (H)`.
- **Pemain lain**: penumpang dengan bit 6 = pose drive-by (task drive-by AI) ke arah aim 203 dia, kesan tembakan
  (kilat, bunyi, kelongsong, tanpa peluru: S9) bila kekunci FIRE dalam 211. Log `passenger NAMA (id N) drive-by on (sync
  211 bit 6, weapon 28)`, `remote player N: drive-by with weapon 28`.
- Tiada pintu / UI baru (H sedia ada di panel S5b). Peluru drive-by sampai server = S9 (bullet sync 206).

### Uji (lepas `[TEST S8C] done`, sebelum `/q`)

1. Taip `/s8d`. Hijau `[TEST S8D] /s8d received: the passenger drive-by test starts`. Mesej biru setiap langkah:

   | Langkah | Telefon patut nampak | Kau buat |
   |---|---|---|
   | 1 | kau dipindah ke jalan timur spawn, **Greenwood** muncul | - |
   | 2 | kau **penumpang depan** dengan Micro Uzi | tekan **H**: badan keluar tingkap, bidik (6 s) |
   | 3 | - | gerak kamera, **tembak** keluar tingkap (8 s) |
   | 4 | - | tekan **H** lagi: duduk semula |
   | 5 | kau keluar, senjata hilang | - |

   Akhir: hijau `[TEST S8D] done`, Greenwood hilang.
2. Konsol laptop: `[TEST S8D] step 3: state 3 (passenger), vehicle N (Greenwood N), seat 1, weapon 28`, langkah 4
   `KEY_FIRE presses as a passenger: N` (N lebih 0 kalau kau tembak).
3. Log telefon: `drive-by on (H, weapon 28)`, `passenger sync: drive-by bit on (packet 211 bit 6)`, `drive-by off (H)`.
4. **Pemain lain drive-by** perlu peranti kedua; CI uji dengan bot (MC_Walker nampak Test_D drive-by + tembak).

Kalau pelik: H tak buat apa-apa: log `H: drive-by needs ...` (bukan senapang / pistol, atau peluru habis) / `not possible from this seat`
(tingkap tak boleh) / tiada log = H tak sampai (hantar log). Badan keluar tapi tak boleh tembak: hantar rakaman.

### CI

Test_D `/s8d` lepas `/s8c`: pencetus `key:h` (langkah 2), `fire` (langkah 3), `key:h` (langkah 4). Semakan Test_D
drive-by on / off + bit 6 on / off + done, MC_Walker `drive-by on` + `FAKE remote_driveby ... + fire` + `drive-by off`,
server langkah 3 penumpang Uzi + langkah 4 FIRE lebih 0 + done.

### Fungsi S8d ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Drive-by penumpang (`vehicles.cpp` + `weapons.cpp` + `keys.cpp`, jambatan `vehicle_gta.cpp` + `weapon_gta.cpp`) | siap (CI a9ad755), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |

## S8e: keretapi (17 Dis 2026)

Ikut client R5 (SA-MP 0.3.7 PC: `CVehicle` cabang keretapi, `CVehiclePool::ProcessWaitingList`, `ScrWorldVehicleAdd` /
`Remove`, `CRemotePlayer::UpdateTrain`, kamera keretapi, hook keluar keretapi). Client Android lama terlepas gerabak
(blok dikomen) dan keretapi pemain lain dulu beku.
- **Cipta**: server SA-MP / open.mp strim **lokomotif sahaja**. Brown Streak (538) / Freight (537) = keretapi GTA dengan
  **3 gerabak** (570 / 569), client sendiri beri gerabak id lokomotif **+1, +2, +3** (macam SA-MP 0.3.7). Trem (449) =
  seorang. Keretapi diletak di **landasan terdekat** dari kedudukan server, arah ikut sudut (> 180). Pemandu AI GTA
  dibuang. Buang lokomotif = gerabak sekali.
- **Kau pandu**: pecut / brek = keretapi jalan atas landasan (laju landasan dihantar dalam sync 200, medan "train
  speed"). Kamera **belakang keretapi** (GTA asal tukar ke kamera sinematik tepi landasan). Terlalu laju di selekoh =
  keretapi terbabas (perangai GTA, sama macam SA-MP).
- **Keluar**: butang keluar = **lompat 2.5 m** di sebelah keretapi (tiada animasi), **tiada `OnPlayerExitVehicle`**
  (macam SA-MP: server nampak dari sync atas kaki). Kamera kembali ke belakang kau.
- **Gerabak Brown Streak** (570) dengan butang kerusi (PC: G) = **duduk terus** (macam SA-MP, tiada jalan ke
  pintu).
- **Pemain lain pandu**: keretapi ikut laju landasan sync dia; jauh lebih 10 m = diletak semula atas landasan.
- Tiada pintu / UI baru. Surfing atas gerabak (S8c) kini dapat id gerabak.

### Uji (lepas `[TEST S8D] done`, sebelum `/q`)

1. Taip `/s8e`. Hijau `[TEST S8E] /s8e received: the train test starts`. Mesej biru setiap langkah:

   | Langkah | Telefon patut nampak | Kau buat |
   |---|---|---|
   | 1 | kau dipindah ke **Unity Station** (selatan LS), Brown Streak + 3 gerabak atas landasan | - |
   | 2 | kau **pemandu** lokomotif, kamera belakang keretapi | tahan **pecut** (7 s): keretapi jalan |
   | 3 | - | **brek** sampai berhenti |
   | 4 | - | tekan butang **keluar**: kau lompat 2.5 m ke sebelah |
   | 5 | kamera belakang kau semula | - |
   | 6 | kau duduk dalam **gerabak 1** (MC_Walker NPC tak pandu: tiada rakaman landasan) | - |
   | 7 | - | - |
   | 8 | kau keluar gerabak (lompat 2.5 m) | - |

   Akhir: hijau `[TEST S8E] done`, keretapi + gerabak hilang.
2. Konsol laptop: `[TEST S8E] step 1: Brown Streak N created, carriages N+1 N+2 N+3 (models 570 570 570)`, langkah 3
   `state 2 (driver) ... the train is X m from its spawn point` (X besar kalau kau pandu), langkah 5 `state 1 (on
   foot), OnPlayerExitVehicle calls for the train: 0`, langkah 7 `you sit in vehicle N+1 seat 1 (state 3)`.
3. Log telefon: `train N (model 538): carriages ... created by the client with the locomotive, like SA-MP 0.3.7 (3 of
   3)`, `train N: camera behind the train`, `train N moving: train speed ...`, `exit train N: jumped out 2.5 m beside
   it (no RPC 154, like SA-MP)`, `left train N: camera behind the player again`, `StreamOutVehicle id N: train removed
   with its carriages`.
4. **Pemain lain pandu keretapi** perlu peranti kedua (atau server awam yang ada keretapi); CI uji dengan bot.

Kalau pelik: keretapi tiada: log `StreamInVehicle id N model 538: could not be created` (model / landasan tak dimuat:
hantar log). Gerabak tiada: log `(0 of 3)`. Kamera sinematik tepi landasan masa pandu: log `camera behind the train`
tiada = hantar log. Keretapi muncul jauh dari Unity Station: landasan terdekat lain (hantar gambar peta).

### CI

Test_D `/s8e` lepas `/s8d`: pencetus `drive` (langkah 2, laju landasan 0.100 dalam sync 200), `exit` (langkah 4).
MC_Walker bot dipindah dekat keretapi, pandu bila mesej `walker: drive the train now` (langkah 6). Semakan: Test_D 4 id
(lokomotif + 3 `FAKE train_carriage`), kamera keretapi, laju landasan dihantar, keluar tanpa RPC 154 (2 kali), kamera
dipulih, StreamIn gerabak dikekalkan, laju landasan MC_Walker diterima, StreamOut buang keretapi + gerabak; MC_Walker
nampak keretapi + Test_D pandu + Test_D penumpang gerabak + pandu sendiri; server 4 id model 570, jarak keretapi lebih
5 m (2 kali), tiada `OnPlayerExitVehicle`, done.

### Fungsi S8e ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Keretapi: cipta + gerabak id + 1..3 + buang (`vehicles.cpp`, jambatan `vehicle_gta.cpp`) | siap (CI 5482b91), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Pandu (laju landasan sync 200), kamera belakang keretapi, keluar lompat 2.5 m tanpa RPC 154 | siap (CI 5482b91), tunggu uji akhir | belum build (kod sama) | belum |
| Pemain lain pandu keretapi (`remote_vehicle_gta.cpp` R5 UpdateTrain) | siap (CI 5482b91), tunggu uji akhir | belum build (kod sama) | belum |
