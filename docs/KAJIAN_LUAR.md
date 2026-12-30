# Kajian luar: apa yang tak cukup (24 Dis 2026)

Permintaan user 24 Dis 08:53: "cuba kau kaji lebih dalam lagi pasal ni apa yang tak cukup kaji di luar sana". App kita dibanding dengan client mobile lain,
dokumen open.mp, senarai server sebenar dan aduan pemain. Setiap jumpaan **disemak dalam kod kita** (fail disebut), bukan ikut ingatan. Belum ada yang dibuat:
tunggu user pilih. Bila siap: tukar lajur "Kita sekarang", tambah baris dalam `SENARAI_SAMP.md`.

## A. Kurang dalam SA-MP asli

| # | Item | Kita sekarang (disemak) | Kerja | Saiz |
|---|---|---|---|---|
| K1 | **Kata laluan server awam** | Alamat yang ditaip selalu disambung dengan kata laluan kosong (`mc_samp_server_address` dalam `network.cpp`). Server berkunci = "Wrong server password", tiada tempat menaip. PC: pelayar server minta kata laluan | Medan kata laluan dalam tab SA-MP launcher (atau kotak masa ditolak), hantar lewat `mc_launcher_save_address`. Launcher dah tahu server berkunci (`MCQuery.swift` `password`). Jangan simpan dalam log. **UI: demo dulu** | kecil |
| K2 | **Rangkaian IPv6 sahaja (data telefon)** | Soket SA-MP `AF_INET` sahaja (`SocketLayer.cpp`, `resolved_ip()`), kiraan pemain launcher pun. Audio stream dah sokong (`http_stream.cpp` `AF_UNSPEC`). Beberapa projek melaporkan iPhone pada telco IPv6 sahaja (T-Mobile AS, satu telco Korea) tiada laluan ke alamat IPv4 mentah; sumber lain bercanggah. **Belum diuji di telco Malaysia** | Alamat IPv4 lalu `getaddrinfo` (`AI_DEFAULT`): kalau dapat alamat IPv6 sintetik, guna soket `AF_INET6` dan petakan balik ke `PlayerID` IPv4 dalam SocketLayer. Ujian: NAT64 dalam CI Linux (`tayga` / `jool`) atau perkongsian internet Mac | sederhana |
| K3 | **Kekunci numpad jalan kaki** (NUM 8 / 2 / 4 / 6 = KEY_ANALOG_*) dan TAB = KEY_ACTION | Ada dalam kenderaan sahaja (`hydraulics_local_keys`, `moving_part_local_keys`). Panel kekunci: TAB ESC ALT H F Y N 2 | Baris kedua dalam panel kekunci. **UI: demo dulu** | kecil |
| K4 | **Sorok chat** (F7 di PC: tiga mod) | Tiada | Isyarat atau butang; mod disimpan. **UI: demo dulu** | kecil |
| K5 | **Huruf bukan Barat** (cp1251 Rusia, cp1250 Eropah Tengah, cp874 Thai ...) | cp1252 sahaja di semua tempat (`json_cp1252`, `cp1252_utf8`, atlas `font.cpp`, `MCQuery.swift`). PC ikut bahasa Windows pemain. Rusia: 2,934 daripada 20,380 pemain, 237 server (samp.directory) | Satu jadual aksara + tetapan "Server text". Fon Liberation kita dah ada huruf Cyrillic + Latin 2 + Vietnam, tiada Thai / Arab. TextDraw guna fon GTA: tak terlibat | sederhana |
| K6 | **Pengawal Bluetooth** | **Sebahagian siap 31 Dis** (P2, `SAMP_TERTINGGAL.md` J41): Y N H G 2 dari gamepad di semua platform, belum dicuba dengan gamepad sebenar. Papan kekunci luar di telefon belum (kod PC boleh dipakai semula, tanya user). Asal: kod dari port Linux (`SDL_ios.cpp` `WarGamepad_*`), **tak pernah diuji**. Hon, nitro, tembak dari kereta dan Y N H 2 ALT dibaca dari butang sentuh sahaja, jadi tak sampai ke server. Papan kekunci luar (iPad): T, TAB, Y, N, H pun tak disambung | Baca `CPad` juga; petakan D-pad / butang bebas ke Y N H 2. PC (F6) perlukan perkara yang sama | sederhana |
| K7 | **Model kustom 0.3.DL** (179, 181-185 + medan tambahan dalam 32, 44, 68, 128, 153, 171) | Tiada. Sambung sebagai 0.3.7: server open.mp terima, server 0.3.DL sahaja akan tolak | Jabat tangan 0.3.DL, muat turun http + cache ikut CRC, IMG tambahan, tekstur DXT dinyahmampat untuk telefon. Contoh: isu #1 `Kallzzxa/SA-MP-Mobile-Launcher` | besar |
| K8 | Pautan `samp://` buka app | Alamat `samp://` diterima bila ditaip, tapi app tak daftar skema tu dalam Info.plist | `CFBundleURLTypes` + isi alamat | kecil |
| K9 | **SIAP 26 Dis** (`S9_PANDUAN.md` S9l, `/s9l`). **Ghost mode** `TogglePlayerGhostMode` (open.mp sahaja; dijumpa 26 Dis) | Dulu tiada: pemain lain kekal keras. Server cuma tukar aksi khas dalam paket 207 dia jadi 3 (ENTER_VEHICLE, open.mp `player_pool.hpp`); client SA-MP matikan kolisi ped pemain lain bila aksi dia 3 **atau** dia sedang menumpang kenderaan / objek, dan hidupkan semula masa tembakan kita dikira (rujukan `SAMP-Mobile` `remoteplayer.cpp` Process, `ApplyCollisionChecking`). Kita baca aksi 3 untuk naik kenderaan sahaja (`remote_gta.cpp`) | Langkau kolisi ped lawan ped lewat `mc_samp_no_collision` (peluru tetap kena), untuk aksi 3 dan yang menumpang. Ujian: bangku GTA + bot | kecil |

## B. Client mobile lain ada, kita belum

| # | Item | Siapa ada | Dalam pelan kita |
|---|---|---|---|
| L1 | Senarai server: pemain, ping, mod, kegemaran, tapis | ReSA (dulu Alyn), launcher open.mp (F9 dalam game) | C5. Sumber: `https://api.open.mp/servers` (JSON: `ip hn pc pm gm la pa vn omp pr`) + pertanyaan UDP yang launcher dah ada |
| L2 | Voice chat (SampVoice) | ReSA, beberapa launcher Android | M4, dikaji 28 Dis: `KAJIAN_VOICE.md` |
| L3 | Halaman web dalam game (CEF) | ReSA; `samp-cef` (QUIC, port + 2) dan `omp-cef` (KCP) ada port Android guna WebView | M1 ialah protokol MALAYCITY sendiri (RPC 240-248). Dua protokol awam tu boleh ditambah kemudian atas WKWebView yang sama |
| L4 | Susun dan besarkan semua butang + HUD, pilih crosshair | ReSA | Butang GTA: menu GTA sendiri (`AdjustableHUD.cpp`). UI kita (chat, panel, kill feed): M5 |
| L5 | Pek mod, skrip Lua, 35 bahasa | ReSA | Tiada |

ReSA: iPhone masih beta tertutup (iOS 15.1 ke atas), Android + PC sudah ada.

## C. Aduan pemain tentang client lain: kita macam mana

| Aduan | Kita |
|---|---|
| Nombor plat tak betul | RPC 123 siap, lulus CI; belum disahkan di telefon |
| Tetapan kolisi dari server tak jalan | RPC 167 siap (pintu #29-#32) |
| Berdiri atas kereta tak jalan | Siap + diukur 24 Dis (pintu #156) |
| Kenderaan sedikit lari dari tempat sebenar | Diukur 24 Dis: kereta paling jauh 0.36 m pada 90 km/j |
| Kamera berpusing sendiri dengan pengawal Xbox | Belum diuji (K6) |
| Crash bila main lama | **Belum diuji di telefon.** CI: 35 minit semua fasa dengan pengesan memori, protokol sahaja |
| Skin SA-MP ghaib tanpa pek data | Model yang tiada = ganti (`model_gta.cpp`); pek `SAMP/` dari hosting |

## D. Tak boleh / tak patut dibaiki

- Server yang hanya terima client rasmi: open.mp ada `IsPlayerUsingOfficialClient` dan `IsPlayerUsingOmp`, dan ada server yang terus kick. Kita jawab
  ClientCheck (103) dengan jujur (0). Jangan pura-pura jadi PC: pilih server yang benarkan pemain mobile.

## E. Yang disahkan masa kajian ni

- Ujian penuh kita guna open.mp **1.6.7.3218** (24 Dis), versi yang paling kerap dalam bahagian senarai server yang dibaca.
- Semua 12 paket sync + setiap RPC untuk client 0.3.7 dalam `Shared/NetCode` ada pengendali: 158 daripada 166; baki = 0 (kosong), 54 (bot server), 179 + 181-185 (0.3.DL).
- **26 Dis, disemak semula** (user: "di semua fungsi dari opemp dan samp biasa dah masukkan semua ka") lawan open.mp `fd3baca` (24 Dis) + `omp-stdlib` `716125e` (8 Dis,
  941 fungsi, 91 callback): 146 daripada 154 nombor RPC + semua 12 paket ada. Tiada mesej baru. Setiap fungsi yang open.mp sahaja ada disemak dalam kod servernya: semua guna
  mesej biasa, kecuali ghost mode (K9). Callback: semua mesej client ke server dihantar kecuali muat turun model (0.3.DL).
- Arahan client rasmi (open.mp docs): semua ada. `/vw` tiada: arahan tu hanya bermakna untuk 0.3.DL (RPC 48).

## Sumber

open.mp: docs/client/ClientCommands, docs/changelog, IsPlayerUsingOfficialClient, IsPlayerUsingOmp, api.open.mp/servers. Client lain: alynsampmobile.pro, resa-mp.com,
github RipeStore/SA-MP_Mobile, kuzia15/SAMP-Mobile (isu), Kallzzxa/SA-MP-Mobile-Launcher isu #1, weikton17/samp-cef-android-port, a2664955622/omp-cef-android.
Pemain: samp.directory (stats, how-to-play/mobile), sa-mp-launcher.en.download.it. IPv6: JoStevens1/ios-hotspot-proxy-app PR #1, Indosaram/hotspot-proxy PR #1,
developer.apple.com/forums/thread/745506 (tak menjawab terus). Senarai server dibaca separuh sahaja (~400 entri).

## Susunan cadangan

K1 + K2 + K3 + K4 (satu batch, UI demo dulu), kemudian K6 + L1, kemudian M1. K5 dan K7 hanya kalau dia nak pemain luar.
