# Panduan uji S5: keadaan pemain (S5a) + special action (S5b) + aim dan senjata (S5c)

Server ujian sama dengan S3/S4 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777, NPC `MC_Walker` dengan
`maxnpc 1` + folder `npcmodes`). Gamemode `mc_test` kini fasa **S5c**: konsol tulis `phase S5c`, pulau telefon
`MALAYCITY TEST S5c`, garis debug bawah skrin `MALAYCITY SA-MP S5c`. S5b ada di bahagian bawah fail ni
("S5b: special action"), S5c paling bawah ("S5c: aim + senjata").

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

S5b (bawah): special action + panel kekunci + animasi pemain lain ikut sync. S5c (paling bawah): senjata dari server,
aim + senarai senjata ke server, senjata + bidik + tembakan (visual) pemain lain. Belum ada: kenderaan berayun bila
mabuk (S6), peluru + damage (S9).

## Uji S1 + S2 + S3 + S4 + S5a + S5b + S5c sekali (satu sesi server)

Ikut `S3_PANDUAN.md` "Uji S1 + S2 + S3 sekali", `S4_PANDUAN.md` langkah 4-10, langkah 3-6 di bawah (S5a), lepas tu
S5b langkah 3-6, lepas tu S5c langkah 3-6. Jangan taip `/q` (S4 langkah 11) sebelum S5c habis: `/q` tutup app.

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru, salin `mc_test.amx` ke
   folder `gamemodes` (ganti yang lama), dan folder `npcmodes` artifact ke folder server (ganti: `mc_walk.amx` baru +
   rakaman baru `recordings/mc_show.rec` untuk S5b).
2. Jalankan `samp-server.exe`. Konsol: `[TEST] MALAYCITY Engine test gamemode, phase S5b`, kemudian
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
6. (Pilihan) taip `/s5` sekali lagi untuk ulang. Lepas tu terus ke **S5b** (bawah). Hantar log sekali di hujung S5b.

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

# S5b: special action

Server hantar `SetPlayerSpecialAction` (RPC 88). Telefon buat aksi tu, lapor balik dalam sync on-foot (paket 207:
bait aksi khas + animasi u32 ikut jadual ID SA-MP 1811 animasi), jadi server (`GetPlayerSpecialAction`,
`GetPlayerAnimationIndex`) dan pemain lain nampak. Pemain lain yang buat special action pula dilukis ikut sync mereka.

- **Jetpack** (2): terbang ikut kayu bedik. Bila dibuang, tiada jetpack tertinggal di tanah.
- **Angkat tangan** (10), **telefon** (11, simpan = 13).
- **Tari** (5-8): gaya WOP / GFUNK / RUNNINGMAN / STRIP. Kayu bedik = gerak tari (8 arah), tahan LARI + kayu bedik =
  8 gerak lain.
- **Bir / rokok / wain / sprunk** (20-23): objek di tangan kanan. Butang tumbuk = teguk / sedut (bir + wain: mabuk
  +1250).
- **Kencing** (68): animasi + pancutan air depan badan.
- **Gari** (24): tangan ke belakang (pintu #27), tak boleh lari, lompat, tumbuk, senjata disimpan.
- **Angkat barang** (25): pose tangan depan, tak boleh lari, lompat, tumbuk.
- **Panel kekunci** (gaya C13 app lama, kiri atas bawah HUD): butang cip buka baris `< TAB ALT H F Y N 2`.
  `F` = KEY_SECONDARY_ATTACK (hentikan tari / angkat tangan / telefon / kencing, buang botol), `ALT` = KEY_WALK,
  `2` = KEY_SUBMISSION, `Y` / `N` / `H` = KEY_YES / KEY_NO / KEY_CTRL_BACK, `TAB` = senarai pemain, `<` = tutup. Bila
  ada aksi yang F boleh hentikan, panel buka sendiri dengan tip (`F = STOP DANCE`, `F = DROP BOTTLE · PUNCH = SIP`).
  Panel ingat buka / tutup.
- **Animasi pemain lain ikut sync**: animasi bernama (tari, minum, ApplyAnimation) dimain semula dari jadual ID;
  animasi asli GTA (jalan / lari) diabaikan (ped ikut sync kedudukan).

Belum ada: `ESC` (S11 menu) dan `G` (S6 naik kenderaan penumpang) dalam panel, ditambah bila fasa tu siap.

## Laptop (S5b)

1. Sama dengan S5a langkah 1-2 (amx + folder `npcmodes` baru: tanpa `mc_show.rec`, MC_Walker tak buat apa-apa di
   langkah 16-24).
2. Pastikan konsol tulis `[TEST S3] walker MC_Walker spawned`.

## iPhone (S5b)

3. Lepas SPAWN, cari **panel kekunci**: plat kecil hitam dengan ikon cip di kiri atas (bawah HUD). Ketik cip: baris
   butang keluar. Tekan `ALT`, `2`, `Y`, `N`, `H` sekali setiap satu: konsol laptop tulis
   `[TEST S5B] key down id N: KEY_WALK ALT`, `KEY_SUBMISSION 2`, `KEY_YES Y`, `KEY_NO N`, `KEY_CTRL_BACK H`. `TAB` buka
   senarai pemain. `<` tutup panel.
4. Berdiri dekat jalan depan rumah CJ (MC_Walker nampak). Ketik log chat, taip `/s5b`, hantar. Hijau
   `[TEST S5B] /s5b received: the special action test starts`. Setiap langkah ada mesej biru dalam chat; konsol tulis
   `[TEST S5B] step N: special action now A, animation ...` (apa server nampak dari sync telefon, untuk langkah
   sebelumnya):

   | Langkah | Telefon patut nampak | Kau buat |
   |---|---|---|
   | 1 | **jetpack** di belakang (8 s) | terbang dengan kayu bedik |
   | 2 | jetpack hilang, kau jatuh; tiada jetpack di tanah | - |
   | 3 | **angkat tangan**, panel buka sendiri, tip `F = HANDS DOWN` | tekan **F**: tangan turun |
   | 4 | **telefon** di telinga | - |
   | 5 | telefon disimpan | - |
   | 6 | **menari** (pertama kali mungkin lambat sikit: pustaka dimuat) | gerak kayu bedik: gerak tari; tahan LARI + kayu bedik |
   | 7 | masih menari, tip `F = STOP DANCE` | tekan **F**: berhenti |
   | 8 | **botol bir** di tangan, butang tumbuk muncul, tip `F = DROP BOTTLE · PUNCH = SIP` | ketik **tumbuk**: teguk, kamera berayun sikit |
   | 9 | **cerut** di tangan | tumbuk = sedut asap |
   | 10 | **botol wain** | tumbuk = teguk |
   | 11 | **cawan sprunk** | tekan **F**: cawan jatuh ke tanah, hilang lepas 3 s |
   | 12 | **kencing** (air memancut depan) | (pilihan) F hentikan |
   | 13 | **bergari**, tangan ke belakang | cuba lari, lompat, tumbuk: semua tak jalan |
   | 14 | **angkat barang** (tangan depan) | jalan: boleh, lari / lompat / tumbuk: tak |
   | 15 | biasa semula | lari + lompat: boleh |
   | 16 | **MC_Walker** berhenti di tengah jalan: telefon di telinga | tengok MC_Walker |
   | 17 | MC_Walker angkat tangan | |
   | 18 | MC_Walker pegang bir, teguk sekali | |
   | 19 | MC_Walker bergari (tangan ke belakang) | |
   | 20 | MC_Walker angkat barang | |
   | 21 | MC_Walker kencing (air memancut) | |
   | 22 | MC_Walker menari, satu gerak tari di tengah | |
   | 23 | MC_Walker **terbang naik 4 m dengan jetpack** (jetpack nampak di belakang dia) | |
   | 24 | MC_Walker biasa, jalan semula | |

   Akhir: hijau `[TEST S5B] done`.
5. Konsol laptop yang patut ada: langkah 2 `special action now 2`, langkah 4 `now 0` (lepas F), langkah 5 `now 11`,
   langkah 7 `now 5, animation N WOP:...`, langkah 8 `now 0`, langkah 9 `now 20, ... drunk N` (N lebih 0 kalau kau
   teguk), langkah 13 `now 68, animation 984 PAULNMAC:PISS_LOOP`, langkah 14 `now 24`, langkah 15 `now 25`,
   langkah 16 `now 0`.
6. (Pilihan) taip `/s5b` lagi untuk ulang. Kalau MC_Walker jauh masa langkah 16, ulang bila dia dekat.
7. Akhir sekali `/q` (keluar + tutup app).
8. Hantar: `log.txt` telefon (Files > MalayCity), rakaman skrin (jetpack, tari, botol, gari, MC_Walker jetpack),
   gambar panel kekunci, isi konsol laptop.

## Baris log telefon yang dicari (S5b)

- `SetPlayerSpecialAction 2 USEJETPACK`, `special action reported in on-foot sync: 2 USEJETPACK` (setiap aksi sama).
- `key panel: f pressed`, `special action: hands down (F key)`, `special action: dance stopped (F key)`,
  `special action: DRINK_SPRUNK dropped (F key)`.
- `SetPlayerSpecialAction 11 USECELLPHONE`, `special action: cellphone put away (STOPUSECELLPHONE)`.
- `dance self WOP:DANCE_LOOP (...): played`, `dance move self WOP:DANCE_B1 (...)` (gerak ikut kayu bedik).
- `drink self BAR:dnk_stndM_loop (...)`, `drunk level 0 -> 1250 (drink)`, `smoke self GANGS:smkcig_prtl (...)`.
- `piss self PAULNMAC:PISS_LOOP (...)`, `carry self CARRY:crry_prtial (...)`, `carry end self ...`.
- `special action of MC_Walker (id 0): NONE -> USECELLPHONE` (setiap aksi MC_Walker),
  `network animation MC_Walker WOP:DANCE_LOOP (...): played` (animasi dari sync).
- `key panel: alt pressed`, `y pressed`, ...

## Kalau pelik (S5b)

- Panel kekunci tiada: muncul hanya lepas SPAWN dan bila hidup (sorok masa skrin pilih kelas, papan kekunci chat,
  dialog). Hantar gambar.
- Jetpack / objek tak keluar: cari `SetPlayerSpecialAction N ...: not possible now` dalam log (dalam kenderaan / ped
  belum sedia). Objek botol perlukan model 1543 / 1486 / 1546 / 1485 dalam data.
- Tangan tak ke belakang masa gari (langkah 13): pintu #27. Hantar rakaman.
- F tak hentikan tari: log patut ada `key panel: f pressed`. Kalau ada tapi tari jalan terus, hantar log.
- Butang tumbuk tak keluar masa pegang botol: hantar gambar skrin langkah 8.
- MC_Walker tak buat apa-apa di langkah 16: folder `npcmodes` lama (tiada `mc_show.rec`) atau NPC tak masuk. Konsol
  patut tulis `[TEST S5B] step 16: watch MC_Walker: phone at his ear`.
- Jetpack MC_Walker tak nampak (dia terapung tanpa jetpack): pintu #28. Hantar rakaman.

## Uji tanpa telefon S5b (CI)

Workflow `SA-MP test`: bot `Test_D` taip `/s5b` lepas S5a (~86 s selepas spawn). Bot balas mesej langkah dengan
pencetus `on:` (`tools/net_test/samp_test.cpp`): F (panel) di langkah 3, 7 dan 11, kayu bedik ke depan di langkah 6,
butang tumbuk di langkah 8, ALT di langkah 15, Y di langkah 16. Langkah 16-24: server panggil
`SetPlayerSpecialAction` terus pada bot `MC_Walker` (bukan NPC), MC_Walker buat aksi dalam game palsu dan lapor dalam
sync; `Test_D` semak aksi + animasi MC_Walker sampai lewat paket 207. Semakan `Test_D`: semua baris log di atas + game
palsu (`FAKE special_start self action 2`, `FAKE special_start id N action 11`, ...). Server: setiap langkah `special
action now ...` (sync 207 Test_D), langkah 9 `drunk` lebih 0 (paket 205), `key down` F x3 + ALT + Y, done.

## Fungsi S5b ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras S5b (`mc/samp/core/special_action.cpp` RPC 88 + lapor sync + pemain lain, `keys.cpp` panel kekunci, `anim_names.cpp` jadual 1811 animasi) | siap, tunggu CI + uji | belum build (kod sama) | belum build (kod sama) |
| Jambatan GTA (`mc/samp/game_mobile/special_gta.cpp`: jetpack, objek, gari, kencing, had lari / lompat, animasi sync) | siap (semak arm64), tunggu CI + uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Pintu #27 tulang gari, #28 jetpack pemain lain (`mc/doors/Code/Peds/Ped.cpp.patch`) | siap (patch tampal bersih), tunggu CI + uji | belum build (patch sama) | belum (F6) |
| Panel kekunci C13 (`mc/ui/mcui/index.html` `#kp`) | siap (uji render Playwright), tunggu uji telefon | belum build (UI sama) | belum (UI sama) |

# S5c: aim + senjata

Apa yang baru (14 Dis 2026):
- **Senjata dari server** (dipindah dari S9 supaya aim boleh diuji): `GivePlayerWeapon` (RPC 22: model dimuat,
  senjata terus di tangan), `ResetPlayerWeapons` (21), `SetPlayerArmedWeapon` (67: senjata yang memang ada sahaja,
  GTA tukar sendiri macam SA-MP PC), `SetPlayerAmmo` (145: senjata yang memang ada sahaja, macam client lama).
- **Aim ke server** (paket 203): mod kamera (53 bidik, 34 M4 orang pertama, 7 sniper, 4 biasa), arah depan + kedudukan
  kamera, pitch, zum, nisbah skrin, keadaan senjata (isi semula / peluru). 100 ms bila bidik atau tembak, 1 s lain
  (client R5); hantar bila berubah atau 500 ms sekali.
- **Senarai senjata ke server** (paket 204): 13 slot (senjata + peluru, yang berubah sahaja, 100 ms) + sasaran kunci
  (lock-on). Server tahu peluru yang tinggal (`GetPlayerWeaponData`) dan siapa kau kunci (`GetPlayerTargetPlayer`).
- **Kekunci bidik + tembak dalam sync on-foot** (207): KEY_HANDBRAKE (bidik) dan KEY_FIRE (tumbuk / tembak).
- **Pemain lain**: senjata di tangan ikut sync, skil PRO = pistol / uzi / sawnoff berkembar. Bidik: lengan + senjata
  dihala ke titik 50 m depan kamera dia (aim 203; NPC tiada 203, jadi lurus ke hadapan badan). Gerak semasa bidik =
  jalan mengiring (strafe), muka ikut arah dia. Tembak = animasi sentak + kilat muncung + asap + cahaya + bunyi +
  kelongsong.
- **Belum** (S9 bullet sync 206): peluru pemain lain kena orang / kereta / dinding, damage, darah. Senjata pemain lain
  diberi 0 peluru dalam game kita, jadi tembakan dia memang tak kena apa-apa (sengaja). Roket + api (flamethrower)
  pemain lain: tiada kesan tembak lagi. Tumbuk pemain lain: S9. Bidik dalam kenderaan: S6 / S8.

Tiada UI baru (tiada demo), tiada pintu baru.

## Laptop (S5c)

1. amx + folder `npcmodes` baru (S5a langkah 1): `mc_walk.amx` baru + rakaman baru `recordings/mc_aim.rec`.
2. Konsol: `phase S5c`, kemudian `[TEST S3] walker MC_Walker spawned`.

## iPhone (S5c)

3. Lepas S5b (atau terus lepas SPAWN), berdiri dekat jalan depan rumah CJ, MC_Walker nampak. Taip `/s5c`. Hijau
   `[TEST S5C] /s5c received: the aim + weapon test starts`. Setiap langkah ada mesej biru:

   | Langkah | Telefon patut nampak | Kau buat |
   |---|---|---|
   | 1 | **Desert Eagle** di tangan, 50 peluru | bidik MC_Walker (butang sasaran, atau kunci dia) + tembak beberapa kali |
   | 2 | **M4**, 200 peluru | bidik sekejap (tahan) |
   | 3 | Desert Eagle balik di tangan (SetPlayerArmedWeapon) | - |
   | 4 | tiada perubahan di tangan (M4 kini 30 peluru) | tukar ke M4 (ketik ikon senjata): 30 |
   | 5 | semua senjata hilang | - |
   | 6 | **MC_Walker** berhenti di jalan, muka ke arah spawn, **M4 di tangan** | tengok MC_Walker |
   | 7 | MC_Walker **bidik** (M4 diangkat ke bahu, hala ke depan) | |
   | 8 | MC_Walker **tembak**: kilat di muncung, asap, cahaya, bunyi, kelongsong jatuh. Peluru tak kena apa-apa (S9) | |
   | 9 | MC_Walker tembak **Desert Eagle** (satu tangan) | |
   | 10 | MC_Walker tangan kosong, jalan semula | |

   Akhir: hijau `[TEST S5C] done`.
4. Konsol laptop (apa server nampak dari telefon):
   - langkah 2: `server sees weapon 24 ammo N in slot 2, armed 24, aimed: camera mode 53, target T (...)`. N kurang dari
     50 kalau kau tembak (paket 204). `camera mode 53` kalau kau bidik (0 = server tak nampak bidik: paket 203).
     `target` = id MC_Walker kalau kau kunci dia (lock-on); bidik bebas tak kunci = `-1 (none)`.
   - langkah 3: `weapon 31 ammo 200 in slot 5, armed 31, aimed: camera mode 53` (atau 34 kalau M4 bidik orang pertama).
   - langkah 4: `armed 24`. Langkah 5: `weapon 31 ammo 30 in slot 5`. Langkah 6: `weapon 0 ammo 0 in slot 5, armed 0`.
   - langkah 8 (bot di CI sahaja): `walker camera mode 53 seen while aiming`. NPC laptop tiada aim 203: `camera mode 0`.
5. (Pilihan) taip `/s5c` lagi untuk ulang. Akhir sekali `/q`.
6. Hantar: `log.txt` telefon, rakaman skrin langkah 1 (kau tembak) + langkah 6-9 (MC_Walker pegang, bidik, tembak),
   isi konsol laptop.

## Baris log telefon yang dicari (S5c)

- `GivePlayerWeapon 24 ammo 50`, `GivePlayerWeapon 31 ammo 200`, `SetPlayerArmedWeapon 24`,
  `SetPlayerAmmo weapon 31 ammo 30`, `ResetPlayerWeapons`.
- `aim sync sent (packet 203): camera mode 53 (aiming), front (...)` bila kau bidik (mod lain bila berhenti).
- `weapons update sent (packet 204): target player N, ... weapons 2:24/50` (N = id MC_Walker bila kau kunci dia, peluru
  turun bila kau tembak).
- `MC_Walker (id 0) holds weapon 31`, `remote player 0: weapon 31 in hand, skill STD`, `MC_Walker (id 0) aims weapon 31`,
  `remote player 0: aims weapon 31 (gun task #1)`, `MC_Walker (id 0) aims weapon 31 and fires`,
  `remote player 0: shot effect #1 (weapon 31, no bullet: S9)`, `MC_Walker (id 0) holds weapon 24`.

## Kalau pelik (S5c)

- MC_Walker tak pegang senjata di langkah 6: folder `npcmodes` lama (tiada `mc_aim.rec`) atau NPC tak masuk. Konsol
  patut tulis `[TEST S5C] step 6: watch MC_Walker: M4 in his hand`. Log ada `holds weapon 31` tapi tiada senjata
  nampak: cari `weapon 31 model could not be loaded`, hantar gambar.
- MC_Walker pegang tapi tak bidik di langkah 7: cari `aims weapon 31` + `gun task` dalam log, hantar rakaman.
- Bidik tapi tiada kilat / bunyi di langkah 8: cari `shot effect #` dalam log.
- Konsol `camera mode 0` walaupun kau bidik: cari `aim sync sent (packet 203): camera mode 53` dalam log.
- Konsol `ammo 50` walaupun kau tembak: cari `weapons update sent (packet 204)` dalam log.
- Kau tak boleh tukar senjata / senjata tak keluar di langkah 1: cari `GivePlayerWeapon 24` dalam log.

## Uji tanpa telefon S5c (CI)

Workflow `SA-MP test`: bot `Test_D` taip `/s5c` lepas S5b (~210 s selepas spawn). Pencetus `on:`
(`tools/net_test/samp_test.cpp`): `fire` di langkah 1 (game palsu bidik 3 s: mod kamera 53, KEY_HANDBRAKE + KEY_FIRE,
kunci pemain lain pertama, peluru turun 1 setiap 0.25 s) dan `aim` di langkah 2 (bidik 4 s). Langkah 6-10: server beri
senjata terus pada bot `MC_Walker` dan hantar mesej `walker: aim now` / `fire now` / `deagle now`; MC_Walker bidik +
tembak dalam game palsu. Semakan `Test_D`: RPC 22 / 67 / 145 / 21 sampai game palsu, 203 mod 53, 204 (senjata + `2 slots
changed, weapons none` lepas reset), MC_Walker `holds weapon 31` / `24`, `aims`, `and fires`, `FAKE remote_aim ...
point` (aim 203 MC_Walker sampai). Server: langkah 2 peluru Desert Eagle 10-49 + mod 53 + sasaran MC_Walker, langkah 3
M4 200, langkah 4 armed 24, langkah 5 M4 30, langkah 6 reset, langkah 8 mod kamera MC_Walker 53, done. Kesan GTA
(task bidik, kilat, bunyi) hanya telefon boleh sahkan.

## Fungsi S5c ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Teras S5c (`mc/samp/core/weapons.cpp`: RPC 22/21/67/145, paket 203 + 204 hantar, 203 terima, keadaan bidik / tembak pemain lain) | siap (client ujian dibina tempatan), tunggu CI + uji | belum build (kod sama) | belum build (kod sama) |
| Jambatan GTA pemain sendiri (`player_gta.cpp`: senjata, aim, slot, sasaran kunci; kekunci bidik + tembak dalam `remote_gta.cpp`) | siap (semak arm64), tunggu CI + uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
| Jambatan GTA pemain lain (`weapon_gta.cpp`: senjata di tangan, task bidik + strafe, kesan tembak tanpa peluru) | siap (semak arm64), tunggu CI + uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
