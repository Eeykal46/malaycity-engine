# Panduan uji S2: pilih kelas, spawn, mati, RPC pemain sendiri

Server ujian sama dengan S1 (laptop, **samp-server 0.3.7-R2**, WiFi sama, port 7777). Skrip `mc_uji` fasa S2: 3 kelas,
kamera pilih kelas, dan lepas spawn pertama skrip jalankan **langkah 1-14 sendiri setiap 5 saat**. Konsol laptop
tulis `[UJI S2] langkah N: ... (telefon: ...)` = apa yang patut nampak di telefon masa tu.

Uji ni sekali gus uji S1 di iPhone (cari server WiFi, sambung, jam 21, skor 77, gmx): langkah bertanda **(S1)**.

Beri user **satu langkah setiap mesej** (tunggu dia kata siap).

## Laptop

1. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru (perlu log masuk GitHub),
   dapat `amx.zip`. Salin `mc_uji.amx` ke folder `gamemodes` server (ganti yang lama). `server.cfg` tak berubah dari S1
   (`gamemode0 mc_uji 1`, `port 7777`, `query 1`, filterscripts kosong).
2. Jalankan `samp-server.exe`. Konsol: `[UJI] gamemode ujian MALAYCITY Engine, fasa S2`.

## iPhone

3. Pasang IPA baru, SA-MP Client **ON**, tekan **MAIN**.
4. **Skrin muat** (macam SA-MP asal): pemandangan Los Santos dari bukit (kamera tetap, bandar di depan), tiada HUD,
   tiada butang kawalan. Notis pulau: `SEARCHING FOR SERVER…` → `CONNECTING TO SERVER…` → `JOINING THE GAME…`.
5. **Skrin pilih kelas**: pulau `CONNECTED · MALAYCITY UJI S2` (3 s) lepas tu `CLASS 01 / 03 · SKIN 106`. Kamera depan
   watak di Grove Street, watak baju hijau (106) menghadap kamera. Bawah tengah: butang `<` `SPAWN` (merah) `>`.
   Konsol: `[UJI S2] OnPlayerRequestClass id 0 kelas 0`. **(S1)** Konsol juga `[UJI S1] <nama> (id 0) masuk, client
   0.3.7` + `ClientCheck jawapan ... hasil 0`; 5 s lepas masuk langit jadi malam (jam 21, tak bergerak).
6. Tekan `>`: bunyi klik, pulau `CLASS 02 / 03 · SKIN 280`, watak jadi polis. Tekan `>` lagi: `CLASS 03 / 03 · SKIN
   294` (Woozie). Tekan `<`: balik ke 02.
7. Pergi ke `CLASS 03`, tekan **SPAWN**: pulau merah `SPAWN DENIED` 3 s, kekal di skrin pilih kelas. Konsol:
   `OnPlayerRequestSpawn id 0 kelas 2: DITOLAK sengaja`.
8. Tekan `<` (CLASS 02), tekan **SPAWN**: watak polis di tengah Grove Street pegang Desert Eagle, HUD + butang
   kawalan keluar, kamera belakang watak, pulau `1 PLAYER`. Boleh jalan. Konsol: `OnPlayerSpawn id 0 #1` dan
   `urutan ujian bermula`. **(S1)** Tekan pulau: papan skor tunjuk nama kau, skor **77** dan ping (tutup balik).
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
   | 13 | watak jatuh mati, `WASTED`, skrin gelap, hidup semula sendiri skin 105 (konsol: `OnPlayerDeath id 0, pembunuh 65535, sebab 255` lepas tu `OnPlayerSpawn #3`) |
   | 14 | (15 s lepas 13) mati lagi, lepas gelap keluar **skrin pilih kelas** semula |

10. Di skrin pilih kelas tu tekan **SPAWN**: konsol `[UJI S2] selesai: id 0 spawn semula selepas ForceClassSelection`.
11. **(S1)** Taip `gmx` dalam konsol laptop (Enter). Telefon: pemandangan Los Santos + `SERVER RESTARTING…`, lepas tu
    `RECONNECTED` dan skrin pilih kelas semula (`CLASS 01 / 03`, siang semula jam 12).
12. Hantar: `log.txt` telefon (Files > MalayCity), gambar skrin langkah 5, 8 dan 9-langkah yang pelik, isi konsol laptop.

## Baris log telefon yang dicari

```
[SAMP] skrin muat: kamera atas Los Santos, ped disimpan + dibekukan, HUD sorok (client lama ProcessLoadingScreen)
[SAMP] pemain sendiri: tersambung, pilih kelas (3 kelas di server)
[SAMP] skrin pilih kelas dibuka #1 (kelas 1/3)
[SAMP] RequestClass kelas 0 dihantar
[SAMP] SetPlayerCameraPos (2495.00, -1680.00, 15.00)
[SAMP] RequestClass kelas 0: boleh 1, skin 106, pos (2495.00, -1687.00, 13.50) sudut 0.0, senjata 0/0/0
[SAMP] skin pemain 0 -> 106
[SAMP] RequestSpawn ditolak: jawapan 0
[SAMP] RequestSpawn: jawapan 1 (boleh), spawn
[SAMP] Spawn #1: skin 280 di (2488.60, -1666.90, 13.40) sudut 180.0, pasukan 255, senjata 24/0/0 (pertama); RPC 52 dihantar
[SAMP] interior berubah 0 -> 1: RPC 118 dihantar
[SAMP] SetSpawnInfo: skin 105, pos (2490.00, -1670.00, 13.50) sudut 90.0, ...
[SAMP] RequestSpawn: jawapan 2 (SpawnPlayer server), spawn
[SAMP] mati #1: RPC 53 dihantar (sebab 255, pembunuh tiada), lepas hidup semula: spawn semula
[SAMP] hidup semula: spawn semula
[SAMP] ForceClassSelection: pilih kelas selepas mati / spawn seterusnya
[SAMP] hidup semula: pilih kelas (ForceClassSelection)
```

Garis debug bawah skrin: `MALAYCITY SA-MP S2 - tersambung: MALAYCITY UJI S2 (id 0, 1 pemain), pilih kelas 1/3 - ...`
(lepas spawn: `spawn #1`).

## Kalau pelik

- Kamera pilih kelas tunjuk tempat lain / langit: cari `SetPlayerCameraPos` dan `SetPlayerCameraLookAt` dalam log.
- Watak jatuh tembus tanah lepas spawn atau langkah 1/9/12: hantar log (kolisi dimuat dulu sebelum pindah, baris
  `SetPlayerPosFindZ: tanah tak dijumpa` kalau gagal).
- Lepas mati tak hidup semula (tersangkut gelap): cari `aliran mati GTA tak bermula` dalam log.
- Skin tak berubah: cari `skin ... bukan model ped` atau `model tak dapat dimuat`.
- Butang `<` `SPAWN` `>` tak jawab: cari `mcui:` dalam log (butang tak sampai ke native).

## Uji automatik (CI, tanpa telefon)

Workflow "Uji SA-MP" (`.github/workflows/uji_samp.yml`): selepas ujian S1 (Uji_A, Uji_B, gmx), client **Uji_C**
(`tools/uji_rangkaian/uji_samp` + game palsu `game_palsu.cpp` + `bot`) sambung 120 s ke open.mp + `mc_uji.amx`. Bot
tekan `>` `>` SPAWN (kelas 3 ditolak) `<` SPAWN, kemudian SPAWN lagi bila skrin pilih kelas keluar selepas
ForceClassSelection. Semakan client: jawapan RequestClass tiga kelas (skin 106/280/294), spawn ditolak, 4 kali spawn
(RPC 52), 2 kali mati (RPC 53), skrin pilih kelas 2 kali, setiap RPC langkah 1-14 sampai ke game palsu (pindah, sudut,
skin 102, nyawa 50, perisai 100, kawal 0/1, interior 1 + RPC 118, cari tanah, kamera, SetSpawnInfo + SpawnPlayer),
bunyi 1052/1053. Semakan server (`server.log`): spawn ditolak, `OnPlayerSpawn` 4 kali, `OnPlayerDeath` 2 kali,
`OnPlayerInteriorChange` 2 kali, `selesai`.

Yang CI tak uji: GTA sebenar (kamera, tukar model skin, model senjata, animasi mati + `WASTED`, HUD/butang kawalan
sorok, interior dilukis, tanah selepas pindah), mcui dalam WebView, dan samp-server 0.3.7 (CI guna open.mp).
