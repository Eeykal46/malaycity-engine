# Panduan uji S9: senjata + mati

S9 dibahagi 3 batch (17 Dis 2026): **S9a** mati + letupan + stunt bonus, **S9b** peluru + rosak (bullet sync 206,
Give/TakeDamage 115, kita mangsa, friendly fire), **S9c** kill feed (55, UI baru: demo gambar dulu).

Keputusan user 16 Dis: uji telefon sekali di hujung (server SA-MP awam besar); panduan ni untuk ujian akhir + rujukan.
Server ujian laptop (`mc_test`): konsol `phase S9b`, pulau `MALAYCITY TEST S9b`.

## S9a: mati + letupan + stunt bonus (17 Dis 2026)

Ikut client lama:
- **Kau mati** (RPC 53): sebab + **pembunuh** (client lama `FindDeathReasonAndResponsiblePlayer` penuh): ditembak / letupan
  oleh pemain lain (ped dia, atau pemandu kenderaan server dia), dilanggar kenderaan yang dipandu pemain lain (49), jatuh /
  langgar (54, pemandu kalau ada), lemas (53), lain 255. Log `death #N: RPC 53 sent (reason R, killer NAMA (id N))`.
  Pemain lain tembak kau betul-betul (peluru) = S9b; sekarang pembunuh dikesan bila kenderaan dia langgar kau.
- **Pemain lain mati** (RPC 166): ped dia jatuh mati (TASK_DIE, tanpa kepala pecah: ped kita bukan CPlayerPed), keluar
  kenderaan dulu kalau dalam kenderaan, mayat kekal sampai dia spawn semula (server strim semula). Log
  `WorldPlayerDeath: NAMA (id N) died, death animation`.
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
`ComputeDamageResponse`. Kita tiada hook: 3 pintu satu baris (`mc/doors/README.md` #37-#39), kod dalam
`mc/samp/core/combat.cpp` + `mc/samp/game_mobile/combat_gta.cpp`.
- **Tembakan kau** (paket 206): setiap das peluru (pistol, SMG, senapang, senapang patah, minigun, sniper teropong,
  drive-by penumpang) dihantar ke server: kena pemain (jenis 1), kenderaan (2; pemain dalam kenderaan = kenderaan dia,
  macam SA-MP), dinding / tiada apa-apa (0). Senapang patah: satu paket setiap das. Pemandu tak hantar (SA-MP sama).
  Server panggil `OnPlayerWeaponShot`. Log `bullet sync sent (packet 206) #N: weapon W, hit ...`.
- **Rosak** (RPC 115): semua rosak ped yang GTA kira (peluru, tumbukan, pisau, letupan, api, langgar, jatuh, lemas):
  - kau cederakan pemain lain = `GiveDamage` (`OnPlayerGiveDamage`); nyawa ped dia di skrin kau **tak** berubah (nyawa dia
    ikut sync dia, mati ikut RPC 166 S9a),
  - kau kena = `TakeDamage` dengan penyerang (`OnPlayerTakeDamage`), nyawa kau turun macam GTA biasa.
  Jumlah = rosak GTA x 0.33 (Desert Eagle 46.2, M4 9.9, Colt 8.25). Log `GiveDamage to ...` / `TakeDamage from ...`.
- **Peluru pemain lain** (206 dari server): jejak peluru + kesan hentaman (darah, kaca, debu / percikan ikut permukaan,
  bunyi). Kena kau = rosak kau (senapang patah: kira pelet GTA sendiri); kena kenderaan yang kau pandu = rosak kenderaan
  / tayar pecah. Log `bullet from NAMA (id N): weapon W, hit ...`.
- **Friendly fire**: pasukan sama (`SetPlayerTeam`, bukan 255) = tiada rosak dua hala, tiada RPC 115 (peluru tetap
  dihantar). `EnableVehicleFriendlyFire`: rakan sepasukan tak boleh rosakkan kenderaan kau. Log `my team: A -> B` dan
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
   | 4 | kau + MC_Walker pasukan 3: tembak dia lagi = konsol `OnPlayerWeaponShot` sahaja (tiada `GiveDamage`) |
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
`hit` + `hurt` disekat dua-dua pihak (`friendly fire: ...`, `hit me: same team 3, no damage`); server semak
**tepat sekali** setiap `OnPlayerGiveDamage` / `OnPlayerTakeDamage` (yang kedua tak boleh wujud). Langkah 5: `hurt`
kena → `OnPlayerTakeDamage: Test_D from MC_Walker 3.3 weapon 0`.

### Fungsi S9b ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Peluru 206 + rosak 115 + friendly fire (`combat.cpp`, `remote_players.cpp`; jambatan `combat_gta.cpp`; pintu #37-#39) | siap (CI bae5098), tunggu uji akhir | belum build (kod + patch sama) | belum (jambatan GTA PC F6) |
