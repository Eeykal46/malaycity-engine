# Panduan uji S9: senjata + mati

S9 dibahagi 3 batch (17 Dis 2026): **S9a** mati + letupan + stunt bonus (batch ni), **S9b** peluru + rosak (bullet sync
206, Give/TakeDamage 115, kita mangsa, friendly fire), **S9c** kill feed (55, UI baru: demo gambar dulu).

Keputusan user 16 Dis: uji telefon sekali di hujung (server SA-MP awam besar); panduan ni untuk ujian akhir + rujukan.
Server ujian laptop (`mc_test`): konsol `phase S9a`, pulau `MALAYCITY TEST S9a`.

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
