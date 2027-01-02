# Panduan uji S9: senjata + mati

S9 dibahagi 3 batch (17 Dis 2026): **S9a** mati + letupan + stunt bonus, **S9b** peluru + rosak (bullet sync 206,
Give/TakeDamage 115, kita mangsa, friendly fire), **S9c** kill feed (55, UI baru: demo gambar dulu).

Keputusan user 16 Dis: uji telefon sekali di hujung (server SA-MP awam besar); panduan ni untuk ujian akhir + rujukan.
Server ujian laptop (`mc_test`): konsol `phase S9k`, pulau `MALAYCITY TEST S9k`.

## S9a: mati + letupan + stunt bonus (17 Dis 2026)

Ikut client lama:
- **Kau mati** (RPC 53): sebab + **pembunuh** (client lama `FindDeathReasonAndResponsiblePlayer` penuh): ditembak / letupan
  oleh pemain lain (ped dia, atau pemandu kenderaan server dia), dilanggar kenderaan yang dipandu pemain lain (49), jatuh /
  langgar (54, pemandu kalau ada), lemas (53), lain 255. Log `death #N: RPC 53 sent (reason R, killer NAMA (id N))`.
  Pemain lain tembak kau betul-betul (peluru) = S9b; sekarang pembunuh dikesan bila kenderaan dia langgar kau.
- **Pemain lain mati** (RPC 166): ped dia jatuh mati (TASK_DIE, tanpa kepala pecah: ped kita bukan CPlayerPed). Dalam kenderaan
  (sejak 2 Jan 2027): terkulai di kerusinya atau jatuh keluar, macam di skrinnya sendiri. Mayat kekal sampai dia spawn semula
  (server strim semula). Log `WorldPlayerDeath: NAMA (id N) died, death animation`.
- **CreateExplosion** (RPC 79): letupan GTA (jenis 0..13, tanpa pemilik, bunyi), goncang kamera ikut R5 (jejari biasa =
  tiada goncang). Log `CreateExplosion type T at (...), radius R (camera shake S)`.
- **EnableStuntBonusForPlayer** (RPC 104): dicatat sahaja, tiada kesan di mobile (sama client lama: kosong).
- Tiada pintu / UI baru.

### Uji (`/s9a`, lepas S8e)

1. Taip `/s9a`. Hijau `[TEST S9A] /s9a received: the death + explosion test starts`. Mesej biru:

   | Langkah | Telefon patut nampak |
   |---|---|
   | 1 | kau dipindah ke jalan timur spawn, MC_Walker dekat |
   | 2 | **kau mati** (SetPlayerHealth 0), lepas tu spawn semula |
   | 3 | **letupan kecil** 12 m di timur kau |
   | 4-5 | (log sahaja) stunt bonus off / on |

   Akhir: hijau `[TEST S9A] done`.
2. Konsol laptop: `[TEST S2] OnPlayerDeath id N, killer 65535, reason 255` (tiada pembunuh: SetPlayerHealth) dan
   `[TEST S9A] step 3: CreateExplosion type 12 at (...)`.
3. Log telefon: `death #N: RPC 53 sent (reason 255, no killer)`, `CreateExplosion type 12 ...`,
   `EnableStuntBonusForPlayer: off` / `on`.
4. Pembunuh pemain lain + pemain lain mati perlu peranti kedua (NPC tak boleh mati / tembak): CI uji dengan bot.

Kalau pelik: letupan tak nampak (log tiada `CreateExplosion` = RPC tak sampai; ada log = hantar rakaman); kau mati
masa letupan (letupan terlalu dekat: hantar log).

### CI

Test_D `/s9a` lepas `/s8e`: pencetus `shotby` (langkah 1: game palsu ingat MC_Walker sebagai penembak, Desert Eagle 24)
→ RPC 53 `reason 24, killer MC_Walker` → server `[TEST S9A] OnPlayerDeath: Test_D killed by MC_Walker, reason 24`;
MC_Walker `WorldPlayerDeath: Test_D ... died` + `FAKE remote_die`; letupan + stunt bonus dalam log Test_D.

### Fungsi S9a ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Mati + letupan + stunt (`combat.cpp`, `local_player.cpp`, `remote_players.cpp`; jambatan `player_gta.cpp`, `remote_gta.cpp`, `combat_gta.cpp`) | siap (CI f93011c), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |

## S9b: peluru + rosak + friendly fire (17 Dis 2026)

Client lama (macam SA-MP PC) pasang hook pada `CWeapon::FireInstantHit` / `ProcessLineOfSight` /
`ComputeDamageResponse`. Kita tiada hook: 3 pintu satu baris (`source/doors/README.md` #37-#40), kod dalam
`source/samp/core/combat.cpp` + `source/samp/game_mobile/combat_gta.cpp`.
- **Tembakan kau** (paket 206): setiap das peluru (pistol, SMG, senapang, senapang patah, minigun, sniper teropong,
  drive-by penumpang) dihantar ke server: kena pemain (jenis 1, termasuk badan penunggang motosikal), kenderaan (2, termasuk orang
  dalam kereta), objek server (3), dinding / tiada apa-apa (0). Senapang patah: satu paket setiap das. Pemandu tak hantar (SA-MP sama).
  **31 Dis 2026 (banding dengan samp.dll R5, `docs/KAJIAN_R5.md`)**: fX fY fZ ikut paksi badan / kenderaan yang kena bila lag
  compensation server 1 (beza dunia bila 2, tiada 206 bila mati); tembakan rapat bawah 1 m tetap dikira; sniper kena serta-merta
  tanpa gegaran kamera.
  Server panggil `OnPlayerWeaponShot`. Log `bullet sync sent (packet 206) #N: weapon W, hit ...`.
- **Rosak** (RPC 115): semua rosak ped yang GTA kira (peluru, tumbukan, pisau, letupan, api, langgar, jatuh, lemas):
  - kau cederakan pemain lain = `GiveDamage` (`OnPlayerGiveDamage`); nyawa ped dia di skrin kau **tak** berubah (nyawa dia
    ikut sync dia, mati ikut RPC 166 S9a),
  - kau kena = `TakeDamage` dengan penyerang (`OnPlayerTakeDamage`), nyawa kau turun macam GTA biasa.
  Jumlah = rosak GTA x 0.33 (Desert Eagle 46.2, M4 9.9, Colt 8.25). Log `GiveDamage to ...` / `TakeDamage from ...`.
- **Peluru pemain lain** (206 dari server): jejak peluru + kesan hentaman (darah, kaca, debu / percikan ikut permukaan,
  bunyi). Kena kau = rosak kau (senapang patah: kira pelet GTA sendiri); kena kenderaan yang kau pandu = rosak kenderaan
  / tayar pecah. Log `bullet from NAMA (id N): weapon W, hit ...`. **S9e ganti** lukisan sendiri ni dengan peluru GTA
  sebenar (bawah).
- **Friendly fire**: pasukan sama (`SetPlayerTeam`, bukan 255) = tiada rosak dua hala. RPC 115 tetap dihantar macam SA-MP
  PC (audit 22 Dis; server dengan sistem rosak sendiri bergantung pada `OnPlayerGiveDamage`). `EnableVehicleFriendlyFire`: rakan sepasukan tak boleh rosakkan kenderaan kau. Log `my team: A -> B` dan
  `friendly fire: NAMA (id N) is in my team T, no damage ...`.
- Belum: objek (jenis 3/4, tunggu objek S12), roket / bom tangan / api pemain lain (ped dia belum menembak projektil
  sendiri), server dengan lag compensation mati (peluru 206 tak dihantar server; jarang di server awam).

### Uji (`/s9b`, lepas S9a)

1. Taip `/s9b`. Hijau `[TEST S9B] /s9b received: the bullet + damage test starts`. Mesej biru:

   | Langkah | Telefon patut nampak |
   |---|---|
   | 1 | kau dipindah, Desert Eagle di tangan, MC_Walker 4 m timur |
   | 2 | **tembak MC_Walker** (bidik + tembak): konsol `OnPlayerWeaponShot` + `OnPlayerGiveDamage ... 46.2` |
   | 3 | tembak dinding / jalan: konsol `OnPlayerWeaponShot ... hit type 0` |
   | 4 | kau + MC_Walker pasukan 3: tembak dia lagi = konsol `OnPlayerWeaponShot` + `OnPlayerGiveDamage`, nyawa tak turun |
   | 5 | pasukan dibuang |

   Akhir: hijau `[TEST S9B] done`. NPC laptop tak menembak / menumbuk: rosak dari pemain lain + peluru pemain lain perlu
   peranti kedua (atau server awam); CI uji dengan bot.
2. Konsol laptop: `[TEST S9B] OnPlayerWeaponShot: NAMA weapon 24 hit type 1 id N (MC_Walker) ...`,
   `[TEST S9B] OnPlayerGiveDamage: NAMA -> MC_Walker 46.2 weapon 24 body part B`.
3. Log telefon: `bullet sync sent (packet 206)`, `GiveDamage to MC_Walker`, `my team: 255 -> 3 (SetPlayerTeam)`,
   `friendly fire: MC_Walker ... no damage given`.

Ujian akhir server awam (peranti kedua / pemain lain): tembak orang (nyawa dia turun di skrin dia, server nampak
rosak), kena tembak (jejak peluru dia nampak, nyawa kau turun, darah), kenderaan kau ditembak (rosak / tayar pecah),
rakan sepasukan tak boleh cederakan kau.

Kalau pelik: tembakan kau tak mencederakan orang (log tiada `bullet sync sent` = pintu #37 tak jalan: hantar log;
ada log tapi server tiada `OnPlayerWeaponShot` = server tolak, contoh lag compensation mati); kau tak cedera bila
ditembak (log tiada `bullet from` = peluru tak sampai; ada `hit me (damage)` tapi nyawa tak turun = hantar log + rakaman).

### CI

Test_D `/s9b` lepas `/s9a`: pencetus `hit` (pintu #37 + #38 palsu: 206 kena MC_Walker + GiveDamage 46.2), `miss`
(206 jenis 0, dinding 20 m), `hurt` (pintu #38 palsu: MC_Walker tumbuk, 3.3 senjata 0). MC_Walker terima 206 →
`hit me (damage)` → TakeDamage 46.2 → server `OnPlayerTakeDamage: MC_Walker from Test_D 46.2`. Langkah 4 pasukan 3:
`hit` + `hurt` tiada rosak dua-dua pihak (`friendly fire: ... RPC 115 sent`, `hit me: same team 3, no damage`); server
semak **tepat dua kali** setiap `OnPlayerGiveDamage` / `OnPlayerTakeDamage` (langkah 2 atau 5 + langkah 4). Langkah 5: `hurt`
kena → `OnPlayerTakeDamage: Test_D from MC_Walker 3.3 weapon 0`.

### Fungsi S9b ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Peluru 206 + rosak 115 + friendly fire (`combat.cpp`, `remote_players.cpp`; jambatan `combat_gta.cpp`; pintu #37-#39) | siap (CI bae5098), tunggu uji akhir | belum build (kod + patch sama) | belum (jambatan GTA PC F6) |

## S9c: kill feed (17 Dis 2026)

Rupa: **gaya A** (pilihan user 4 Dis untuk app lama, 17 Dis untuk S9c): baris serong gelap di kanan skrin (bawah chat,
atas TALK), paling banyak 3 baris, setiap baris hilang lepas 6 s, baris yang melibatkan kau merah. **Tiada notifikasi
pulau atas** untuk bunuh / mati (user 17 Dis: "notification aku tak mahu kat atas"). Gambar: `tools/demo/check_killfeed.py`.
Kod: `source/samp/core/kill_feed.cpp` (teras, tiada kod GTA, tiada pintu baru) + `source/ui/mcui/index.html` (`addKill`).
- **RPC 55** (`SendDeathMessage`, `SendDeathMessageToPlayer`): pembunuh (warna pemain) + ikon senjata + mangsa (warna
  pemain). Tiada pembunuh = ikon + mangsa. Sebab 200 = ikon masuk server (biru), 201 = keluar server (merah).
  - mangsa `INVALID_PLAYER_ID` (65535) = tiada apa-apa (SA-MP sama),
  - mangsa tak bersambung = **baris kosong**: tak nampak, tolak baris lama keluar (cara server kosongkan senarai; open.mp
    hantar mangsa 1000 untuk `SendDeathMessage(x, INVALID_PLAYER_ID, y)`). Client Android lama abaikan baris ni.
  - Log `DeathMessage: A (id N) killed B (id M), reason R -> kill feed` (+ `you killed` / `you died`), `no killer`,
    `empty line`. Paling banyak 100 baris log setiap sambungan (server awam besar hantar banyak).
- **Fon ikon senjata** `gtaweap3.ttf` (fail SA-MP, **tak masuk repo**): client baca dari folder data
  `SAMP/fonts/gtaweap3.ttf` (atau `gtaweap3.ttf` terus dalam folder data, macam folder SA-MP PC) dan hantar ke mcui
  sekali bila UI siap dimuat. Log `kill feed: weapon font SAMP/fonts/gtaweap3.ttf (103552 bytes) sent to mcui` dan
  `mcui: weapon font loaded [103552], the kill feed shows SA-MP weapon icons`. Tiada fon: nama senjata pendek dalam tag
  kecil ganti ikon (`M4`, `DEAGLE`, `DROWN`), log `weapon font gtaweap3.ttf not found`.

### Perlu dari kau (sekali): fon dalam hosting

1. Ambil `gtaweap3.ttf`: folder SA-MP PC (sebelah `gta_sa.exe`) atau APK lama MALAYCITY (`assets/mcui/f/gtaweap3.ttf`).
2. Upload ke hosting mobile: `mobile/files/samp/fonts/gtaweap3.ttf` (**dah ada** sejak 27 Dis; `samp` atau `SAMP` sama sahaja).
   `manifest.php` masukkan fail tu sendiri, launcher muat turun ke telefon.
3. Buka `https://malaycity.com/mobile/manifest.php?lapor` (kalau guna mod lapor): pastikan tiada ralat.

### Uji (`/s9c`, lepas S9b)

1. Taip `/s9c`. Hijau `[TEST S9C] /s9c received: the kill feed test starts`. Mesej biru + kill feed kanan skrin:

   | Langkah | Telefon patut nampak (kill feed) |
   |---|---|
   | 1 | nama kau jadi biru muda, MC_Walker merah (warna pemain) |
   | 2 | `MC_Walker [ikon M4] NAMA_KAU`, baris merah (kau mati) |
   | 3 | `NAMA_KAU [ikon Deagle] MC_Walker`, baris merah (kau bunuh) |
   | 4 | `[tengkorak] NAMA_KAU` (lemas, tiada pembunuh) |
   | 5 | `[ikon masuk biru] NAMA_KAU` + `[ikon keluar merah] MC_Walker` |
   | 6 | `MC_Walker [ikon sniper] NAMA_KAU` (kau sahaja nampak: `SendDeathMessageToPlayer`) |
   | 7 | 3 mesej kosong: **semua baris lama hilang terus** |
   | 8 | kau mati betul (nyawa 0): baris `[tengkorak] NAMA_KAU` (OnPlayerDeath hantar `SendDeathMessage`, sebab 255) |

   Tiada MC_Walker (NPC laptop tak masuk): baris langkah 2 / 6 tanpa pembunuh, langkah 3 `NAMA_KAU [Deagle] NAMA_KAU`.
   Akhir: hijau `[TEST S9C] done`. Tiada notifikasi di pulau atas sepanjang ujian.
2. Konsol laptop: `[TEST S9C] OnPlayerDeath: SendDeathMessage(65535, N, 255) sent to everyone`.
3. Log telefon: `kill feed: weapon font ... sent to mcui`, `mcui: weapon font loaded`, `DeathMessage: MC_Walker (id N)
   killed NAMA_KAU (id M), reason 31, you died -> kill feed`, `empty line` x3.

Ujian akhir server awam: bunuh orang / kena bunuh / orang masuk keluar server (kebanyakan server hantar 200 / 201): baris
muncul dengan ikon senjata betul, nama ikut warna pemain, baris kau merah, hilang lepas 6 s.

Kalau pelik: kotak ikon tunjuk tulisan (`M4`, `DEAGLE`) = fon tiada dalam data (log `weapon font gtaweap3.ttf not
found`: semak hosting langkah atas) atau WebView tolak fon (log `mcui: weapon font failed ...`: hantar log); tiada baris
langsung = log tiada `DeathMessage:` (server tak hantar) atau ada log tapi tiada baris (hantar log + rakaman skrin).

### CI

Test_D `/s9c` lepas `/s9b`. Folder data Test_D ada fon palsu `SAMP/fonts/gtaweap3.ttf` (2053 bait, kepala TrueType):
`UI wfont base64 2740 chars, decodes to 2053 bytes, same as the data file: yes` (base64 teras dinyahkod + dibanding fail)
dan `mcui: weapon font loaded [2053]`. MC_Walker tiada fon: `weapon font gtaweap3.ttf not found`. JSON mcui disemak
penuh (nama, warna 3EE6FF / FF2E4D, sebab, `me`), 3 baris kosong (`UI kill {"e":1}`), dan MC_Walker **tiada** mesej
sebab 34 (`SendDeathMessageToPlayer` untuk Test_D sahaja, semakan baru `none:`). Server: OnPlayerDeath hantar
`SendDeathMessage(65535, N, 255)` bila Test_D mati (Test_D: `reason 255, no killer, you died`). CI tempatan 17 Dis
12:23: 5 bot 0 gagal, server 131/131.

### Fungsi S9c ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Kill feed RPC 55 + fon gtaweap3.ttf dari data (`kill_feed.cpp`, mcui `addKill`) | siap (CI 5850b98), tunggu uji akhir + fon dalam hosting | belum build (kod sama, mcui sama) | belum (lapisan UI PC F6) |

## S9d: tumbukan + drive-by pemandu pemain lain (17 Dis 2026)

Dari semakan semula (`docs/SAMP_TERTINGGAL.md` A1 + A2; S9d asal A1-A4 dipecah dua, A3 + A4 = S9e). Client SA-MP PC
jadikan pemain lain `CPlayerPed` dengan pad sendiri, jadi GTA sendiri buat tumbukan + drive-by pemandu dia. Ped pemain
lain kita ped skrip, jadi task GTA diberi terus (tiada hook, tiada pintu baru). Kod: teras `weapons.cpp`, jambatan
`weapon_gta.cpp` + `vehicle_gta.cpp` (hantar).
- **Tumbukan / senjata jarak dekat pemain lain** (tangan, buku lima, kayu besbol, pisau, katana, gergaji, hadiah: senjata
  0-15): setiap kali kekunci FIRE baru ditekan dalam sync 207 = satu serangan (macam pad PC). Ped dia serang dengan task
  tumbuk GTA (`CTaskSimpleFight`, dikawal setiap frame macam pemain GTA; dilepas bila dia bergerak / tukar senjata / 2 s
  tanpa serangan). Kena kau = rosak GTA biasa: nyawa turun + `TakeDamage` (pintu #38). Gerak serangan (1 / 2 / 3)
  dipilih AI GTA, mungkin lain sikit dari skrin dia; kena atau tak dikira di telefon kau, macam SA-MP. Log
  `NAMA (id N) melee attack #K with weapon W (KEY_FIRE pressed)`, `remote player N: melee attack #K (weapon W)`.
- **Drive-by pemandu**:
  - Kau memandu dengan Micro Uzi / MP5 / Tec-9 + butang tembak kiri / kanan GTA: sync 200 bawa `KEY_LOOK_LEFT` /
    `KEY_LOOK_RIGHT` + `KEY_FIRE` (macam pad PC), jadi server + pemain PC nampak kau drive-by. Pemandu tak hantar peluru
    206 (SA-MP sama: `OnPlayerWeaponShot` tiada untuk pemandu); peluru kau kena orang = `GiveDamage`.
  - Pemain lain memandu + drive-by: animasi GTA condong keluar tingkap (kiri / kanan; motosikal boleh ke depan), peluru
    GTA sebenar 70 ms sekali dengan auto aim drive-by GTA (macam `CVehicle::DoDriveByShootings`). Kena kau = nyawa turun
    + `TakeDamage`. Log `driver NAMA (id N) drive-by left + fire (weapon 28, ...)`,
    `remote player N: driver drive-by shot #K (weapon 28, GTA bullet)`.
  - Tiada drive-by pemandu (sama GTA): heli, kapal terbang (kecuali Vortex), Rhino, SWAT, bomba, keretapi.
- **Dibaiki dari S8d**: senjata pemain lain yang ditukar **dalam** kenderaan dulu tak dipakai langsung (penumpang
  drive-by pegang senjata lama / tiada). Kini senjata dipakai dalam kenderaan bila drive-by.
- Belum (S9e): tembakan semula peluru pemain lain dengan peluru GTA sebenar macam PC (A3), server lag compensation mati
  (A4).

### Uji (`/s9d`, lepas S9c)

Langkah 2 perlu pemain kedua sebenar (NPC laptop tak boleh menyerang): peranti kedua, atau buat masa uji akhir di server
awam. Taip `/s9d`. Hijau `[TEST S9D] /s9d received: the melee + driver drive-by test starts`. Mesej biru:

| Langkah | Telefon patut nampak |
|---|---|
| 1 | kau dipindah, MC_Walker 1.5 m depan kau pegang kayu besbol |
| 2 | (pemain kedua) dia hayun kayu: kau kena, nyawa turun; konsol `OnPlayerTakeDamage: NAMA from MC_Walker 9.9 weapon 5` lebih kurang |
| 3 | tekan butang tumbuk depan dia: konsol `OnPlayerGiveDamage: NAMA -> MC_Walker ... weapon 0` |
| 4 | kau duduk pandu Greenwood (arah barat) dengan Micro Uzi, MC_Walker 6 m di kiri |
| 5 | tahan butang **tembak kiri**: condong + tembak keluar tingkap kiri; konsol `OnPlayerKeyStateChange: NAMA drive-by keys LOOK_LEFT + FIRE as the driver, weapon 28` (+ `OnPlayerGiveDamage ... weapon 28` kalau kena) |
| 6 | kau dikeluarkan dari kereta |
| 7 | kereta dibuang |

Akhir: hijau `[TEST S9D] done`.

Ujian akhir server awam: orang tumbuk / pukul kau (animasi serangan nampak, nyawa turun), kau tumbuk orang, orang
drive-by kau dari kereta (dia condong keluar tingkap + tembak, kau cedera), kau drive-by orang (butang tembak kiri /
kanan, orang lain nampak kau condong + tembak).

Kalau pelik: kena tumbuk tapi nyawa tak turun (log ada `melee attack` tapi tiada `TakeDamage from` = hantar log +
rakaman); orang tumbuk tapi ped dia diam (log tiada `melee attack` = FIRE tak sampai atau senjata dia bukan jarak dekat);
drive-by orang tak nampak (log tiada `driver ... drive-by` = dia bukan guna SMG / tiada kekunci LOOK); drive-by kau tak
nampak di skrin orang (konsol tiada `drive-by keys LOOK_LEFT + FIRE` = hantar log).

### CI

MC_Walker pegang kayu besbol (`GivePlayerWeapon` 5), mesej `walker: swing the bat now` = pencetus `swing` (KEY_FIRE
0.4 s dalam 207): Test_D nampak serangan (`melee attack ... weapon 5`), game palsu kira kena (dalam 5 m) = TakeDamage 9.9;
MC_Walker sendiri hantar GiveDamage. Test_D `swing` lepas langkah 3 (tangan): sebaliknya. Test_D pandu Greenwood +
Micro Uzi, `driveby:left` lepas langkah 5 = KEY_LOOK_LEFT + KEY_FIRE 2 s dalam 200: MC_Walker nampak `driver Test_D ...
drive-by left + fire (weapon 28`, peluru palsu kena dia (30 m) = TakeDamage 9.9 weapon 28; Test_D GiveDamage weapon 28.
Server semak setiap GiveDamage / TakeDamage **tepat sekali** dan kekunci LOOK_LEFT + FIRE pemandu sampai
`OnPlayerKeyStateChange`. Task tumbuk + animasi / peluru drive-by GTA sebenar = jambatan iOS (dibina CI iOS), disahkan
masa uji akhir.

### Fungsi S9d ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Tumbukan pemain lain + drive-by pemandu (`weapons.cpp`, `weapon_gta.cpp`, `vehicle_gta.cpp`) | siap (CI 1464d3b), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |

## S9e: peluru pemain lain = peluru GTA sebenar (17 Dis 2026)

Dari semakan semula (`docs/SAMP_TERTINGGAL.md` A3 + A4). SA-MP PC (dan client lama) main semula peluru pemain lain
dengan `CWeapon::FireInstantHit` dari ped dia, dan hook garis tembakan supaya peluru lalu titik yang dia kena di skrin
dia. Kita tiada hook: pintu satu baris #40 dalam `FireInstantHit` (`source/doors/README.md`), kod `combat_gta.cpp` +
`weapon_gta.cpp`.
- **Lag compensation hidup** (lalai server SA-MP / open.mp): setiap 206 = ped dia tembak peluru GTA sebenar (gantikan
  lukisan sendiri S9b). Garis lalu titik kena dia (titik x 2 - asal, macam PC): kalau dia kena kau, peluru lalu badan
  kau di skrin kau. GTA sendiri buat semua: jejak, darah, kaca kedai pecah, tayar pecah, rosak kenderaan, percikan
  air, pelet senapang patah, peluru kena penumpang dalam kenderaan. Kena kau = rosak GTA biasa → `TakeDamage`
  (pintu #38; pasukan sama disekat di situ). 206 yang tak kena orang / kenderaan tak boleh kena kau (macam SA-MP).
  Belum spawn = peluru tak kena kau. `EnableVehicleFriendlyFire` + pasukan sama = peluru lalu kenderaan kau. Log
  `remote player N: bullet replay #K (weapon W, GTA bullet): hit me / hit player 3 / hit vehicle 12 / hit the world`.
- **Lag compensation mati** (`lagcompmode 0`; server tak hantar 206): setiap tembakan pemain lain yang telefon nampak
  (ikut animasi + kekunci FIRE dia, S5c; drive-by penumpang S8d) jadi peluru GTA dari muncung ke titik bidik dia; kau
  kira sendiri kena atau tak (macam SA-MP PC). Log `lag compensation 0: no packet 206, ...` (masa masuk server) dan
  `remote player N: shot #K (weapon W, GTA bullet, lag compensation off): hit me`.
- Kesan tembakan (kilat, asap, bunyi, kelongsong) kekal ikut animasi dia (S5c), jadi tiada kilat berganda.
- Belum: objek (jenis 3/4, tunggu S12). Roket / bom tangan / api pemain lain = S9f (bawah).

### Uji (`/s9e`, lepas S9d)

Lag compensation hidup perlu pemain kedua sebenar bernama `MC_Walker` (telefon kedua) atau buat masa uji akhir di
server awam. NPC laptop tak hantar 206: dengan NPC, uji lag compensation **mati** (`lagcompmode 0` dalam `server.cfg`,
restart server). Taip `/s9e`. Hijau `[TEST S9E] /s9e received: the GTA bullet test starts`. Mesej biru:

| Langkah | Telefon patut nampak |
|---|---|
| 1 | kau dipindah ke jalan depan rumah CJ, MC_Walker 5 m utara muka ke kau |
| 2 | dia tembak kau (NPC: rakaman M4 + Desert Eagle 8 s): **darah**, jejak peluru dari pistol dia, nyawa turun; konsol `OnPlayerTakeDamage: NAMA from MC_Walker ...` |
| 3 | kau duduk dalam Sultan 10 m selatan dia, dia tembak kereta: percikan peluru di badan kereta, nyawa kereta turun (NPC: Desert Eagle kena kereta) |
| 4 | kau dikeluarkan dari kereta |
| 5 | kereta dibuang |

Akhir: hijau `[TEST S9E] done`. Lag compensation hidup + NPC = tiada peluru langsung (betul: NPC tiada 206).

Ujian akhir server awam: kena tembak dari jauh (darah keluar di badan kau, nyawa turun ikut senjata), tembakan orang
kena dinding / kereta di tempat yang sama dia nampak, senapang patah orang = beberapa pelet, orang tembak tayar kereta
kau = tayar pecah.

Kalau pelik: kena tembak tapi tiada darah / nyawa tak turun (log `bullet replay ... hit the world` / `hit nothing` =
garis tak lalu badan kau, hantar log + rakaman; `cancelled (...)` = sebab dalam kurungan); log tiada `bullet replay`
langsung (log ada `bullet from` = ped penembak tiada di skrin; tiada `bullet from` = server tak hantar 206, semak
`lag compensation` dalam log).

### CI

MC_Walker pegang Desert Eagle, mesej `walker: shoot me now` = pencetus `hit` (206 jenis 1 kena Test_D + GiveDamage
46.2); Test_D terima 206 → `hit me (damage)` → game palsu (pintu #38) → TakeDamage 46.2. Test_D duduk dalam Sultan,
`walker: shoot the car now` = pencetus baru `hitcar` (206 jenis 2): Test_D `hit my vehicle N (vehicle damage)`. Server
semak GiveDamage / TakeDamage **tepat sekali** + `OnPlayerWeaponShot` jenis 1 dan 2. Dua-dua client: `FAKE lag
compensation 1` (InitGame sampai ke game). Peluru GTA sebenar (pintu #40, garis, darah, rosak) = jambatan iOS (dibina CI
iOS), disahkan masa uji akhir.

### Fungsi S9e ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Peluru pemain lain = peluru GTA (main semula 206 + lag compensation mati; `combat_gta.cpp`, `weapon_gta.cpp`, pintu #40) | siap (CI d859c66), tunggu uji akhir | belum build (kod + patch sama) | belum (jambatan GTA PC F6) |

## S9f: roket, bom tangan, molotov, satchel, api pemain lain (17 Dis 2026)

Dari semakan semula (`docs/SAMP_TERTINGGAL.md` A5; S9f asal dipecah dua: senjata kenderaan + C4 = S9g). SA-MP **tiada
sync projektil**: setiap game buat roket / bom tangan / api pemain lain sendiri ikut senjata + kekunci dia (client PC:
pemain lain CPlayerPed dengan pad sendiri). Ped kita ped skrip dengan 0 peluru (S5c), jadi jambatan baru
`projectile_gta.cpp` buat projektil dengan fungsi GTA yang sama, pemilik = ped dia. Kena kau (letupan, api, gas) = rosak
GTA biasa → `TakeDamage` dengan id dia (pintu #38).
- **Roket** (RPG 35, pencari haba 36): bila task senjata dia sampai masa tembak (bidik + KEY_FIRE), roket GTA keluar 1 m
  depan muncung ke arah bidik dia (muncung rapat dinding = meletup di situ, macam GTA). Satu roket setiap kadar tembak +
  isi semula (KEY_FIRE ditahan tak bermakna hujan roket). Pencari haba: kenderaan yang dia bidik 1.5 s dikunci (macam
  pemain GTA), belum kunci = roket biasa. Log `remote player N: rocket #K (weapon 35, GTA projectile)`.
- **Baling** (bom tangan 16, gas 17, molotov 18, satchel 39): KEY_FIRE ditekan = tangan diangkat (task baling GTA),
  dilepas = baling. Daya ikut lama tekan macam pemain GTA (penuh pada 0.53 s), arah = muka ped dia. Log
  `NAMA (id N) throw #K with weapon 16: KEY_FIRE pressed / released after M ms`, `remote player N: throw #K: weapon 16
  thrown (force F ...)`.
- **Detonator** (40): tekan = **satchel dia sahaja** meletup. GTA asal letupkan semua satchel di dunia (permainan
  seorang); pintu baru #41 dalam `CWorld::UseDetonator` asingkan ikut pemilik, untuk detonator kau juga.
- **Senjata kawasan** (flamethrower 37, spray 41, pemadam api 42): KEY_FIRE ditahan = semburan GTA setiap frame ke arah
  bidik dia (tiada bidik = depan dia): api + bunyi, orang / kereta terbakar, pemadam api padam api. Log
  `NAMA (id N) sprays weapon 37 (KEY_FIRE held)`, `remote player N: spray #K with weapon 37 (GTA area effect ...)`.
- Kau sendiri: tiada berubah (telefon sudah hantar KEY_FIRE + senjata dalam sync 207 sejak S5c), jadi pemain PC nampak
  roket / bom tangan kau.

### Uji (`/s9f`, lepas S9e)

Boleh dengan **NPC laptop sahaja** (tiada sync projektil: rakaman NPC `mc_arms.rec` cukup). Salin `npcmodes` baru (ada
`recordings/mc_arms.rec`). Taip `/s9f`. Hijau `[TEST S9F] /s9f received: the projectile + flamethrower test starts`.

| Langkah | Telefon patut nampak |
|---|---|
| 1 | kau di jalan depan rumah CJ, MC_Walker 10 m utara muka ke timur (sepanjang jalan) |
| 2 (NPC: semua dalam 25 s) | dia bidik RPG + tembak: asap roket ke timur, letupan jauh |
| 3 | bom tangan dibaling ke timur, melantun, meletup lepas 3 s |
| 4 | molotov: api atas jalan |
| 5 | flamethrower 2 s: api keluar dari senjata dia + bunyi |
| 6 | satchel dibaling atas jalan |
| 7 | detonator: satchel dia meletup |

Akhir: hijau `[TEST S9F] done`. Konsol laptop: `[TEST S9F] OnPlayerKeyStateChange: MC_Walker KEY_FIRE down with weapon
35` (+ 16, 18, 37, 39, 40) = kekunci dia sampai server.

Ujian akhir server awam: orang tembak RPG ke kau / kereta kau (letupan, nyawa turun / kereta terbakar), bom tangan +
molotov orang, flamethrower orang (kau terbakar), satchel orang meletup bila dia tekan detonator (satchel kau tak ikut
meletup).

Kalau pelik: dia tembak RPG tapi tiada roket (log tiada `rocket #` = task senjata tak sampai masa tembak, hantar log +
rakaman); dia baling tapi bom tangan tak keluar (ada `KEY_FIRE released` tapi tiada `thrown` = animasi baling tak sampai
masa lepas, hantar log); api tak keluar (ada `sprays weapon 37` tapi tiada `spray #` = task senjata belum menembak).

### CI

MC_Walker (bot) ikut mesej `walker: ...`: RPG = pencetus `fire` (bidik + tembak 3 s), bom tangan / molotov / satchel /
detonator / flamethrower = pencetus baru `hold:<saat>` (KEY_FIRE ditahan tanpa bidik). Test_D nampak tekan / lepas /
sembur / detonator dan game palsu terima `remote_throw` / `remote_spray` / `remote_detonate`; server semak KEY_FIRE
MC_Walker dengan senjata 35, 16, 18, 37, 39, 40 sampai `OnPlayerKeyStateChange`. Roket / projektil / api GTA sebenar
(`projectile_gta.cpp`, pintu #41) = jambatan iOS (dibina CI iOS), disahkan masa uji akhir.

### Fungsi S9f ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Projektil + senjata kawasan pemain lain (`weapons.cpp` KEY_FIRE; `projectile_gta.cpp` + `weapon_gta.cpp`; pintu #41) | siap (CI affe89e), tunggu uji akhir | belum build (kod + patch sama) | belum (jambatan GTA PC F6) |

## S9g: senjata kenderaan udara pemain lain (17 Dis 2026)

Dari semakan semula (`docs/SAMP_TERTINGGAL.md` A6 separuh 1; S9g asal A6 + C4 dipecah dua: turret Rhino + pancutan air
bomba / SWAT = S9h, payung terjun / muncung Hydra / nitro / hidraulik = S9i). Client SA-MP PC jadikan kekunci sync 200
pad ped pemain lain, jadi GTA PC tembak senjata kenderaan dia (`CVehicle::GetPlaneWeaponFiringStatus`). Kenderaan pemain
lain kita GTA tak tembak sendiri, jadi fungsi GTA yang sama dipanggil ikut kekunci (tiada hook, tiada pintu baru). Kod:
teras `vehicle_weapons.cpp`, jambatan `vehicle_weapon_gta.cpp` + `vehicle_gta.cpp` (hantar).

| Kenderaan | Kekunci (pad PC) | Telefon buat |
|---|---|---|
| Hunter | KEY_ACTION ditahan (L1) / KEY_FIRE ditekan (Circle) | senapang minigun (kadar GTA) / satu roket |
| Seasparrow, RC Baron, Rustler | KEY_ACTION ditahan | senapang (Rustler 6 laras, Seasparrow M4) |
| Hydra | KEY_FIRE ditekan / KEY_ACTION ditekan | flare (2 s sekali) / peluru berpandu: pencari haba ke kau kalau dia tahan KEY_HANDBRAKE (bidik kunci, R1) lebih 1.5 s dan kau dalam kon 30 darjah depan Hydra dia (250 m), kalau tidak roket biasa |

- Peluru / roket pemilik = kenderaan dia: kena kau = nyawa turun + `TakeDamage` dengan id pemandu (pintu #38, macam
  client R5). Peluru kau sendiri dari kenderaan kena orang **tiada** `GiveDamage` (client R5 sama: hanya ped kau).
- **Kau** pandu Hunter / Hydra dan tembak dengan butang GTA (AIR GUN, ROCKET, sasaran): sync 200 bawa kekunci pad PC
  yang sama, dikesan dari masa tembakan GTA kenderaan (bukan butang), jadi pemain PC + server nampak tembakan sebenar.
  Log `my vehicle (model 425) fired: guns: KEY_ACTION held in the in-car sync (packet 200)`.
- Log pemain lain: `vehicle weapons of NAMA (id N): vehicle V model 425 guns on (KEY_ACTION held)`, `... fires a rocket`,
  `remote player N: vehicle V (model 425) guns firing (burst #K, GTA bullets)`, `... rocket #K (GTA projectile)`,
  `remote player N: Hydra V heat-seeking missile at my vehicle #K`.
- Belum: turret Rhino / RC Tiger + pancutan air (S9h), sasaran kunci selain kau (sasaran sebenar di skrin dia tak
  disync, SA-MP sama; peluru berpandu ke orang lain = roket biasa). Maverick / Police Maverick / Cargobob memang tak
  tembak (GTA PC + mobile: senjata kenderaan tak pernah dipilih).
- Beza yang belum disahkan: senapang kenderaan pemain lain di skrin kau tiada auto-aim GTA dan sebaran lebih luas
  (kenderaan dia bukan STATUS_PLAYER di game kau). Client PC mungkin lain; disemak dalam S9h.

### Uji (`/s9g`, lepas S9f)

Bahagian kau (tembak dari Hunter / Hydra) boleh dengan laptop sahaja; NPC laptop **tak boleh terbang**, jadi pemain lain
tembak kau = peranti kedua atau server awam. Taip `/s9g`. Hijau `[TEST S9G] /s9g received: the air vehicle weapons test
starts`. Mesej biru:

| Langkah | Telefon patut nampak |
|---|---|
| 1 | dipindah ke padang terbang Verdant Meadows, 6 s kemudian kau dalam Hunter (arah barat, atas landasan) |
| 2 | tahan butang AIR GUN 1.5 s: minigun menembak; konsol `[TEST S9G] keys: NAMA driver of model 425 pressed KEY_ACTION` |
| 3 | tekan ROCKET sekali: roket; konsol `... model 425 pressed KEY_FIRE` |
| 4 | Hunter dibuang, kau dalam Hydra |
| 5 | tekan butang flare (kalau ada; GTA mobile: alat kawalan / auto): konsol `... model 520 pressed KEY_FIRE` |
| 6 | tahan butang sasaran ke MC_Walker 2 s (bulatan jadi merah) kemudian ROCKET: peluru berpandu; konsol `... pressed KEY_HANDBRAKE` + `... pressed KEY_ACTION` |
| 7 | ROCKET tanpa kunci: roket biasa; konsol `... model 520 pressed KEY_ACTION` |
| 8-9 | kau keluar, Hydra dibuang, balik ke tempat spawn |

Akhir: hijau `[TEST S9G] done`.

Ujian akhir server awam: orang tembak kau dari Hunter (minigun + roket, nyawa turun), Seasparrow / Rustler (senapang),
Hydra (roket; kalau dia kunci kau, peluru berpandu kejar kau; flare dia nampak). Kau tembak orang dari Hunter / Hydra
(orang lain nampak).

Kalau pelik: orang tembak dari Hunter tapi tiada peluru di skrin kau (log ada `guns on` tapi tiada `guns firing` =
kenderaan bukan model yang ada senapang / dia bukan pemandu, hantar log); kau tembak tapi konsol tiada `pressed
KEY_ACTION` (log tiada `my vehicle (model ...) fired` = masa tembakan GTA tak berubah, hantar log).

### CI

Test_D pandu Hunter + Hydra yang dicipta `/s9g`; pencetus baru `carkeys:<kekunci>:<saat>` (kekunci tambahan dalam sync
200 game palsu, boleh bertindih): senapang `carkeys:1:1.5`, roket / flare `carkeys:4:0.15`, kunci Hydra
`carkeys:128:2.4` + `carkeys:1:0.15` 2 s kemudian, peluru berpandu tanpa kunci `carkeys:1:0.15`. MC_Walker 30 m depan
nampak niat (`vehicle weapons of Test_D ...`: guns on, rocket, flare, heat-seeking missile locked, missile no lock) dan
game palsu `remote_vehicle_fire`; senapang kena dia sekali = TakeDamage weapon 38 (minigun Hunter). Server semak setiap
kekunci pemandu **tepat** (`OnPlayerKeyStateChange`). Tembakan GTA sebenar (`vehicle_weapon_gta.cpp`) + kekunci dari
masa tembakan GTA = jambatan iOS (dibina CI iOS), disahkan masa uji akhir.

### Fungsi S9g ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Senjata kenderaan udara pemain lain + hantar kekunci sendiri (`vehicle_weapons.cpp`, `vehicle_weapon_gta.cpp`, `vehicle_gta.cpp`) | siap (CI 355e86b), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |

## S9h: turret pemain lain (17 Dis 2026)

Dari semakan semula (`docs/SAMP_TERTINGGAL.md` A6 separuh 2). Client SA-MP PC (R5) jalankan `TankControl` (Rhino) dan
`FireTruckControl` (bomba, SWAT) GTA untuk kenderaan pemain lain dengan pad = kekunci 200 dia dan kamera = aim 203 dia.
Kenderaan pemain lain kita GTA tak urus (bukan STATUS_PLAYER), jadi kerja yang sama dibuat dengan pemalar + fungsi GTA
(tiada hook, tiada pintu baru). Kod: teras `vehicle_weapons.cpp` (bahagian S9h), jambatan `turret_gta.cpp`, hantar aim
dalam `vehicles.cpp`.

| Kenderaan | Arah turret | Tembak (pad PC) | Telefon buat |
|---|---|---|---|
| Rhino 432 | depan kamera dia (mod 18), kadar pusing GTA | KEY_FIRE (Circle) atau KEY_ACTION (L1) baru ditekan | peluru meriam: letupan GTA (800 ms sekali), kesan api laras, hentakan |
| Bomba 407 | depan kamera dia (mod 18) | KEY_FIRE atau KEY_ACTION ditahan | pancutan air GTA (tolak orang, padam api) |
| SWAT 601 | depan kamera dia (mod 18) | KEY_FIRE atau KEY_ACTION ditahan | pancutan air GTA |
| RC Tiger 564 | tiada turret bergerak dalam GTA | GTA tembak hanya mod kawalan jauh | aim dihantar (R5 HasTurret), tiada tembakan |

- **Kau** pandu Rhino / RC Tiger / bomba / SWAT: aim 203 dihantar setiap kitaran sync 200 (macam R5 `HasTurret`),
  bukan 500 ms, jadi turret kau di skrin orang lain ikut kamera kau dengan lancar. Log
  `turret vehicle N (model 432): aim sync (packet 203) with every in-car sync cycle (M ms)`.
- Tembakan kau: Rhino = KEY_FIRE 150 ms bila GTA tembak meriam (`LastTimeBigGunFired`), bomba / SWAT = KEY_FIRE selagi
  GTA pancut air (`GetCarGunFired`, butang yang sama). Log `my Rhino fired the cannon: ...`,
  `my vehicle (model 407) water cannon on: ...`.
- Peluru meriam pemain lain kena kau = rosak letupan GTA, TakeDamage dengan id dia (pencipta letupan = ped dia, macam
  R5).
- Turret hanya ikut kamera bila mod kamera dia 18 (kamera belakang kenderaan). Mod lain (contoh orang pertama): turret
  diam di skrin orang lain (PC pun sama: pad turret tak disync).
- GTA mobile: `GetCarGunFired` semak peluru senjata di tangan untuk SWAT van (bomba dikecualikan): air SWAT tak keluar dengan tangan
  kosong, sedangkan orang lain nampak air. Dibetulkan 2 Jan 2027 (pintu #225): air keluar juga tanpa senjata.
- Berubah dari S9g: senapang kenderaan udara pemain lain tak lagi berhenti lepas 1 s tanpa sync (R5 tiada had masa;
  client PC hantar 200 hanya bila data berubah). Kekunci kekal sampai paket seterusnya, sama untuk air bomba / SWAT.
- Masih belum disahkan (dari S9g): status kenderaan pemain lain di client PC masa tembak (auto-aim + sebaran peluru
  senapang kenderaan). Hook R5 ubah bit status dalam asm, maksudnya belum jelas.

### Uji (`/s9h`, lepas S9g)

Bahagian kau boleh dengan laptop sahaja; turret pemain lain = telefon kedua atau server awam (NPC laptop tak pandu
Rhino). Taip `/s9h`. Hijau `[TEST S9H] /s9h received: the turret test starts`. Mesej biru:

| Langkah | Telefon patut nampak |
|---|---|
| 1 | kau dalam Rhino (arah barat, jalan depan rumah CJ), MC_Walker 30 m depan |
| 2 | sapu kamera ke kiri (selatan) perlahan: turret ikut kamera |
| 3 | konsol `[TEST S9H] step 3: camera front of id N (0.00, -0.99, ...), camera mode 18` + `turret aim reached the server: id N looks south (camera mode 18)`; sapu kamera balik ke barat |
| 4 | tekan butang tembak sekali: peluru meriam ke arah MC_Walker (barat) dan meletup; konsol `[TEST S9H] keys: NAMA driver of model 432 pressed KEY_FIRE` |
| 5-6 | kau dalam bomba, tahan butang air 2 s: air keluar; konsol `... model 407 pressed KEY_FIRE` |
| 7-8 | kau dapat Micro Uzi dan masuk SWAT, tahan butang air: air keluar; konsol `... model 601 pressed KEY_FIRE` |
| 9-10 | kau keluar, SWAT dibuang |

Akhir: hijau `[TEST S9H] done`.

Ujian akhir server awam: turret Rhino / bomba / SWAT orang berpusing ikut kamera dia; meriam Rhino orang meletup
(kau kena = nyawa turun); air bomba / SWAT orang tolak kau jatuh. Turret kau di skrin orang lain ikut kamera kau.

Kalau pelik: turret orang tak bergerak (log `turret aim: camera mode X (the turret stays: not camera mode 18)` = kamera
dia bukan mod 18, normal; kalau mod 18 tapi diam, hantar log); meriam orang tiada letupan (log ada `fires the cannon`
tapi tiada `cannon shot` = 800 ms belum lepas atau dia bukan pemandu, hantar log); kau tembak tapi konsol tiada
`pressed KEY_FIRE` (log tiada `my Rhino fired the cannon` / `water cannon on`, hantar log).

### CI

Test_D pandu Rhino, bomba dan SWAT yang dicipta `/s9h`. Game palsu: pemandu kenderaan turret = kamera mod 18, pencetus
baru `turret:<darjah>:<saat>` pusing kamera (Rhino: 90 darjah ke kiri dalam 2 s, balik dalam 1 s), `carkeys:4:0.2`
meriam, `carkeys:4:2` air bomba, `carkeys:1:1.2` air SWAT (KEY_ACTION, L1 PC). MC_Walker nampak aim turret mod 18
(sekurang-kurangnya 20 perubahan aim dalam sapuan = aim setiap kitaran sync 200, bukan 500 ms), meriam ke arah 90
(barat), air on / off; server baca depan kamera Test_D selatan + mod 18 (`GetPlayerCameraFrontVector`) dan kekunci
pemandu tepat. Turret GTA sebenar (`turret_gta.cpp`) = jambatan iOS (dibina CI iOS), disahkan masa uji akhir.

### Fungsi S9h ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Turret pemain lain + aim turret + kekunci sendiri (`vehicle_weapons.cpp`, `turret_gta.cpp`, `vehicles.cpp`, `vehicle_gta.cpp`) | siap (CI d784283), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |

## S9i: payung terjun, muncung Hydra, nitro pemain lain (17 Dis 2026)

Dari semakan semula (`docs/SAMP_TERTINGGAL.md` C4 separuh 1; hidraulik pemain lain = S9j sebab GTA hanya jalankan
hidraulik untuk kereta dengan pad pemain). Apa client lama + R5 buat, dan apa kita buat:

| Fungsi | R5 (PC) | Client Android lama | Kita (S9i) |
|---|---|---|---|
| Payung terjun pemain lain | animasi PARACHUTE dari sync 207 dia = objek payung 3131 dilekat pada ped dia + animasi objek (`ProcessParachuteEvent`); senjata bukan 46 / naik kenderaan = dibuang | port R5 (25 Nov) lewat ScriptCommand | sama, badan opcode GTA dipanggil terus (`special_gta.cpp`): CREATE_OBJECT 3131, ATTACH (0, 0, 0), sorok + saiz 0, PLAY_OBJECT_ANIM `PARA_OPEN_O`, tunjuk; animasi `PARA_DECEL_O` / `PARA_FLOAT_O` / `PARA_STEERL_O` / `PARA_STEERR_O` / `PARA_LAND_WATER_O` |
| Muncung Hydra pemain lain | u32 dalam medan "train speed" sync 200 (16 bit bawah sudut sekarang, 16 bit atas sebelum; 5000 = lurus ke bawah) | sama (Set / GetHydraThrusters) | sama: telefon hantar sudut muncung Hydra kau, muncung Hydra orang lain ikut sudut dia setiap frame |
| Nitro pemain lain | pad dia = kekunci 200: KEY_FIRE dalam kereta (tak pandang sisi) = `GetNitroFired`, GTA jalankan nitro | hook `GetNitroFired` (KEY_FIRE pemain jauh) | tanpa hook: KEY_FIRE dipegang dia = nitro GTA kereta tu bila ada komponen nitro + tabung penuh (macam `NitrousControl`, pegang terus = nitro lagi bila penuh semula). Butang nitro telefon kau = KEY_FIRE (pemain PC nampak nitro kau) |

- Payung terjun: animasi dan senjata 46 boleh sampai dalam paket yang sama (teras proses animasi dulu), jadi payung
  menunggu senjata dia sampai 1 s. Payung disorok sampai animasi objek pertama main (pustaka PARACHUTE dimuat bila perlu,
  had 5 s). Log `parachute of NAMA (id N): animation PARACHUTE:para_open`, `remote player N: parachute opened (object
  3131 on his ped)`, `remote player N: parachute animation PARA_FLOAT_O`, `remote player N: parachute removed (weapon is
  not the parachute any more)`.
- Hydra: log `Hydra nozzles of NAMA (id N): vehicle V angle A (previous B, 5000 = straight down)` bila sudut berubah.
- Nitro: log `nitro of NAMA (id N): vehicle V model M (KEY_FIRE pressed, #K)`, `remote player N: vehicle V nitro on (GTA
  nitro effect)` (atau `no nitro component on this car` / `nitro recharging or empty`).
- Payung terjun kau sendiri (buka payung bila jatuh): bukan fasa ni (skrip payung GTA). Uji telefon 25 Dis: tak terbuka, dibaiki (`SAMP_TERTINGGAL.md` J28).

### Uji (`/s9i`, lepas S9h)

Payung terjun boleh dengan **NPC laptop** (rakaman baru `mc_para.rec`: salin `npcmodes` baru). Muncung Hydra + nitro
perlu **telefon kedua bernama MC_Walker** atau server awam (NPC laptop tak boleh pandu tanpa rakaman pemandu: langkah
4-5 dilangkau). Taip `/s9i`. Hijau `[TEST S9I] /s9i received: the parachute + Hydra nozzles + nitro test starts`.

| Langkah | Telefon patut nampak |
|---|---|
| 1 | kau di jalan depan rumah CJ, MC_Walker 10 m utara (pandang utara) |
| 2-3 (NPC: 17 s) | MC_Walker turun dari atas dengan payung terjun: payung terbuka atas dia, belok kiri, dia mendarat, payung hilang. Telefon kedua: dia jatuh dari 60 m dan buka payung sendiri |
| 4 | MC_Walker dalam Hydra atas jalan: muncung enjin berpusing ke bawah dan balik (telefon kedua: tukar muncung) |
| 5 | MC_Walker dalam Sultan bernitro, tekan nitro: api biru ekzos + bunyi nitro |
| 6 | dia keluar, Sultan dibuang |

Akhir: hijau `[TEST S9I] done`. Konsol laptop (telefon kedua sahaja; NPC terus ke langkah 6):
`[TEST S9I] MC_Walker animation index N (PARACHUTE:...), weapon 46` (animasi payung dia sampai server) dan
`[TEST S9I] OnPlayerKeyStateChange: MC_Walker KEY_FIRE down in vehicle model 560` (dia tekan nitro).

Ujian akhir server awam: orang terjun dari kapal terbang / bangunan dengan payung (payung nampak atas dia, ikut belok
dia, hilang bila dia mendarat atau naik kenderaan); Hydra orang terapung (muncung ke bawah); kereta orang dengan nitro
(api ekzos bila dia tekan). Pemain PC nampak nitro kau bila kau tekan butang nitro.

Kalau pelik: payung tak nampak (log ada `parachute of` tapi tiada `parachute opened` = senjata dia bukan 46, lihat
`ignored (weapon W is not the parachute)`; ada `opened` tapi payung kaku = `animation library did not load`, hantar log);
muncung Hydra tak berpusing (tiada log `Hydra nozzles` = server tak hantar sudut, hantar log); nitro orang tak nampak
(log `no nitro component on this car` = kereta tu tiada nitro di telefon kau, hantar log + nama server).

### CI

MC_Walker (bot) ikut mesej `walker: ...`: payung = server beri senjata 46 + pencetus baru `anim:PARACHUTE:PARA_float:4`
(animasi bernama dalam sync 207 macam GTA), Hydra = game palsu hantar sudut muncung 2500 (45 darjah), nitro = Sultan
dengan komponen 1010 + `carkeys:4:0.5` (KEY_FIRE pemandu). Test_D nampak `parachute of MC_Walker ... PARACHUTE:para_float`
+ game palsu `remote_parachute`, `Hydra nozzles ... angle 2500 (previous 2500 ...)`, `nitro of MC_Walker ... model 560`
+ `remote_nitro ... nitro on (component 1010)`; server baca animasi 965 + senjata 46 MC_Walker dan KEY_FIRE dia dalam
Sultan. Objek payung, muncung dan nitro GTA sebenar = jambatan iOS (dibina CI iOS), disahkan masa uji akhir.

### Fungsi S9i ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Payung terjun pemain lain (`special_action.cpp`, `special_gta.cpp`, `weapon_gta.cpp`) | siap (CI e0a80c7), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Muncung Hydra hantar + pemain lain (`vehicles.cpp`, `vehicle_gta.cpp`, `remote_vehicle_gta.cpp`) | siap (CI e0a80c7), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| Nitro pemain lain + butang nitro kau = KEY_FIRE (`vehicle_weapons.cpp`, `remote_vehicle_gta.cpp`, `vehicle_gta.cpp`) | siap (CI e0a80c7), tunggu uji akhir | belum build (kod sama) | belum (F6) |

## S9j: hidraulik pemain lain (17 Dis 2026)

Dari semakan semula (`docs/SAMP_TERTINGGAL.md` C4 separuh 2). Apa client lama + R5 buat, dan apa kita buat:

| | R5 (PC) | Client Android lama | Kita (S9j) |
|---|---|---|---|
| Hidraulik kereta pemain lain | ped dia CPlayerPed, pad = kekunci 200: GTA `HydraulicControl` baca hon (KEY_CROUCH baru = naik / turun) dan kayu kanan (KEY_ANALOG_*, numpad 8 / 2 / 4 / 6) | hook `HornJustDown` (KEY_CROUCH) + `GetCarGunLeftRight` (KEY_ANALOG_LEFT / RIGHT); depan / belakang dari analog stereng | tanpa hook: `HydraulicControl` GTA yang sama dipanggil setiap frame lewat cabang kereta misi (kawalan roda dikira macam cabang pad), hon = naik / turun |
| Hidraulik kau di skrin orang lain | numpad = KEY_ANALOG_* dalam 200 | tiada (KEY_ANALOG tak dihantar) | butang hidraulik GTA (sapu depan / belakang / kiri / kanan) = KEY_ANALOG_*; hon sudah dihantar (KEY_CROUCH) |

- Kereta berhidraulik (komponen 1087) orang lain: rendah bila berhenti, naik bila jalan, hon = naik tinggi / turun
  (bunyi hidraulik), roda melompat ikut kekunci dia. Kereta berhidraulik tiada bunyi hon (macam GTA: hon = hidraulik).
- Had GTA: 4 kereta sahaja boleh guna hidraulik serentak (model perlanggaran khas GTA, dikongsi dengan lori sampah /
  forklift). Kereta ke-5: log `vehicle V hydraulics skipped (GTA special collision slots full, 4)`.
- Lompat hidraulik telefon (lepas butang hidraulik) tiada dalam sync SA-MP: orang lain tak nampak lompatan tu (R5 pun
  tiada).
- Log: `hydraulics of NAMA (id N): vehicle V model M up / down (KEY_CROUCH horn pressed, #K)`, `hydraulics of NAMA (id
  N): vehicle V wheels front (analog keys 2048)`, `remote player N: vehicle V hydraulics jacked up (GTA
  HydraulicControl)`, kau sendiri `my hydraulics: analog keys K sent in the in-car sync (packet 200)`.

### Uji (`/s9j`, lepas S9i)

Boleh dengan **NPC laptop** (rakaman pemandu baru `mc_low.rec`: salin `npcmodes` baru) atau telefon kedua bernama
MC_Walker. Taip `/s9j`. Hijau `[TEST S9J] /s9j received: the hydraulics test starts`.

| Langkah | Telefon patut nampak |
|---|---|
| 1 | kau di jalan depan rumah CJ, MC_Walker 10 m utara (pandang utara) |
| 2-5 (NPC: semua dalam 14 s) | MC_Walker dalam Savanna berhidraulik: hon = kereta naik tinggi (bunyi hidraulik), roda depan melompat, roda kiri (kereta senget), (NPC: belakang kanan), hon = kereta turun |
| 6 | kau dalam Savanna berhidraulik sendiri: tekan hon (naik / turun), sapu butang hidraulik ke depan / belakang / kiri / kanan |
| 7 | kau keluar, Savanna dibuang |

Akhir: hijau `[TEST S9J] done`. Konsol laptop: `[TEST S9J] keys: MC_Walker driver of model 567 pressed KEY_CROUCH`
(+ `KEY_ANALOG_UP`, `KEY_ANALOG_LEFT`, NPC juga `KEY_ANALOG_DOWN` + `KEY_ANALOG_RIGHT`) dan baris sama untuk nama kau
masa langkah 6 (hon + butang hidraulik kau sampai server).

Ujian akhir server awam: kereta lowrider orang (Savanna, Blade, Voodoo, Remington ...) melompat / senget ikut dia, naik
tinggi bila dia tekan hon. Pemain PC nampak hidraulik kau bila kau sapu butang hidraulik.

Kalau pelik: kereta orang tak bergerak (log tiada `hydraulics of` = kereta tu tiada komponen 1087 di telefon kau atau
dia tak tekan; ada `hydraulics of` tapi tiada `jacked up` = slot penuh, lihat `skipped`, hantar log); hidraulik kau tak
nampak di PC (tiada `my hydraulics: analog keys` = butang hidraulik tak dibaca, hantar log).

### CI

MC_Walker (bot) dalam Savanna + 1087 ikut mesej `walker: ...`: `carkeys:2:0.8` (hon), `carkeys:2048:1.5` (roda
depan), `carkeys:8192:1.5` (roda kiri), `carkeys:2:0.8` (hon). Test_D nampak `hydraulics of MC_Walker ... up / down`
dua kali, `wheels front`, `wheels left` + game palsu `remote_hydraulics` (togol + kayu); lepas tu Test_D pandu Savanna
sendiri (`carkeys:2:0.8`, `carkeys:4096:1.2`) dan MC_Walker nampak `up / down` + `wheels back`. Server baca
KEY_CROUCH / KEY_ANALOG_* kedua-dua pemandu (tepat). Hidraulik GTA sebenar (`hydraulics_gta.cpp`) = jambatan iOS
(dibina CI iOS), disahkan masa uji akhir.

### Fungsi S9j ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Hidraulik pemain lain (`vehicle_weapons.cpp`, `hydraulics_gta.cpp`, `remote_vehicle_gta.cpp`) | siap (CI ed20d46), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Butang hidraulik kau = KEY_ANALOG_* (`hydraulics_gta.cpp`, `vehicle_gta.cpp`) | siap (CI ed20d46), tunggu uji akhir | belum build (kod sama) | belum (F6) |

## S9k: tetapan server + carjack (17 Dis 2026)

Dari semakan semula (`docs/SAMP_TERTINGGAL.md` B1-B4 + A7). Apa client lama + R5 buat, dan apa kita buat:

| # | Tetapan | R5 (PC) | Client Android lama | Kita (S9k) |
|---|---|---|---|---|
| B1 | Nama kawasan GTA (bawah kanan: "Grove Street" ...) | sorok masa sambung / mati / pilih kelas, 1 s lepas spawn ikut InitGame (arahan 09BA) | sama | sama (`CHud::bScriptDontDisplayAreaName` setiap frame). SA-MP 0.3.7 sentiasa hantar 0 (EnableZoneNames dibuang sejak 0.3) = nama kawasan tak keluar; open.mp boleh hidupkan (`use_zone_names`) |
| B2 | `AllowInteriorWeapons` | tiada kesan (wiki SA-MP / open.mp: "does not work in the current SA:MP version") | tiada | tiada (sama macam SA-MP asli: senjata boleh guna dalam interior) |
| B3 | `DisableInteriorEnterExits` | bendera semua penanda masuk / keluar GTA dikosongkan | sama (32-bit sahaja; 64-bit tiada) | sama, semua telefon (`CEntryExit::flags`): kon kuning hilang, tak boleh masuk bangunan lewat pintu GTA |
| B4 | Bonus stunt (`EnableStuntBonusForAll / ForPlayer`) | tulis global $709 skrip SA-MP (thread HJ semak sebelum beri wang wheelie / dua roda / lompatan) | dimatikan (komen) | sama macam R5 (`CTheScripts::ScriptSpace`, disemak dulu main.scm skrip SA-MP). Penting untuk server awam: bonus mati = wang tak naik sendiri (anti-cheat wang) |
| A7 | Carjack (orang rampas kereta yang kau pandu) | dia dari atas kaki terus jadi pemandu kereta kau = kau keluar serta-merta 1 m atas + "Car Jacked!" | sama (tapi guna kedudukan ped dia) | ikut R5: keluar 1 m atas kedudukan kau, tanpa RPC 154, notis pulau "Car jacked!" (English, gaya launcher), baru ped dia duduk |

- Log: `zone names (GTA area names): shown / hidden (server EnableZoneNames N)`, `InitGame DisableInteriorEnterExits:
  N entry / exit markers disabled (like SA-MP)`, `InitGame stunt bonus on: SA-MP script global $709 set`,
  `EnableStuntBonusForPlayer: off (SA-MP script global $709 set)`, `car jacked by NAMA (id N): vehicle V, out of the
  vehicle 1 m above (like SA-MP)`. Kalau main.scm bukan skrip SA-MP: `stunt bonus: main.scm global space ends at ...
  global not written` (bonus ikut skrip, hantar log).
- Gamemode ujian kini panggil `DisableInteriorEnterExits()` dalam OnGameModeInit: penanda kuning (contoh pintu rumah CJ)
  hilang dalam semua fasa (kebanyakan server SA-MP buat sama).

### Uji (`/s9k`, lepas S9j)

Boleh dengan **NPC laptop** (carjack guna rakaman pemandu lama `mc_drive.rec`) atau telefon kedua bernama MC_Walker.
Taip `/s9k`. Hijau `[TEST S9K] /s9k received: the server settings + carjack test starts`.

| Langkah | Telefon patut nampak |
|---|---|
| 1 | tiada kon kuning di pintu rumah CJ; nama kawasan tak keluar (samp-server 0.3.7 = sentiasa mati) |
| 2 | kau atas NRG-500, bonus stunt OFF: buat wheelie 5 s: **tiada** "WHEELIE BONUS", wang tak naik |
| 3 | bonus stunt ON: wheelie lagi: teks bonus + wang naik (skrip SA-MP) |
| 4 | kau pandu Sultan (jangan keluar) |
| 5 | MC_Walker diletak di kerusi pemandu: kau tercampak keluar sedikit atas kereta + notis pulau merah "Car jacked!"; NPC: dia pandu Sultan ke barat |
| 6 | dia keluar |

Akhir: hijau `[TEST S9K] done`. Konsol laptop: `[TEST S9K] after the jack: NAMA state 1 (1 = on foot), MC_Walker
state 2 (2 = driver)`. Tak pandai wheelie: langkah 2-3 boleh dilangkau (tengok log telefon `EnableStuntBonusForPlayer`).

Ujian akhir server awam: kereta kau dirampas orang (dia tekan masuk di pintu pemandu): kau keluar + "Car jacked!",
dia bawa kereta. Server yang matikan bonus stunt: wheelie / lompatan tak beri wang.

Kalau pelik: masih ada kon kuning walaupun server panggil DisableInteriorEnterExits (log tiada `InitGame
DisableInteriorEnterExits`, hantar log); dirampas tapi kau kekal dalam kereta (log tiada `car jacked by`, hantar log +
rakaman); bonus stunt masih beri wang bila OFF (log `global not written` = main.scm bukan skrip SA-MP, hantar log).

### CI

InitGame: gamemode panggil DisableInteriorEnterExits, config open.mp `use_zone_names` hidup. Test_D nampak `InitGame
DisableInteriorEnterExits: 3 entry / exit markers disabled` + game palsu `disable_enter_exits`, nama kawasan `shown` 1 s
lepas spawn dan `hidden` bila mati (S9a), `InitGame stunt bonus ... $709 set`, RPC 104 OFF / ON (`stunt_bonus`). Carjack:
Test_D pandu Sultan, server PutPlayerInVehicle MC_Walker ke kerusi pemandu: Test_D `car jacked by MC_Walker ... 1 m
above`, game palsu `local_jacked`, notis `UI note_srv ... Car jacked!`; server baca Test_D atas kaki (1) + MC_Walker
pemandu (2). Kesan GTA sebenar (`server_settings_gta.cpp`, `local_jacked`) = jambatan iOS (dibina CI iOS), disahkan masa
uji akhir.

### Fungsi S9k ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Nama kawasan ikut server, penanda masuk / keluar dimatikan, bonus stunt ikut server (`local_player.cpp`, `network.cpp`, `combat.cpp`, `server_settings_gta.cpp`) | siap (CI 883c1c5), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Carjack: kau dirampas (`vehicles.cpp`, `vehicle_gta.cpp` `local_jacked`, notis pulau) | siap (CI 883c1c5), tunggu uji akhir | belum build (kod sama) | belum (F6) |

## S9l: ghost mode open.mp + peluru kena pemain tanpa kolisi (26 Dis 2026)

`TogglePlayerGhostMode` (open.mp sahaja; server SA-MP 0.3.7 tiada). Server tak hantar mesej khas: dia menulis aksi khas 3 (masuk
kenderaan) dalam setiap paket 207 pemain hantu tu. SA-MP PC mematikan kolisi ped pemain lain bila aksi dia 3 atau dia menumpang kenderaan /
objek, dan menghidupkan semula kolisi semua orang atas kaki semasa peluru dikira.

| Apa | Sebelum | Sekarang |
|---|---|---|
| Berjalan / memandu ke arah pemain hantu | keras macam biasa | tembus; dia tetap berdiri di tanah, dan atas bumbung kereta yang diam |
| Pemain hantu membidik, menembak, menumbuk, membaling | **tak nampak langsung** (aksi 3 = "tangannya sibuk") | nampak |
| Server keluarkan pemain hantu dari kenderaan | dia kekal duduk di skrin kita sampai ghost mode dimatikan | keluar terus |
| Pemain hantu batal naik / terus berlari lepas turun | ped dia mengejar pintu, sampai 13 m dari tempat sebenar | ikut dia |
| **Peluru kita ke pemain yang sedang naik kereta** (semua server) | tembus dari dia berdiri di pintu sampai dia duduk (2-3 saat) | kena |
| **Peluru kita ke pemain yang menumpang** kereta / bot / objek bergerak (semua server) | tembus | kena |
| Dia mati semasa menumpang | mayat tergantung di udara bila kenderaan tu pergi | mayat atas kenderaan / tanah |

### Uji (`/s9l`, server open.mp; perlu MC_Walker atau kawan)

`mc_test.pwn` mesti dikompil dengan `MC_OPENMP=1` (server SA-MP 0.3.7: `/s9l` jawab "this server has no ghost mode").

| Langkah | Telefon patut nampak |
|---|---|
| 1 | MC_Walker 4 m di depan kau: jalan ke arah dia, dia keras |
| 2 | ghost mode ON: jalan lagi, kau tembus dia |
| 3 | dia membidik dan menembak: nampak. Tembak dia: peluru kau kena |
| 4 | dia duduk dalam Sultan |
| 5 | server keluarkan dia: dia berdiri di sebelah Sultan |
| 6 | ghost mode OFF: dia keras semula |

`/ghost` = hidup / mati untuk diri sendiri (di skrin **kawan**, dia boleh tembus kau; di skrin kau sendiri tiada beza, sama macam PC).

**Tanpa server open.mp (mana-mana server):** tembak seseorang yang sedang buka pintu kereta, dan seseorang yang berdiri atas kereta kawan yang
bergerak. Darah / animasi kena mesti nampak, dan log tulis `bullet sync sent ... hit player`.

### CI

Fasa `s9l` (kumpulan S9g-S12) dengan server open.mp sebenar: `special action of MC_Walker ... NONE -> ENTER_VEHICLE`, `aiming 1 firing 1` antara
langkah 3 dan 4, `is taken out of vehicle` antara langkah 5 dan 6 (client build 173 gagal dua-dua). Kod GTA sebenar: `ghost_check` (tembus, bumbung,
penumbuk, 47 tembakan semasa dia naik kereta / motosikal, menumpang, mati, RPC 167) dan `enter_check` (batal naik, terus berlari). Luar talian:
`vehicle_sync_check`.

### Fungsi S9l ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Ghost mode (`vehicles.cpp`, `weapons.cpp`, `remote_gta.cpp`, pintu #169, #170, #172) | siap (CI), tunggu uji | belum build (kod sama) | teras sama; jambatan F6 |
| Peluru kena pemain tanpa kolisi (`combat_gta.cpp`, pintu #171), mayat penumpang (`remote_gta.cpp`) | siap (CI), tunggu uji | belum build (kod sama) | jambatan F6 |
