# Pelan sistem MALAYCITY (folder + suis + baju)

**Status 2 Jan 2027 15:29: MULA.** Kata user, tepat: "nanti aku test untuk semu platform, sekarang aku nak tambah system cef cuba check berapa fasa semua kaji lebih dalam aku dan inc dan plugin tiru
macam cef original tapi guna plugin kita sendiri macam dulu 1 plugin ada banyak system cef dan cinema dan clothes contoh". **Pelan yang dipakai = bahagian 10** (kajian + fasa); bahagian 5 - 9 = sejarah keputusan.
Ujian build sync (telefon + PC) dia buat kemudian. Voice: ujian dua telefon masih ditangguh.

## 1. Folder berasingan (keputusan user 30 Dis 12:13)
"system yang samp original kita jangan campur dengan system malaycity, kita buat folder lain ... aku takut bercampur nanti bug susah cari pastu kalau project tak
jadi boleh kita buang satu project saja".

```
game/            GTA asal (tak disentuh)
source/samp/         SA-MP asal sahaja
source/malaycity/    sistem kita, satu folder setiap sistem: clothes/ nametag/ vehicles/ voice/ ...
```

Dicadang (dia belum bantah, belum kata ok satu-satu):
- Sehala: `source/malaycity` boleh guna `source/samp`; `source/samp` tak pernah sebut `source/malaycity`. Sambungan lewat satu antara muka kecil (daftar RPC, sambung / putus,
  setiap bingkai, ped dicipta / tukar skin, mesej UI).
- Setiap folder ada kod, pintu GTA (`.patch`), ujian dan panduan sendiri. Log bertanda nama sendiri, contoh `[CLOTHES]`.
- CI: bina + uji SA-MP dengan semua sistem MALAYCITY OFF, dan sekali lagi ON. Buang satu sistem = padam folder dia.
- Data sistem kita (model baju, senarai ped baru) dalam folder hosting sendiri, bukan `SAMP/peds.ide`.
- Voice sekarang dalam `source/samp/core/voice*` + `game_mobile/voice_gta.cpp`: pindah ke `source/malaycity/voice` **selepas** ujian dua telefon lulus, bukan sebelum.

## 2. Suis setiap sistem
- Tempat dicadang: launcher > gear > tab baru **MALAYCITY** di sebelah tab SA-MP (`platform/shared/launcher/`), satu baris ON / OFF setiap sistem. Berkuat kuasa masa game
  mula. Disorok bila app keluar untuk umum.
- Dia belum pilih rupa: **gambar demo tab dulu**, dia pilih, baru kod.

## 3. Baju (M3), sistem pertama dalam folder tu
- Rujukan (`MALAYCITY_FULL`, baca sahaja): `mobile/.../samp/malaycity/mc_clothes.cpp`, `gamemode/filterscripts/mc_baju.pwn`, `NOTA_PROJEK.txt` 17-18 Okt. RPC 249-254 kekal.
- Source baju GTA ada (`Code/Clothes/`), jadi tiada hook. UI almari perlukan CEF (M1), atau dibuat dalam mcui.
- **ID ped baru ganti 145 / 146** (soalan dia 12:04, dicadangkan ya): client terima ID < 20000 yang berjenis ped, stor ped 1000 (~311 dipakai). open.mp `SetPlayerSkin`
  tiada had; samp-server 0.3.7 menukar skin luar 0-311 jadi CJ, jadi hosting mesti open.mp. ID belum dipilih: semak semua `.ide` hosting dulu. Belum diuji dalam game.
- Yang perlu ditukar: senarai skin dalam client, `MC_SKIN_M` / `MC_SKIN_F` dalam `mc_baju.pwn`, dua baris ped. Nama item baju kekal.
- **Tunggu dari user:** `MC_BAJU_PENUH_v5.zip` (model + tekstur; tiada dalam mana-mana repo). Lelaki dah diuji di Android lama; perempuan v5 belum.
- Belum buat dari dulu: uji pemain kedua, simpan dalam database, UI cipta watak, PC.

## 4. UI dari skrip FiveM untuk CEF (M1), soalan user 30 Dis 12:42 (idea, belum diputuskan)
"boleh ke guna source code contoh daru script fivem sebab aku tengok ui dia semua lawa". Jawapan: boleh untuk bahagian UI (HTML / CSS / JS), logik Lua ditulis semula dalam PAWN.
- Jambatan kecil: `SendNUIMessage` -> `window` event `message`; `fetch("https://<resource>/<callback>")` + `GetParentResourceName()` -> `cef.emit`. Dengan tu UI FiveM jalan hampir tanpa ubah.
- Perlu diubah: saiz skrin telefon (`tools/layout_check`), sentuh ganti tetikus + ESC, butang keluar, tiada kuning, gaya Pulau Dinamik, blur berat untuk telefon rendah.
- Lesen: sumber terbuka sahaja (contoh qb-* GPL-3.0, ox_lib LGPL-3.0), kekalkan kredit. Skrip berbayar / escrow / bocor: jangan.
- Dicadang: cuba satu UI dulu. Tunggu dia pilih yang mana.

## 5. Plugin CEF (M1): samp-cef asal atau buat sendiri? (soalan user 30 Dis 13:06, tunggu "ok")
Kata user: "aku nak buat system cef original dari source dia maksud dia fungsi semua sama dalam script pwn ... kalau guna plugin dia boleh ka atau lagi bagus buat plugin sediri".
Dicadang: **source plugin asal (ZOTTCE/samp-cef, GPL-3, commit f14fe4f 14 Jul 2026) + satu pembaikan kecil**, bukan dari kosong. Nama fungsi `cef.inc` kekal (16 native, 2 callback). Sama arah dengan
pelan dia 26 Nov (guna plugin asal kalau boleh).
- Fakta source: QUIC (quinn) atas UDP port server + 2 (7779), protobuf `proto/packets.proto`; plugin SA-MP 0.3.7 dan komponen open.mp (`cef.port_offset`). Client asal Windows x86 sahaja: Android / iOS / PC kita
  tulis sendiri (QUIC + protobuf + WebView, `cef.on` / `cef.emit` sama).
- **Masalah plugin asal** (`server-core/src/server.rs`): sambungan CEF dipadan dengan pemain ikut IP sahaja (`allowed: HashMap<IpAddr, i32>`, yang terakhir masuk menang). Dua pemain satu IP (WiFi sama, data
  telefon satu IP awam) yang masuk serentak boleh tertukar UI, dan bila satu keluar, IP tu dibuang untuk yang seorang lagi.
- Pembaikan dicadang: medan protobuf pilihan `player_id` dalam `RequestJoin`, server semak IP pemain tu = IP sambungan. Client asal tetap boleh masuk, dan client kita tetap boleh masuk plugin asal.
- Browser / video atas objek (tekstur): **dah pernah jalan di Android lama** (user "dah jadi", 6 Ogos 2026, sistem Cinema; dia ingatkan 30 Dis 13:14). Rujukan `MALAYCITY_FULL/mobile`: `mc_cinema.cpp`
  (tukar tekstur bahan masa objek dilukis), `CinemaPlayer.java` (video: MediaPlayer -> GL -> piksel, 512x256), `WebViewManager.java` (HTML: `WebView.draw()` setiap 150 ms bila tiada video, sebab `draw()` tak dapat
  menangkap `<video>`). Versi yang dipindah ke client 2.10 (20 Okt) tak pernah dicatat diuji. Enjin baru: `material_gta.cpp` + pintu #45 dah boleh letak gambar RGBA atas satu objek, tiada hook perlu.
  iPhone belum pernah ada: perlu cara sendiri (video AVPlayer, HTML dari WKWebView). Dev tools tiada guna di telefon.
- Hosting: perlu port UDP server + 2 terbuka. Rujukan lain: aurora-mp/omp-cef (MIT, aktif Dis 2026), nama fungsi lain, client Windows sahaja.

## 6. Cara buat CEF yang dicadang (30 Dis 13:17, dia kata "ok simpan memory" untuk bahagian 4 + 5; bahagian ni cadangan aku, tunggu "ok")
**Susunan: voice -> CEF (M1) -> baju (M3)**, sebab almari baju guna CEF.
- `source/malaycity/cef/`: teras C++ kongsi (sambungan QUIC, protobuf, senarai browser, event). Lapisan platform nipis: WebView Android, WKWebView iPhone, PC masa F6.
- Page disimpan dalam telefon: PAWN tetap beri URL biasa (`https://malaycity.com/cef/...`), app buka salinan yang launcher muat turun. Cepat, tak bergantung pada talian. Client PC asal tetap guna URL sama.
- Jimat telefon: WebView dibuat bila perlu sahaja, page tersembunyi dihentikan, had bilangan serentak. Ukur dulu: satu WebView banyak page (iframe) lawan satu WebView setiap page.
- Keselamatan: jambatan `cef` hanya untuk domain kita. Event dari page boleh dipalsukan: skrip PAWN mesti semak semua (duit, item, jarak).
- Penyesuai FiveM (`SendNUIMessage` / `fetch`) satu fail JS, dimasukkan oleh page yang perlu sahaja.
- Batch: C1 sambung ke plugin sebenar + satu page + `cef.on` / `cef.emit` (Android + iPhone); C2 semua fungsi `cef.inc`, banyak browser, sambung semula, dua pemain satu IP; C3 page simpanan, laju, semua saiz skrin;
  C4 UI pertama (demo gambar dulu); C5 UI atas objek + Cinema. Setiap batch masuk zip server ujian.
- Risiko terbesar = C1 (QUIC di telefon). Kalau gagal: event lewat sambungan SA-MP macam plugin lama, nama fungsi PAWN tetap sama.

## 7. Plugin eeykal46 disemak semula (30 Dis 13:22) — CADANGAN BAHAGIAN 5 + 6 BERUBAH, tunggu "ok" dia
Dia ingatkan: "aku pernah buat plugin sendiri tak silap nama eeykal46 plugin cef dan cinema dan clothes dan yang lain". Betul: `MALAYCITY_FULL/plugin/cefsrc` (`main.cpp` 1464 baris, 41 native: 9 CEF, clothes, gaya jalan,
suara ped, IFP, nametag + ikon; Cinema = fungsi PAWN dalam `eeykal46.inc`). CEF dia untuk Android sahaja, lewat sambungan SA-MP (RPC 240-248); PC guna samp-cef 1.4.1 di sebelah, dibalut dalam include.
- **Diuji 30 Dis** (dibina di Linux, server open.mp 1.6.7.3218 + client ujian): plugin dimuat, native pulangkan 1, tetapi **tiada apa sampai ke pemain**. Sebab: open.mp beri `rakserver` = nullptr
  (`Server/Components/Pawn/Plugin/Plugin.cpp`), plugin guna vtable RakServer 0.3.7-R2. Jadi ia hanya jalan di samp-server 0.3.7-R2.
- Plugin sendiri tetap perlu untuk baju / nametag / IFP, dan hosting nanti open.mp (ID ped baru): eeykal46 mesti dikemas kini juga.
- **Cadangan baru: satu plugin sendiri (eeykal46 baru) dengan nama fungsi CEF sama macam `cef.inc` asal** (16 native + 2 callback), dihantar lewat sambungan SA-MP. Komponen open.mp (API rasmi, tiada vtable); samp-server
  0.3.7-R2 ikut keperluan. Kelebihan: tiada port tambahan, pemain dikenal tepat (tiada masalah IP sama), app tak perlu QUIC (risiko terbesar C1 hilang), kod terima Android lama (`mc_cef.cpp`) boleh dirujuk.
- Kekurangan: client PC samp-cef asal tak boleh masuk; PC kita (F6) guna cara yang sama, atau samp-cef dipasang di sebelah macam dulu.
- Batch C1-C5 kekal, C1 = komponen open.mp + satu page di Android + iPhone.
- 30 Dis 13:29 (tepat): "aku nak tanya lagi satu kalau kita tak guna inc cef dan plugin dia dan dll dia tapi kita tiru balik macam original kita buat kita punya sdiri tapi guna yang dua semua boleh ka". Dijawab boleh:
  include, plugin dan bahagian app semua ditulis sendiri, nama + kelakuan fungsi sama. **Pembetulan:** plugin samp-cef asal tak boleh dipasang serentak dengan plugin kita bila nama native sama (bertembung).
  PC (F6): enjin pelayar tetap milik orang (WebView2 atau Chromium), bukan `cef-client.dll`. `cef_toggle_dev_tools` + `cef_always_listen_keys` di telefon: diterima, tiada kesan.

## 8. KEPUTUSAN CEF (user 30 Dis 18:05: "ok") + skrip CEF orang lain mesti boleh masuk
Kata user: "ok, tapi aku nak tanya lagi contoh lah aku ambik script dari luar yang orang share cef boleh masuk terus ka atau kita kena modify supaya boleh masuk server kita , aku nak semua sama macam universal".
**Diputuskan:** include, plugin (eeykal46 baru, komponen open.mp) dan bahagian app kita sendiri, nama + kelakuan fungsi sama macam samp-cef asal (bahagian 7).
Syarat "universal" (sasaran, belum dibuat):
- Fail bernama `cef.inc` (`#include <cef>`), semua 16 native + 2 callback + `CEFSTR` / `CEFINT` / `CEFFLOAT` + pemalar sama. Hujah event ke PAWN = satu string dipisah ruang, sama macam asal.
- JS: `cef.on`, `cef.off`, `cef.emit`, `cef.hide`, `cef.set_focus`. Event dalaman client asal juga: `game:hud:setComponentVisible`, `game:data:pollPlayerStats` -> `game:data:playerStats` (dipakai HUD / speedometer orang).
- Page tanpa saiz telefon: app papar pada kanvas maya saiz PC dan kecilkan ikut skrin, jadi muat tanpa ubah HTML.
- Butang keluar kecil + papan kekunci telefon untuk page yang hanya harap ESC / keyboard.
- Penyesuai pilihan: FiveM (`SendNUIMessage` / `fetch`), nama fungsi omp-cef (`CEF_CreateBrowser` ...) kalau perlu.
- Bukan CEF, tetap kena ubah: MySQL, pembolehubah gamemode, plugin lain (streamer, sscanf), URL hosting.
- Ujian terima C2: dua contoh asal dalam repo samp-cef (`examples/pwd-prompt`, `examples/cef150-smoke`) dikompil dan jalan tanpa ubah.

## 9. Fasa CEF, tempat folder, nama plugin (user 30 Dis 18:13)
Kata user: "kalau nak bua system cef kena ada berapa fasa , pastu pasal voice kau simpan nanti kita test sebab test tak habis lagi , pastu kau ingat tau pasal folder system malaycity di folder mana , pastu aku nak
plugin eeykal46 tukar ke malaycity nanti atau kau ada cadagan lagi kemas?"
- **Voice (M4): disimpan.** Ujian dua telefon belum habis, dia akan uji kemudian. M4c + M4d ditangguh sampai ujian tu.
- **Nama plugin: `malaycity.dll`** (Linux `malaycity.so`), ganti eeykal46. Keputusan dia 18:19, bukan `malaycity_server`. App PC baru tak boleh guna nama fail dll yang sama.
- **Folder server asing dari client** (dia 18:19, tepat: "mc/malaycity/ aku tak mahu macam ni plugin server jagan kacau degan folder client , aku nak guna malaycity.dll cuba bagi demo folder").
  Demo yang diberi (tunggu "ok"):
```
malaycity-engine/
   game/                 GTA asal
   source/               CLIENT sahaja (nama lama mc/, ditukar 30 Dis 18:25)
      samp/              SA-MP asal
      malaycity/         sistem kita dalam app: cef/ clothes/ nametag/ vehicles/ voice/
   server/               SERVER sahaja, tiada kod app
      plugin/            source malaycity.dll: core/ cef/ clothes/ nametag/ vehicles/
      include/           cef.inc, malaycity.inc
      test/              skrip .pwn ujian
      web/               page HTML ujian
   platform/  docs/  tools/
```
  Buang satu sistem = padam dua folder bernama sama (`source/malaycity/<x>` + `server/plugin/<x>`). Tiada `#include` antara `server/` dan `source/`: nombor RPC + susunan mesej ada dalam fail masing-masing, CI banding supaya sama.
  Nama fungsi lama (`AddPedClothes` ...) kekal, `eeykal46.inc` jadi satu baris yang memanggil `malaycity.inc`.
  Suis server: `config.json` `"malaycity": {"cef": true, "clothes": false}`; suis app: tab MALAYCITY dalam launcher.

| Fasa | Isi | Siap bila |
|---|---|---|
| C1 | folder + suis, plugin `malaycity` untuk open.mp, satu page di Android + iPhone, `cef.on` / `cef.emit` dua hala | page dari server keluar di telefon, butang dia sampai ke PAWN |
| C2 | semua 16 fungsi + 2 callback, event dalaman, banyak page, sambung semula | contoh asal samp-cef jalan tanpa ubah |
| C3 | page disimpan dalam telefon, page saiz PC muat, butang keluar, papan kekunci, semua skrin | `layout_check` 0 masalah, ujian telefon lemah |
| C4 | UI pertama (gambar demo dulu) + penyesuai FiveM | satu UI FiveM sumber terbuka jalan |
| C5 | page + video atas objek (Cinema) | Android + iPhone |
| C6 | PC | sekali dengan F6 |
Tab suis perlu gambar demo dulu (bahagian 2). Belum mula: tunggu dia kata mula.

## 10. Kajian dalam + fasa yang dipakai (2 Jan 2027)
Dibaca: **samp-cef asal** (ZOTTCE, f14fe4f, client + plugin + komponen open.mp), **omp-cef** (aurora-mp, 94f50e6), **samp-cef-android-port** (weikton17, 8c1467b), omp-cef-android, prestige-mobile-cef,
sampcef-crossplatform, plugin lama dia (`MALAYCITY_FULL/plugin/cefsrc`, `eeykal46.inc`), source open.mp. Tiada satu pun ada iPhone.

### Yang ditiru dari asal (kelakuan, bukan kod)
| Perkara | Asal buat macam ni | Fasa |
|---|---|---|
| `cef_create_browser(player, id, url, hidden, focused)` | id apa-apa nombor 32-bit; id yang sama = yang lama ditutup dulu | C1 |
| `cef_destroy_browser`, `cef_hide_browser` (sorok + senyap), `cef_load_url`, `cef_player_has_plugin` | semua pulangkan 1; page disorok terus jalan | C1 |
| `cef_focus_browser` | satu page sahaja dapat input; yang minta kemudian **beratur**, naik bila yang di depan lepas. Dilukis paling atas | C1 |
| `cef_emit_event(player, nama, CEFSTR / CEFINT / CEFFLOAT ...)` | sampai ke **semua** page pemain tu, jenis hujah kekal | C1 |
| `cef_subscribe(nama, callback)` | satu callback setiap nama, yang terakhir menang; `Callback(player, hujah[])`, hujah dipisah ruang: teks apa adanya, `true` = 1, nombor macam JS, lain = `CEF_NULL` | C1 |
| `OnCefInitialize(player, success)` | 1 bila app dia menjawab; 0 selepas 5 saat (sekali), dan masih boleh jadi 1 kalau dia lewat | C1 |
| `OnCefBrowserCreated(player, id, status)` | setiap kali page siap dimuat (juga selepas `cef_load_url`): kod HTTP, 0 = gagal | C1 |
| `cef_on_player_connect / disconnect` | dipanggil oleh include asal; kita terima, tiada kerja (plugin nampak sendiri) | C1 |
| JS `cef.on`, `off`, `emit`, `hide`, `set_focus`, `version` | ada sebelum skrip page yang pertama, juga dalam iframe | C1 |
| `cef_always_listen_keys`, `cef_toggle_dev_tools` | kekunci juga ke page yang tak difokus; dev tools: tetingkap Edge di PC, di telefon komputer yang disambung dengan kabel boleh membukanya | C2 |
| `game:hud:setComponentVisible`, `game:data:pollPlayerStats` -> `playerStats`, `game:hud:newVisibleState` | dijawab client sendiri, tak sampai ke server (15 bahagian HUD + kumpulan `interface`) | C2 |
| `cef_create_ext_browser`, `cef_append_to_object`, `cef_remove_from_object`, `cef_set_audio_settings` | tekstur yang namanya **mengandungi** teks tu diganti; `scale` x saiz tekstur; append boleh datang sebelum page wujud; bunyi penuh sampai jarak rujukan, hilang di jarak maksimum | C4 |
| Bunyi page: diam bila menu GTA terbuka atau tetingkap tak aktif, kuatnya ikut volume SFX GTA. iPhone: skrip tak boleh ubah kuat `<audio>`, jadi bunyi sampai 30 saat dimainkan dari salinan yang sudah dibaca (kedengaran selepas 0.06 - 0.14 saat, berulang tanpa jeda); yang lebih panjang dan video disambung ke Web Audio (0.8 - 1.3 saat lewat, sifat WebKit) | semak kedua 2 Jan 16:00, diukur dalam simulator 23:57 | C2 |
| Copy / paste dalam page, `<select>`, `alert` / `confirm`, tiada menu klik kanan | semak kedua | C2 |
| Page yang disorok: `document.hidden` = benar dan `visibilitychange` di tiga platform (Android `onPause()`, iPhone lewat `cef.js`), skripnya terus jalan | dijumpa 2 Jan, run emulator | C2 |
| Mikrofon dalam page (`enable-media-stream`; asal tak bertanya, kita **tanya pemain** sekali untuk setiap laman, kotak di tengah: rupa A, dipilih dia 2 Jan 18:55). Kamera ditolak. `https` sahaja | semak kedua | C2 |
| Cookie + `localStorage` kekal lepas game ditutup (`cef/user_data`) | semak kedua | C2 (uji) |
| Alamat fail dalam app: `index.html`, `cef/assets/index.html`, laluan penuh dalam `cef/assets`, `sampcef://assets/...` (laman selamat, `fetch` boleh); `..` dan `file://` ditolak | semak kedua | C3 |
| F7 + F8 tetap sampai ke SA-MP semasa page memegang papan kekunci (PC) | semak kedua | C1 |
| Nama lama dia (`CefCreateBrowser` ..., `OnCefEvent`, `OnCefPlatformDetected`) | plugin dan `malaycity.inc` mengenalnya: `.amx` lama, `eeykal46.inc` lama dan page dengan `eeykal46_cef_unified.js` jalan tanpa ubah. `eeykal46.inc` satu baris (bahagian 9) menunggu B1: skrip baju perlukan fungsi baju dalam fail yang sama | C2 |
| `CefAttachToObject`, `Cinema_*` | sekarang pulangkan 0 | C4 |

Nama native sama, jadi `.amx` yang sudah dikompil dengan `cef.inc` asal pun jalan. **Keputusan dia 2 Jan 15:55:** `server/include/cef.inc` = fail **asal** samp-cef, tak diubah; `malaycity.inc` yang
memanggilnya, dan semua sistem lain (cinema, clothes ...) ditulis dalam `malaycity.inc`. Skrip dia: `#include <malaycity>` sahaja.

**Tak boleh:** add-on client `cef/plugins/*.dll` (API C samp-cef, Windows sahaja; dokumen asal sendiri kata tak jalan lagi). **Beza yang disengajakan:** sijil `https` yang rosak ditolak (asal
terima semua), page yang tersorok atau gagal dimuat tak memegang input. **Cadangan tak wajib, lepas C6 (dia belum kata nak):** app masuk server orang lain yang guna plugin samp-cef asal: QUIC + TLS 1.3
di port server + 2 (`quinn`), mesej protobuf (`proto/packets.proto`), perlu pustaka QUIC C.

### Yang asal buat tak elok, kita elakkan
- Port UDP kedua (server + 2): hosting yang menutupnya = `OnCefInitialize` 0. Kita lewat sambungan SA-MP sendiri.
- Pemain dikenal ikut IP: dua orang satu WiFi boleh tertukar page. Kita tahu pemain yang tepat.
- Teks PAWN dianggap Rusia (Windows-1251). Kita: UTF-8 kalau sah, kalau tak `malaycity.code_page` dalam `config.json` (lalai 1252).
- Event yang dihantar sebelum page siap dimuat hilang. Kita simpan dan hantar bila siap.
- H.264 / AAC tiada dalam CEF rasmi; WebView Android, iPhone dan WebView2 ada.

### Cara setiap platform
| | Android | iPhone | PC |
|---|---|---|---|
| Page atas skrin | satu `WebView` setiap page | satu `WKWebView` setiap page | satu WebView2 setiap page, dalam pokok visual yang sama dengan mcui (masuk rakaman + F8) |
| `cef` sebelum skrip page | `addDocumentStartJavaScript` (androidx.webkit) | `WKUserScript` atDocumentStart | `AddScriptToExecuteOnDocumentCreated` |
| Kod HTTP | `onReceivedHttpError` | `decidePolicyFor navigationResponse` | `NavigationCompleted` |
| `http://` biasa | `usesCleartextTraffic` (belum ada) | `NSAllowsArbitraryLoadsInWebContent` (belum ada) | terus boleh |
| Page atas objek (C4) | `VirtualDisplay` + `Presentation` -> `SurfaceTexture` -> tekstur (cara rasmi Chromium; video pun masuk) | HTML: `takeSnapshot` beberapa kali sesaat. **Video jadi hitam dalam gambar tu** (pepijat WebKit 280824), jadi `<video>` dimainkan `AVPlayer` kita; YouTube atas objek belum ada jalan | gambar visual page (Windows.Graphics.Capture), macam mcui |
| Ingatan | semua WebView kongsi satu proses | satu proses setiap page, di luar had app; mati = dimuat semula | satu proses setiap laman |

### Rangkaian
Satu nombor RPC untuk semua sistem kita: **250**, kedua-dua arah: `u8 sistem` (0 teras, 1 cef, 2 cinema, 3 clothes, ...), `u8 mesej`, kemudian isi. **Server yang menyapa dulu**: client tak pernah menghantar
RPC 250 ke server yang tiada plugin. open.mp memberi RPC 0 - 253 kepada komponen lewat API rasmi (`getPerRPCInEventDispatcher`), tiada hook. Client PC SA-MP asal mengabaikan RPC yang tak dikenali.

### Plugin
Satu fail `malaycity.dll` / `malaycity.so` (32-bit, folder `components/`), **untuk open.mp sahaja**: `samp-server.exe` 0.3.7 perlukan alamat memori. Gamemode `.amx` SA-MP yang sama jalan di open.mp. Satu folder setiap sistem:
`server/plugin/core`, `cef`, kemudian `cinema`, `clothes`, `nametag` ... Suis dalam `config.json`: `"malaycity": {"cef": true}`.

### UI duduk di hosting (keputusan dia 2 Jan 2027 18:53)
Kata user, tepat: "ui apa semua tu aku nak guna dalam hosting, tapi aku nak project ni kemas dan lebih maju ,". Jadi:
- Semua page di hosting dia, satu folder setiap UI (`cef/login/`, `cef/baju/` ...), alamat hosting ditulis sekali di atas gamemode. Tukar UI = tukar fail di hosting sahaja. Contoh: `server/README.md`.
- Page dalam app (C3: `cef/assets`, `sampcef://assets/`) hanya supaya skrip orang lain yang memakainya jalan. Jangan pindahkan UI dia ke situ, dan jangan cadangkan lagi cara tanpa hosting.
- `cef` sudah ada dalam setiap page: tiada fail JS perlu dimuat.

### Fasa
Setiap fasa untuk Android, iPhone dan PC sekali (C6 lama = PC; PC sudah siap, jadi ia masuk setiap fasa).

| Fasa | Isi | Siap bila |
|---|---|---|
| **C1 asas** (siap 2 Jan 2027) | `server/` + `source/malaycity/`, plugin, `malaycity.inc`, RPC 250, page atas game, `cef.on` / `emit` dua hala, 10 fungsi + 2 callback + 6 JS | page dari server keluar; butangnya sampai ke PAWN; jawapan PAWN nampak di page; contoh asal `pwd-prompt` jalan tanpa ubah |
| **C2 sama macam asal** (siap 2 Jan 2027) | baki fungsi bukan objek, event HUD, bunyi ikut GTA, copy / paste + dropdown + alert, mikrofon dalam page, page banyak serentak, sambung semula, nama lama dia, server ujian satu klik | contoh asal + skrip orang luar + `mc_gamemode` (log masuk) + `mc_baju` jalan |
| **C3 telefon** | page saiz PC muat di semua skrin, papan kekunci, butang keluar (**tanya dia dulu**), page disimpan dalam telefon (`cef/assets`, laluan relatif), app ke belakang dan balik, telefon RAM rendah (juga: animasi mcui di belakang page yang memegang skrin dihentikan, kelas `still` yang sudah ada; emulator Android 11 tersekat 5 saat semasa menaip atas skrin pilih kelas) | `layout_check` semua saiz, telefon 2 GB |
| **C4 cinema** | 4 fungsi objek, video, bunyi ikut jarak, `Cinema_*` serentak untuk semua orang. **iPhone: `<video>` yang disambung ke Web Audio lari dari gambarnya** (0.8 saat lewat, kemudian jamnya berhenti sesaat; diukur 2 Jan, pepijat WebKit 221334, 204228): cari jalan lain untuk kuat bunyi video dahulu | TV dalam game di tiga platform |
| **C5 UI dia** | log masuk, HUD, inventori ... (gambar demo dulu), penyesuai page FiveM | dia pilih rupa, kemudian dibuat |
| **C6 ujian akhir** | keselamatan (had saiz + kadar, domain, page nakal), ramai pemain, main lama, panduan | CI penuh, kemudian dia uji |

Kemudian **baju, 3 fasa**: B1 pakai / tanggal + orang lain nampak (`AddPedClothes` ...), B2 model dia (`MC_BAJU_PENUH_v5.zip`, ID ped baru), B3 almari (page CEF) + simpan. Nametag dan animasi = M2.
