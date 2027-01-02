# Panduan uji C2: CEF sama macam asal

Uji sekali bila semua fasa CEF siap (C6), atau bila-bila kau nak cuba. Yang sama diuji di **Android, iPhone dan PC**. C1 dulu: `C1_PANDUAN.md`.

## Cara paling senang: server satu klik (Windows)
1. Ambil artifact `MALAYCITY_test_server` (workflow **Test server**). Extract.
2. Naikkan folder `upload_to_hosting/ceftest` ke `public_html` hosting kau. Sekali sahaja.
3. Buka `https://malaycity.com/ceftest/cef_test_more.html` dalam pelayar biasa. Page mesti keluar. Butangnya belum jalan di situ, itu betul.
4. Buka `START.bat`, masuk dengan app macam biasa.
5. Dalam game taip `/cef2`.

Server sendiri: pasang macam dalam C1. Dalam game tekan **More tests** di bawah panel CEF test.

## Uji dalam game
Panel **CEF test, more** keluar di kiri. Telefon: tarik panel tu ke atas untuk yang di bawah.

| Buat | Patut nampak |
|---|---|
| (terus bila buka) | `Opened 1 time`, hijau. Setiap kali buka lagi nombornya naik, juga **selepas app ditutup** |
| Tekan **radar** | Panel jadi lutsinar 2 saat supaya kau nampak: radar GTA hilang. Tekan lagi: balik |
| Tekan **money**, **health**, **weapon** | Bahagian tu sahaja yang hilang dan balik |
| Tekan **interface** | Semua nombor dan ikon di atas kanan hilang, radar kekal |
| Tekan **crosshair**, kemudian tutup panel dan bidik | Tiada tanda bidik |
| Tekan **Numbers of the player** | Darah, baju besi, nafas, bintang, senjata, peluru, duit, laju. Nombornya berubah sendiri |
| Tekan **Walk for 10 seconds and press keys**, kemudian tekan ALT, Y, N, H, F (telefon: butang kekunci; PC: papan kekunci) | Nama kekunci tertulis dalam panel, **dan** game pun terima kekunci tu |
| **Tone** | Bunyi keluar |
| Gerakkan **Volume** | Bunyi page sahaja yang kuat / perlahan |
| Semasa bunyi keluar: menu GTA > bunyi, ubah kuat kesan bunyi | Bunyi page ikut. Menu terbuka: page senyap |
| Semasa bunyi keluar: keluar ke skrin utama telefon (PC: klik tetingkap lain) | Page senyap, balik masuk: bunyi balik |
| Tekan lama dalam kotak **Copy this text**: Select all, Copy, kemudian Paste (PC: CTRL+A, CTRL+C, CTRL+V) | Teks masuk dua kali |
| Tekan kotak **Infernus** | Senarai keluar, pilih satu: `You chose ...` |
| **Alert**, **Confirm**, **Prompt** | Kotak di atas game. OK / Cancel betul. **Prompt**: taip nama kau, `Hello ...` |
| **Microphone for 5 seconds** | Kotak di tengah skrin: `malaycity.com` mahu guna mikrofon. **Allow**: bar hijau bergerak bila kau bercakap. 5 saat kemudian ia tertutup sendiri |
| Tekan **Microphone** lagi | Tiada soalan lagi (jawapan diingat sampai app ditutup) |
| Tutup app, buka lagi, tekan **Microphone**, pilih **Block** | `No microphone: NotAllowedError` |
| PC: **Developer tools** | Tetingkap alat pembangun Edge. Tekan lagi: tertutup |
| **Close this page** | Panel hilang, **semua** bahagian HUD yang disorok tadi balik |

## Gamemode lama kau
Tak perlu tukar apa-apa: `eeykal46.inc` lama, `mc_gamemode` dan page log masuk kau dipakai terus.
1. Server **open.mp** dengan `components/malaycity.dll`. Buang `eeykal46` dan `server` (samp-cef) dari senarai plugin lama.
2. `mc_gamemode.amx` yang sedia ada + plugin MySQL.
3. Masuk. Log server: `platform=ANDROID` (telefon) atau `platform=PC`, kemudian `loginReady diterima`.
4. Daftar, keluar, masuk balik, cuba kata laluan salah, kemudian yang betul.

`mc_baju`: page almari dia jalan, tapi bajunya menunggu fasa **B1** (fungsi `AddPedClothes`).

## Kalau tak jadi
| Nampak | Sebab |
|---|---|
| Chat: `The test pages are not at ...` | Folder `ceftest` belum naik, atau alamat dalam `scriptfiles/cef_site.txt` salah |
| **Microphone**: `needs an address with https` | Hosting `http://` biasa. Mikrofon hanya untuk `https://` (aturan pelayar, sama di semua tempat) |
| iPhone: kuat bunyi dari laman **lain** tak ikut GTA | iPhone tak benarkan skrip mengubahnya. Bunyi dari hosting yang sama dengan page: jalan |
| Page minta kamera | Ditolak. Hanya mikrofon |
| `<input type="file">` di Android | Belum ada |

Hantar `log.txt` app: semua baris CEF bermula dengan `cef:`.
