# Panduan uji S2: pilih kelas, spawn, mati, RPC pemain sendiri

Server ujian sama dengan S1 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777). Skrip `mc_test` fasa S2: 3 kelas,
kamera pilih kelas, dan lepas spawn pertama skrip jalankan **langkah 1-14 sendiri setiap 5 saat**. Konsol laptop
tulis `[TEST S2] step N: ... (phone: ...)` = apa yang patut nampak di telefon masa tu.

Uji ni sekali gus uji S1 di iPhone (cari server WiFi, sambung, jam 21, skor 77, gmx): langkah bertanda **(S1)**.

**amx 13 Dis 2026 ke atas (fasa S3):** konsol tulis `phase S3` dan pulau `MALAYCITY TEST S3`; langkah S2 tetap sama
(urutan S2 mula bila spawn **CLASS 02** polis, langkah 8; spawn CLASS 01 = urutan S3, `S3_PANDUAN.md`). Uji S2 **tanpa
NPC** (`server.cfg` tiada `maxnpc 1`) supaya telefon id 0 dan pulau `1 PLAYER` macam dalam panduan ni.

Beri user **satu langkah setiap mesej** (tunggu dia kata siap).

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru (perlu log masuk GitHub),
   dapat `amx.zip`. Salin `mc_test.amx` ke folder `gamemodes` server. Nama skrip bertukar 10 Dis 2026 (dulu
   `mc_uji`): dalam `server.cfg` tukar `gamemode0 mc_uji 1` jadi `gamemode0 mc_test 1`. Yang lain sama dengan S1
   (`port 7777`, `query 1`, filterscripts kosong). `mc_uji.amx` lama dalam `gamemodes` boleh dibuang.
2. Jalankan `samp-server.exe`. Konsol: `[TEST] MALAYCITY Engine test gamemode, phase S2`.

## iPhone

3. Pasang IPA baru, SA-MP Client **ON**, tekan **MAIN**.
4. **Skrin muat** (macam SA-MP asal): pemandangan Los Santos dari bukit (kamera tetap, bandar di depan), tiada HUD,
   tiada butang kawalan. Notis pulau: `SEARCHING FOR SERVER…` → `CONNECTING TO SERVER…` → `JOINING THE GAME…`.
5. **Skrin pilih kelas**: pulau `CONNECTED · MALAYCITY TEST S2` (3 s) lepas tu `CLASS 01 / 03 · SKIN 106`. Kamera depan
   watak di Grove Street, watak baju hijau (106) menghadap kamera. Bawah tengah: butang `<` `SPAWN` (merah) `>`.
   Konsol: `[TEST S2] OnPlayerRequestClass id 0 class 0`. **(S1)** Konsol juga `[TEST S1] <nama> (id 0) joined, client
   0.3.7` + `ClientCheck reply ... result 0`; 5 s lepas masuk langit jadi malam (jam 21, tak bergerak).
6. Tekan `>`: bunyi klik, pulau `CLASS 02 / 03 · SKIN 280`, watak jadi polis. Tekan `>` lagi: `CLASS 03 / 03 · SKIN
   294` (Woozie). Tekan `<`: balik ke 02.
7. Pergi ke `CLASS 03`, tekan **SPAWN**: pulau merah `SPAWN DENIED` 3 s, kekal di skrin pilih kelas. Konsol:
   `OnPlayerRequestSpawn id 0 class 2: DENIED on purpose`.
8. Tekan `<` (CLASS 02), tekan **SPAWN**: watak polis di tengah Grove Street pegang Desert Eagle, HUD + butang
   kawalan keluar, kamera belakang watak, pulau `1 PLAYER`. Boleh jalan. Konsol: `OnPlayerSpawn id 0 #1` dan
   `test sequence started`. **(S1)** Tekan butang TAB (panel kekunci): senarai pemain tunjuk nama kau, skor **77** dan ping (tutup balik).
9. Jangan tekan apa-apa, tengok telefon. Setiap 5 s (ikut konsol):

   | Langkah | Telefon patut nampak |
   |---|---|
   | 1 | watak pindah sikit (kamera potong) |
   | 2 | watak pusing menghadap selatan |
   | 3 | skin jadi Ballas baju ungu (102) |
   | 4 | bar nyawa tinggal separuh |
   | 5 | bar perisai penuh |
   | 6 | butang kawalan hilang, tak boleh jalan |
   | 7 | butang kawalan kembali |
   | 8 | dalam kedai senjata Ammu-Nation (konsol: `OnPlayerInteriorChange id 0: 0 -> 1`) |
   | 9 | keluar ke Grove Street, berdiri atas tanah (konsol: `1 -> 0`) |
   | 10 | kamera tetap dari atas, arah selatan |
   | 11 | kamera kembali belakang watak |
   | 12 | spawn semula di tempat baru, skin Grove 105 (konsol: `OnPlayerSpawn id 0 #2`) |
   | 13 | watak jatuh mati, `WASTED`, skrin gelap, hidup semula sendiri skin 105 (konsol: `OnPlayerDeath id 0, killer 65535, reason 255` lepas tu `OnPlayerSpawn #3`) |
   | 14 | (15 s lepas 13) mati lagi, lepas gelap keluar **skrin pilih kelas** semula |

10. Di skrin pilih kelas tu tekan **SPAWN**: konsol `[TEST S2] done: id 0 respawned after ForceClassSelection`.
11. **(S1)** Taip `gmx` dalam konsol laptop (Enter). Telefon: pemandangan Los Santos + `SERVER RESTARTING…`, lepas tu
    `RECONNECTED` dan skrin pilih kelas semula (`CLASS 01 / 03`, siang semula jam 12).
12. Hantar: `log.txt` telefon (Files > MalayCity), gambar skrin langkah 5, 8 dan 9-langkah yang pelik, isi konsol laptop.

## Baris log telefon yang dicari

```
[SAMP] loading screen: camera above Los Santos, ped parked + frozen, HUD hidden (old client ProcessLoadingScreen)
[SAMP] local player: connected, class selection (3 classes on server)
[SAMP] class selection screen opened #1 (class 1/3)
[SAMP] RequestClass class 0 sent
[SAMP] SetPlayerCameraPos (2495.00, -1680.00, 15.00)
[SAMP] RequestClass class 0: allowed 1, skin 106, pos (2495.00, -1687.00, 13.50) angle 0.0, weapons 0/0/0
[SAMP] player skin 0 -> 106
[SAMP] RequestSpawn denied: reply 0
[SAMP] RequestSpawn: reply 1 (allowed), spawn
[SAMP] Spawn #1: skin 280 at (2488.60, -1666.90, 13.40) angle 180.0, team 255, weapons 24/0/0 (first); RPC 52 sent
[SAMP] interior changed 0 -> 1: RPC 118 sent
[SAMP] SetSpawnInfo: skin 105, pos (2490.00, -1680.00, 13.50) angle 90.0, ...
[SAMP] RequestSpawn: reply 2 (SpawnPlayer server), spawn
[SAMP] death #1: RPC 53 sent (reason 255, no killer), after respawn: spawn again
[SAMP] respawn: spawn again
[SAMP] ForceClassSelection: class selection after death / next spawn
[SAMP] respawn: class selection (ForceClassSelection)
```

Garis debug bawah skrin: `MALAYCITY SA-MP S2 - connected: MALAYCITY TEST S2 (id 0, 1 players), class selection 1/3 - ...`
(lepas spawn: `spawn #1`).

## Kalau pelik

- Kamera pilih kelas tunjuk tempat lain / langit: cari `SetPlayerCameraPos` dan `SetPlayerCameraLookAt` dalam log.
- Watak jatuh tembus tanah lepas spawn atau langkah 1/9/12: hantar log (kolisi dimuat dulu sebelum pindah, baris
  `SetPlayerPosFindZ: no ground found` kalau gagal).
- Lepas mati tak hidup semula (tersangkut gelap): cari `GTA death flow did not start` dalam log.
- Skin tak berubah: cari `skin ... is not a ped model` atau `model could not be loaded`.
- Butang `<` `SPAWN` `>` tak jawab: cari `mcui:` dalam log (butang tak sampai ke native).

## Uji automatik (CI, tanpa telefon)

Workflow "SA-MP test" (`.github/workflows/samp_test.yml`): selepas ujian S1 (Test_A, Test_B, gmx), client **Test_C**
(`tools/net_test/samp_test` + game palsu `fake_game.cpp` + `bot`) sambung 120 s ke open.mp + `mc_test.amx`. Bot
tekan `>` `>` SPAWN (kelas 3 ditolak) `<` SPAWN, kemudian SPAWN lagi bila skrin pilih kelas keluar selepas
ForceClassSelection. Semakan client: jawapan RequestClass tiga kelas (skin 106/280/294), spawn ditolak, 4 kali spawn
(RPC 52), 2 kali mati (RPC 53), skrin pilih kelas 2 kali, setiap RPC langkah 1-14 sampai ke game palsu (pindah, sudut,
skin 102, nyawa 50, perisai 100, kawal 0/1, interior 1 + RPC 118, cari tanah, kamera, SetSpawnInfo + SpawnPlayer),
bunyi 1052/1053. Semakan server (`server.log`): spawn ditolak, `OnPlayerSpawn` 4 kali, `OnPlayerDeath` 2 kali,
`OnPlayerInteriorChange` 2 kali, `done`.

Yang CI tak uji: GTA sebenar (kamera, tukar model skin, model senjata, animasi mati + `WASTED`, HUD/butang kawalan
sorok, interior dilukis, tanah selepas pindah), mcui dalam WebView, dan samp-server 0.3.7 (CI guna open.mp).
