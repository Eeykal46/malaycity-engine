# Panduan uji C1: CEF (halaman web dalam game)

Uji sekali bila semua fasa CEF siap (C6), atau bila-bila kau nak cuba. Yang sama diuji di **Android, iPhone dan PC**.

## Pasang di server (sekali sahaja)
1. Ambil artifact `MALAYCITY_server_plugin` (workflow **CEF**). Extract.
2. `components/malaycity.dll` masuk folder `components` server **open.mp**. Server Linux: `malaycity.so`.
3. `include/malaycity.inc` dan `include/cef.inc` masuk folder include pengkompil PAWN (untuk skrip kau sendiri nanti).
4. `test/cef_test.amx` masuk folder `gamemodes` (dah siap compile). Dalam `config.json`: `"main_scripts": ["cef_test 1"]`.
5. Naikkan dua fail dalam folder `web` ke hosting kau.
6. Buat fail `scriptfiles/cef_site.txt`. Isi: alamat folder tu, mesti ada `/` di hujung. Contoh `https://malaycity.com/ceftest/`
7. Buka server. Log mesti ada dua baris ni:
   - `[malaycity] cef: on`
   - `[test] pages come from https://malaycity.com/ceftest/`

## Uji dalam game
Masuk server macam biasa. Panel **CEF test** terus keluar di kiri skrin. Telefon: tarik panel tu ke atas untuk butang yang di bawah.

| Buat | Patut nampak |
|---|---|
| (terus bila masuk) | `This page: HTTP 200`, hijau. Game nampak di kanan panel |
| Tekan **Ask the server** | `PASS: text, numbers and decimals arrived` |
| Tekan kotak **Type here**, taip, tekan **Send** | `The server got "..."`. Papan kekunci telefon tak menutup kotak |
| Tekan **Second page** | Kotak kecil di kanan bawah, nombor berjalan |
| **Tone** | Bunyi keluar. Tekan lagi: berhenti |
| Semasa bunyi keluar: **Hide** | Kotak dan bunyi hilang |
| **Show** | Kotak dan bunyi balik. Nombor tadi terus berjalan, tak mula dari 0 |
| **Close** | Kotak hilang |
| Tekan **Walk for 6 seconds** | Kau boleh jalan / pusing kamera 6 saat dengan panel masih nampak, kemudian panel pegang kawalan semula |
| Tekan **Page that does not exist** | `PASS: HTTP 404` |
| Tekan **Server that does not exist** | `PASS: status 0` |
| Sentuh tempat kosong di luar panel | Tiada apa jadi pada game (panel pegang semua sentuhan, sama macam CEF asal) |
| Buka menu GTA semasa **Walk** | Panel hilang selagi menu terbuka |
| Tekan **Close this page** | Panel hilang, game macam biasa, chat boleh dibuka |

PC sahaja: semasa panel pegang kawalan, tetikus nampak, semua kekunci masuk ke panel. `F8` (gambar) dan `ALT+ENTER` masih jalan.

## Kalau tak jadi
| Nampak | Sebab |
|---|---|
| Log server `OnCefInitialize 0 0` | App lama (tiada CEF), atau client SA-MP biasa |
| Halaman tak keluar, `OnCefBrowserCreated 0 1 0` | Alamat salah, hosting mati, atau sijil `https` rosak |
| `OnCefBrowserCreated 0 1 404` | Fail tu tiada di alamat tu |
| Tiada `[malaycity]` langsung dalam log server | `malaycity.dll` bukan dalam `components`, atau server lama `samp-server.exe` |

Hantar `log.txt` app: semua baris CEF bermula dengan `cef:`. Ralat JavaScript halaman kau pun ada di situ (`cef: page error:`).

## Skrip siap orang lain
Contoh asal samp-cef (`examples/pwd-prompt`) jalan tanpa diubah satu huruf pun: `#include <cef>` masih boleh, alamat halaman sahaja tukar ke hosting kau.
