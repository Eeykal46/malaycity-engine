# Panduan uji S5a: keadaan pemain

Server ujian sama dengan S3/S4 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777, NPC `MC_Walker` dengan
`maxnpc 1` + folder `npcmodes`). Gamemode `mc_test` kini fasa **S5**: konsol tulis `phase S5`, pulau telefon
`MALAYCITY TEST S5`, garis debug bawah skrin `MALAYCITY SA-MP S5`.

Beri user **satu langkah setiap mesej** (tunggu dia kata siap).

S5 dibuat separuh-separuh. **S5a (batch ni)**, arahan server pada pemain:
- **Wang**: `GivePlayerMoney` (RPC 18), `ResetPlayerMoney` (20). HUD wang GTA bergerak ke nilai baru.
- **Bintang wanted**: `SetPlayerWantedLevel` (133), paparan sahaja macam SA-MP PC (polis GTA tak datang). Pintu #24.
- **Mabuk**: `SetPlayerDrunkLevel` (35). Lebih 2000 = kamera berayun. Turun 1 setiap frame (skrip server kira FPS dari
  ni), dihantar ke server dalam paket 205.
- **Graviti**: `SetGravity` / InitGame (146). Pintu #25 + #26.
- **Laju**: `SetPlayerVelocity` (90), pemain dicampak.
- **Skil senjata**: `SetPlayerSkillLevel` (34) + skil pemain lain dari StreamIn (disimpan untuk S5c).
- **Gaya lawan**: `SetPlayerFightingStyle` (89), pemain sendiri + pemain lain.
- **Animasi**: `ApplyAnimation` (86) + `ClearAnimations` (87), pemain sendiri + pemain lain (forcesync). Pustaka belum
  dimuat = diminta dulu, dimainkan bila siap (had 5 s).

Belum ada (S5b, S5c): special action (tari, minum, rokok, jetpack, telefon, angkat tangan, gari, angkat barang,
kencing), animasi pemain lain ikut sync, aim + senjata pemain lain, kenderaan berayun bila mabuk (S6).

## Uji S1 + S2 + S3 + S4 + S5a sekali (satu sesi server)

Ikut `S3_PANDUAN.md` "Uji S1 + S2 + S3 sekali", `S4_PANDUAN.md` langkah 4-10, lepas tu langkah 3-8 di bawah. Jangan
taip `/q` (S4 langkah 11) sebelum S5 habis: `/q` tutup app.

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru, salin `mc_test.amx` ke
   folder `gamemodes` (ganti yang lama). Folder `npcmodes` sama dengan S3.
2. Jalankan `samp-server.exe`. Konsol: `[TEST] MALAYCITY Engine test gamemode, phase S5`, kemudian
   `[TEST S3] walker MC_Walker spawned`.

## iPhone

3. Pasang IPA baru, SA-MP ON, MAIN, kekal `CLASS 01`, **SPAWN**. Berdiri dekat jalan depan rumah CJ supaya MC_Walker
   nampak (langkah 11 di bawah).
4. Ketik log chat, taip `/s5`, hantar. Hijau `[TEST S5] /s5 received: the player state test starts`. Konsol tulis setiap
   langkah `[TEST S5] step N: ... (phone: ...)`:

   | Langkah | Telefon patut nampak |
   |---|---|
   | 1 | **4 bintang** di bawah HUD (kanan atas). Tiada polis datang |
   | 2 | bintang hilang |
   | 3 | **kamera berayun** macam mabuk, 6 s |
   | 4 | ayun berhenti. Konsol: `drunk level now N` dengan N kurang dari 10000 (telefon turunkan 1 setiap frame) |
   | 5 | tiada perubahan nampak: gaya lawan kau **kung fu**, MC_Walker tinju, skil pistol 999 (log) |
   | 6 | **graviti rendah** 8 s: tekan lompat, kau terbang tinggi dan jatuh perlahan |
   | 7 | graviti biasa semula |
   | 8 | kau **tercampak ke atas** ~4 m lalu mendarat |
   | 9 | kau **menari** 6 s (kali pertama mungkin lambat sikit: pustaka animasi dimuat) |
   | 10 | tarian berhenti, boleh jalan semula |
   | 11 | **MC_Walker berhenti dan melambai** 6 s (kalau dia jalan jauh, dia melompat ke kedudukan sebenar) |
   | 12 | MC_Walker jalan semula |
   | 13 | wang di HUD naik **1000** |
   | 14 | wang di HUD jadi **0** |

   Akhir: hijau `[TEST S5] done`.
5. Gaya lawan (selepas langkah 5): tekan butang pukul (penumbuk) beberapa kali di udara: gerakan kung fu (tendang +
   tumbuk), bukan tumbukan biasa.
6. (Pilihan) taip `/s5` sekali lagi untuk ulang.
7. Akhir sekali `/q` (keluar + tutup app).
8. Hantar: `log.txt` telefon (Files > MalayCity), gambar/rakaman skrin (bintang, tarian, lambaian MC_Walker, wang),
   isi konsol laptop.

## Baris log telefon yang dicari

- `SetPlayerWantedLevel 4 (HUD shows 4 stars)` / `SetPlayerWantedLevel 0`.
- `SetPlayerDrunkLevel 10000 (visual effect 200)` dan `stats: money N, drunk level 0 (packet 205)` (sekali, awal).
- `SetPlayerFightingStyle id 1 (self) style 6 KUNGFU`, `SetPlayerFightingStyle id 0 (MC_Walker) style 5 BOXING`.
- `SetPlayerSkillLevel id 1 (self) type 0 level 999`, `... (MC_Walker) type 4 level 999 (stored for the other player)`.
- `SetPlayerGravity 0.0020` / `0.0080`, `SetPlayerVelocity (0.000, 0.000, 0.250)`.
- `ApplyAnimation self DANCING:dnce_M_a (...): library loading, plays when loaded` lepas tu `... played after N ms
  (library loaded)` (atau terus `played` kalau pustaka dah dimuat), `ClearAnimations id 1 (self)`.
- `ApplyAnimation MC_Walker ON_LOOKERS:wave_loop (...): played`, `ClearAnimations id 0 (MC_Walker)`.
- `GivePlayerMoney 1000: money N -> N+1000`, `ResetPlayerMoney: money N -> 0`.
- `StreamIn: MC_Walker (id 0) ..., fighting style 4, pistol skill N` (skil + gaya pemain lain dari server).

## Kalau pelik

- Bintang tak keluar: HUD tersorok (TogglePlayerControllable / skrin pilih kelas) atau `log.txt` tiada
  `SetPlayerWantedLevel`. Hantar gambar + log.
- Kamera tak berayun di langkah 3: hantar log (`SetPlayerDrunkLevel`). Konsol langkah 4 `drunk level now 10000`
  (tak turun) atau `0`: paket 205 tak sampai / tak turun, hantar log.
- Tak menari: cari `ApplyAnimation self DANCING` dalam log. `library or animation not found` = pustaka tiada dalam
  data; `did not load within 5 s` = muat lambat (cuba `/s5` lagi).
- MC_Walker tak melambai: dia di luar strim (jauh) atau langkah S3 6-7 (dunia maya) sedang jalan; cuba `/s5` lagi
  bila dia dekat.
- Graviti / campak tak berkesan: hantar rakaman skrin + baris `SetPlayerGravity` / `SetPlayerVelocity`.
- Wang tak berubah: cari `GivePlayerMoney` dalam log.

## Uji tanpa telefon (CI)

Workflow `SA-MP test` (`.github/workflows/samp_test.yml`): bot `Test_D` taip `/s5` ~22 s selepas spawn (serentak
dengan urutan S3/S4: langkah gaya pemain lain selepas dunia maya S3 kembali 0, wang selepas semakan S3 `money 500`),
`/q` selepas S5 habis. Semakan `Test_D`: semua baris log di atas + arahan sampai ke game palsu (`FAKE drunk_visuals
200`, `FAKE gravity 0.0020`, `FAKE velocity`, `FAKE fighting_style self 6`, `FAKE weapon_skill`, `FAKE animation self
DANCING:dnce_M_a` lepas pustaka "dimuat" 0.3 s, animasi + ClearAnimations MC_Walker, wang 500 → 1500 → 0). Server:
`/s5` diterima, langkah 4 tahap mabuk 1..9999 (paket 205 + turun setiap frame), langkah 13 wang server 1500, done.

## Fungsi S5a ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras S5a (`mc/samp/core/player_state.cpp`: RPC 18/20/133/35/146/90/34/89/86/87, mabuk setiap frame, animasi menunggu pustaka) | siap (CI) | belum build (kod sama) | belum build (kod sama) |
| Jambatan GTA (`mc/samp/game_mobile/state_gta.cpp`, animasi pemain lain dalam `remote_gta.cpp`) | siap (semak arm64), tunggu CI + uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Pintu #24 bintang wanted, #25 + #26 graviti (`mc/doors`) | siap (semak arm64 salinan bertampal), tunggu CI + uji | belum build (patch sama) | belum (F6) |
