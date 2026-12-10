# Panduan uji S1: sambung ke server (server ujian di laptop)

Server ujian jalan di laptop. iPhone dan laptop guna **WiFi yang sama**. Game cari sendiri server SA-MP dalam WiFi
(port **7777**), tak perlu taip IP. Server MALAYCITY RP sebenar belum disambung dalam fasa ni.

**10 Dis 2026: build S2 keluar. Uji S1 dan S2 sekali ikut `S2_PANDUAN.md`** (langkah bertanda S1). Beza dari
panduan ni: `mc_uji.amx` terkini nama server `MALAYCITY UJI S2`; lepas sambung keluar skrin muat (pemandangan LS) dan
skrin pilih kelas, pulau tunjuk kelas (bukan bilangan pemain) sampai spawn; papan skor dibuka lepas spawn.

Beri user **satu langkah setiap mesej** (tunggu dia kata siap).

## Laptop (sekali sahaja)

Server: **samp-server 0.3.7** kalau laptop dah ada (sama dengan server MALAYCITY sebenar: `server.cfg`
`plugins mysql eeykal46 server`, `MALAYCITY_FULL/NOTA_PROJEK.txt` Okt 2026). **Tiada samp-server** (laptop user, 9 Dis
2026): guna **open.mp** dari GitHub rasmi. Laman SA-MP sekarang (sa-mp.mp/downloads, semak 9 Dis 2026) cuma ada client,
tiada pakej server; salinan samp-server di laman lain dielak. open.mp terima client 0.3.7 (`network.allow_037_clients`
lalai `true`), query hidup (`enable_query` lalai `true`), port lalai `7777`, dan `mc_uji.amx` jalan tanpa compile
semula. Plugin samp-cef belum tentu jalan di open.mp, jadi server MALAYCITY sebenar tak diubah.
Laptop user (9 Dis): open.mp dicuba dulu (jalan, 22:55), lepas tu user pilih **samp-server 0.3.7-R2** yang dia dapat
sendiri (`samp037_svr_R2-2-1_win32.zip`, exe tulis `v0.3.7-R2`, isi pakej standard tanpa fail lain). Ini yang dipakai.

open.mp dan samp-server ada versi Windows dan Linux sahaja. Laptop Mac: berhenti, bincang dulu.

1. - Ada samp-server: salin folder (yang ada `samp-server.exe`) jadi folder baru `server_uji`, supaya server MALAYCITY
     asal tak berubah.
   - Tiada: muat turun `open.mp-win-x86.zip`
     (https://github.com/openmultiplayer/open.mp/releases/latest/download/open.mp-win-x86.zip, v1.6.7.3218 masa semak),
     klik kanan > **Extract All** > **Extract**. Hasil: `open.mp-win-x86\Server\omp-server.exe` (disahkan laptop user
     9 Dis 22:48: jalan dengan mod contoh `gungame`, `Legacy Network started on port 7777`).
2. Tutup server kalau sedang jalan. Muat turun artifact **amx** dari run CI "PAWN" terbaru (perlu log masuk GitHub),
   dapat `amx.zip` (`mc_uji.amx` + `mc_uji.log`). Salin `mc_uji.amx` ke folder `gamemodes` (open.mp: `Server\gamemodes`).
3. Tetapkan gamemode:
   - open.mp: buka `config.json` (Notepad). Dalam `"pawn"` tukar `"main_scripts"` (asal `["gungame 1"]`) jadi
     `["mc_uji 1"]`. Port kekal `7777`. `"rcon"` biar: config asal dah boleh mula (9 Dis 22:48); docs open.mp kata server
     tak mula kalau password `changeme`, jadi tukar hanya kalau konsol mengadu.
   - samp-server: dalam `server.cfg` tulis `gamemode0 mc_uji 1`, `port 7777`, `query 1` (game cari server lewat query;
     `query 0` = tak jumpa), kosongkan baris `filterscripts` (asal `gl_actions gl_realtime gl_property ...`; gl_realtime
     ubah jam) dan tukar `rcon_password` dari `changeme` (exe enggan mula: "Your password must be changed from the
     default password"). Jadi bila konsol tunjuk `filterscripts = ""`, `Loaded 0 filterscripts.` dan baris `[UJI]`.
4. Jalankan `omp-server.exe` (atau `samp-server.exe`). Keluar "Windows protected your PC": **More info** > **Run
   anyway**. Windows Firewall tanya: tanda kotak **Private** dan **Public** (server ujian sahaja, boleh buang nanti),
   tekan **Allow access**. Konsol patut tunjuk `[UJI] gamemode ujian MALAYCITY Engine, fasa S1`. Amaran open.mp
   `Couldn't announce legacy network to open.mp list` (Status 406) = biasa, abaikan: senarai server internet tak dapat
   capai laptop, uji WiFi tak terjejas.

## iPhone

5. Sambung iPhone ke WiFi yang sama dengan laptop. Pasang IPA baru, SA-MP Client **ON**, tekan **MAIN**.
6. Kali pertama iOS tanya "MalayCity would like to find and connect to devices on your local network": tekan
   **Allow**. (Tertekan Don't Allow: Tetapan iPhone > MalayCity > Local Network ON, buka game semula.)
7. Notis pulau atas tengah (gaya launcher, English; 10 Dis 2026 ganti kad tengah): `SEARCHING FOR SERVER…` →
   `CONNECTING TO SERVER…` → `JOINING THE GAME…` → `CONNECTED · MALAYCITY UJI S1` (3 s) → `1 PLAYER`. Garis debug
   bawah skrin: `MALAYCITY SA-MP S1 - tersambung: MALAYCITY UJI S1 (id 0, 1 pemain)`.
8. Konsol laptop: `[UJI S1] <nama> (id 0) masuk, client 0.3.7` dan `[UJI S1] ClientCheck jawapan ... hasil 0`.
9. Tunggu 5 saat: konsol `[UJI S1] SetWorldTime(21) dihantar`, langit di telefon jadi malam (jam 21:00, tak bergerak).
10. Tekan pulau kecil di atas skrin: papan skor tunjuk nama kau, skor **77** dan ping.
11. Taip `gmx` dalam konsol laptop (Enter). Telefon: notis `SERVER RESTARTING…`, lepas tu `RECONNECTED` dan
    tersambung semula sendiri (siang semula, jam 12).
12. (Kalau ada client kedua: PC SA-MP / app Android lama sambung ke IP laptop) pulau jadi `2 PLAYERS`, keluar jadi
    `1 PLAYER`.
13. Tutup app (leret ke atas). Konsol laptop: `[UJI S1] id 0 keluar, sebab ...`.
14. Hantar: `log.txt` telefon (Files > MalayCity), gambar skrin, dan isi konsol laptop (atau `log.txt` folder server).

## Baris log telefon yang dicari

```
[SAMP] rangkaian: cari server SA-MP dalam WiFi yang sama (port 7777), client 0.3.7, nama "..."
[SAMP] cari server WiFi: en0 192.168.x.x/24, 253/253 alamat port 7777, cubaan 1
[SAMP] jumpa server WiFi: "MALAYCITY UJI S1" di 192.168.x.x:7777 (0/50 pemain, gamemode "MALAYCITY uji S1")
[SAMP] sambung ke 192.168.x.x:7777 (192.168.x.x), cubaan 1
[SAMP] kunci auth: cabaran ..., jawapan dihantar (40 aksara)
[SAMP] RakNet bersambung (slot 0): ClientJoin dihantar (netgame 4057, client "0.3.7", nama "...")
[SAMP] InitGame: server "MALAYCITY UJI S1", id saya 0, jam 12, cuaca 1, ...
[SAMP] rangkaian: tunggu InitGame -> tersambung
[SAMP] dunia ikut InitGame: jam 12:00 ditahan, cuaca 1
[SAMP] ClientCheck: jenis 0x48 alamat 0x00000000 offset 0 bilangan 2, jawapan 0 dihantar
[SAMP] WorldTime: jam dunia 21
[SAMP] skor & ping: 1 pemain (id saya 0: skor 77, ping ...)
[SAMP] rangkaian: tersambung -> server mula semula (gmx): GameModeRestart (gmx), tunggu InitGame baru
```

## Kalau tak jumpa server

- Notis `ALLOW LOCAL NETWORK: SETTINGS > MALAYCITY` (log `0/253 alamat`): izin Local Network belum diberi (langkah 6).
- Cubaan naik tapi tak jumpa: Windows Firewall halang (langkah 4), server bukan port 7777, atau router asingkan peranti
  (WiFi tetamu / "AP isolation"). Cara lain: hidupkan **Personal Hotspot** iPhone, sambung laptop ke hotspot tu, buka
  semula server dan game.
- Notis `NO WIFI: JOIN THE SAME WIFI AS THE LAPTOP` (log `tiada WiFi`): iPhone guna data selular sahaja.
- Notis `SERVER OFFLINE`: server jumpa tapi tak jawab sambungan (server tutup / firewall), cubaan diteruskan senyap.

## Uji automatik (CI, tanpa telefon)

Workflow `.github/workflows/uji_samp.yml` ("Uji SA-MP", ubuntu): bina `tools/uji_rangkaian/uji_samp` (dulu `uji_s1`; kod `mc/samp/core`
+ RakNet `-DNDEBUG`, sama dengan telefon tanpa GTA), compile `mc_uji.pwn`, jalankan open.mp Linux x86 terbaru
(`config.json`: `main_scripts ["mc_uji 1"]`), dua client: Uji_A 60 s (tersambung, cek, skor:77, masa:21, join/quit
Uji_B, gmx), Uji_B masuk ~8 s selama 10 s; `gmx` ditulis ke konsol server (FIFO) ~25 s. Log server + client: artifact
`uji-samp-log`. Jalan sendiri bila `mc/samp/core`, `vendor`, `include`, `uji` atau `tools/uji_rangkaian` berubah.

Keputusan pertama 10 Dis 09:05 (run 48445231222): semua 10 semakan LULUS. Server: `[UJI S1] Uji_A (id 0) masuk,
client 0.3.7`, `ClientCheck jawapan dari id 0: jenis 0x48 alamat 0x0 hasil 0`, `SetWorldTime(21) dihantar`, Uji_B
masuk/keluar (sebab 1), gmx: mod mula semula, Uji_A masuk semula 12 s kemudian. Yang CI tak uji: cari server WiFi
(`cari_lan.cpp`), iOS (izin Local Network, firewall laptop), GTA (jam/cuaca dalam dunia, kad mcui sebenar).
