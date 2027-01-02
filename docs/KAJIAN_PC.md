# Kajian PC: cukup ke fasa? (30 Dis 2026 21:10)

Soalan dia, tepat: "aku nak test semua fasa dah siap baru aku test, nak kena lagi ka fasa atau dah cukup fasa tu? cuba kaji lebih dalam lagi".

**Jawapan: belum cukup. 5 fasa jadi 7.** Senarai lama (P1-P5) tiada tempat untuk dua benda besar: **rupa PC** (radar, HUD, saiz chat, tetapan grafik) dan
**ujian akhir** (312 item SA-MP dalam `SENARAI_SAMP.md` lajur PC masih `belum`). **Dipersetujui 21:36 ("sambung").**

**Keputusan dia (ayat yang sama):** PC diuji oleh dia **sekali sahaja, lepas semua fasa siap** (macam S0-S20 di telefon). Jangan tawar pautan atau ujian PC di tengah
jalan. "sambung" = terus fasa PC seterusnya. Setiap fasa dibuktikan di Windows sebenar dalam CI (`tools/pc/drive.py`, workflow "PC screens").

## 1. Senarai fasa (v2)

| Fasa | Isi | Keadaan |
|---|---|---|
| P1 | `malaycity.exe` buka GTA | kod siap 30 Dis, 0 gagal di Windows 11 (CI) |
| P2 | **Kawalan macam GTA PC**: (a) jalan kaki + senjata, (b) kenderaan + kapal terbang, (c) pengawal Xbox / PS; butang sentuh hilang | kod siap 31 Dis, 0 gagal di Windows 11 (CI) |
| P3 | **Launcher + semua UI dalam game** (WebView2): muat turun, tetapan, status server, loading, pilih kelas, chat, dialog, notifikasi | kod siap 31 Dis, semua semakan UI lulus di Windows 11 (CI) |
| P4 | **SA-MP cara PC**: T, TAB, F1-F10, tetikus dalam dialog / TextDraw / edit objek, kekunci ditahan, voice B, ALT+TAB | kod siap 31 Dis, F1, F5 dan tab Voice launcher pun |
| P5 | **Rupa PC + tetapan (baru)**: HUD, resolusi, tetingkap, FPS, kelicinan tepi, tukar kekunci. Radar **kekal atas kiri** (dia pilih A, 31 Dis 09:50) | kod siap 31 Dis |
| P6 | **Semua PC** (dulu P5): 32 + 64-bit, PC lemah, pemasang, kemas kini sendiri, laporan crash | kod siap 1 Jan 2027 (pemasang: rupa 1 SATU KAD) |
| P7 | **Ujian akhir (baru)**: semua S0-S20 dijalankan di Windows + main lama + dua client; kemudian satu panduan untuk dia, dia uji sekali | **siap 2 Jan 2027** di Windows CI (bahagian 5). Dia belum uji |

Bukan sebahagian: CEF (C1-C6), baju (M3), voice MALAYCITY (M4c, M4d). Sama macam telefon: SA-MP asli dulu. Lepas P3, C6 (CEF di PC) jadi ringan sebab enjin halaman yang sama.

**Pilihan dia yang perlu, dikumpul supaya tak tersangkut banyak kali:**
- Mula P3: satu set gambar demo sekali jalan. **Dah dipilih 31 Dis:** susun atur 1 KLASIK SA-MP + launcher PC dengan tab GRAPHICS + CONTROLS (09:15), radar A = atas kiri macam Android,
  chat di sebelah kanannya (09:50 "A"). Gambar: `tools/demo/demo_pc.py`. Terus sampai P6.
- P6: rupa pemasang = **1 SATU KAD** (1 Jan 00:33, "aku nak yang ni"). Sijil: **tak beli dulu** (cadangan bahagian 4, dia setuju 1 Jan 01:16 "sambung").

## 2. Senarai semak: client SA-MP 0.3.7 PC asal lawan app kita

Rujukan tingkah laku asal: `sa-engine/samp-rs` (`ui-rendering.md`, `ui-chat-audio.md`) + source open.mp. "Ada" = sama untuk semua platform dan sudah dibina di PC.

| Item | PC asal | Kita sekarang | Fasa |
|---|---|---|---|
| Bidik | tahan klik kanan, klik kiri tembak | sama (P2) | siap |
| Lari / lompat / naik kereta | SPACE / SHIFT / F atau Enter | sama (P2) | siap |
| Jalan perlahan | ALT | sama (P2) | siap |
| Butang + teks sentuh di skrin | tiada | tiada (P2). Cerita GTA tanpa server: petunjuk kekunci GTA sendiri kekal | siap |
| Motor angkat tayar, condong badan | anak panah / numpad | anak panah (P2) | siap |
| Drive-by, Q / E pandang, H hon, 2 nitro / misi | kekunci | sama (P2) | siap |
| Kapal terbang, helikopter | papan kekunci + tetikus | sama (P2); suis "terbang dengan tetikus" = P5 | siap |
| Hidraulik, turret, forklift | numpad | sama (P2) | siap |
| Kekunci dihantar ke server | selagi ditekan | sama di PC dan gamepad (P2, `pad_keys_gta.cpp`); telefon kekal denyut 150 ms dari butang | siap |
| Pengawal | ada | susunan GTA mudah alih + Y N H G 2 pada anak panah dan R3 (P2); diuji dengan pengawal palsu sahaja | siap |
| Launcher, tetapan, status server | `samp.exe` | launcher sendiri, halaman yang sama dengan telefon (P3) | siap |
| Loading, pilih kelas, chat, dialog, TAB, menu, notifikasi | ada | halaman yang sama dengan telefon, susun atur PC (P3) | siap |
| T buka chat; ESC tutup (tak buka menu jeda) | ada | sama (P3) | siap |
| ` dan F6 buka chat, F6 tutup; teks yang belum dihantar kekal dalam kotak | ada | sama (P4) | siap |
| Sejarah chat atas / bawah, PageUp / PageDown (kotak tertutup pun), CTRL+C / V | ada | sama (P3, P4) | siap |
| TAB senarai pemain: tetikus milik senarai, pemain masih boleh berjalan; klik nama = `OnPlayerClickPlayer` | ada (klik dua kali) | sama, klik dua kali; chat, kill feed dan HUD hilang di belakangnya (P4). Telefon: ketik sekali | siap |
| F4 pilih kelas, F7 mod chat, F8 gambar, F9 kill feed, F10 sorok semua | ada | sama (P4, `source/samp/core/hotkeys.cpp`, `platform/pc/cpp/mc_pc_picture.cpp`) | siap |
| F1 bantuan | ada | sama, kotak dialog kita (P4, dia terima 31 Dis 16:28) | siap |
| F5 statistik (ditahan) | ada, teks | graf 60 saat + angka, di kiri (pilihan dia 31 Dis 18:20) | siap |
| Pilih kelas: kiri / kanan + SHIFT; G penumpang | ada | sama (P4; G siap P2) | siap |
| Klik kanan di peta menu jeda = `OnPlayerClickMap` | ada | sama (P4); klik kiri tanpa menyeret pun boleh, seret = gerakkan peta | siap |
| Menu server dengan anak panah / SPACE / ENTER | ada | sama, gamepad juga di semua platform (P4). Tetikus: bila server membekukan pemain; selain tu tetikus kekal kamera | siap |
| Edit objek dengan tetikus, SPACE pusing kamera | ada | sama (P4) | siap |
| Kunci tetikus ikut keadaan (chat, dialog = papan kekunci dipotong; TAB = tetikus sahaja) | ada | sama untuk semua, termasuk TextDraw, pilih objek dan editor (P3, P4) | siap |
| Hilang fokus: tutup chat + TAB, lepaskan semua kekunci | ada | sama (P4) | siap |
| Tutup tetingkap beritahu server | ada | sama: X dan ALT+F4 = "left the server" terus (P4) | siap |
| Voice: tahan B / Z (kekunci apa pun yang skrip daftar) | SampVoice PC | sama (P4) | siap |
| Voice: pilih mikrofon, volume, ujian mikrofon | SampVoice PC: F11 dalam game | dalam launcher, tab Voice (kehendak dia 31 Dis 16:28, susunan A 18:20) | siap |
| Pautan `samp://`, sambung lewat baris arahan | ada | sama; pautan didaftar oleh pemasang kalau tiada program lain memegangnya (P6) | siap |
| Radar | kiri bawah | kiri atas macam telefon, **pilihan dia** (31 Dis 09:50); chat di sebelah kanannya | siap |
| Saiz chat, `/pagesize`, `/fontsize` | ikut skrin PC | 10 baris; halaman setinggi 760 titik pada setiap resolusi, jadi teks sama besar pada 720p sampai 4K (P3) | siap |
| Resolusi, tetingkap | ada | tab GRAPHICS launcher (P3); saiz lebih besar daripada monitor dikecilkan sendiri | siap |
| ALT+ENTER, tetingkap boleh ditarik | ada | sama (P5) | siap |
| Had FPS | 20-90 | 20-120, fizik GTA diukur pada setiap kelajuan (P5, `KAJIAN_BUG.md` D) | siap |
| Tepi licin (AA), jarak pandang, skrin lebar | ada | sama: 2x / 4x, 21:9 dan 32:9 (P5) | siap |
| Tukar kekunci | menu GTA | tab Controls launcher: 15 kekunci, SA-MP dan voice ikut (P5) | siap |
| Pemasang, kemas kini exe, baiki fail | manual | sendiri (P6) | siap |
| Peranti bunyi ditukar masa main, peranti grafik hilang | ada | sama (P6) | siap |
| `GetPlayerTargetPlayer` / `GetPlayerTargetActor` dengan tetikus | orang di bawah penyasar | sama (P7; sebelum tu hanya sasaran kunci gamepad / telefon dilaporkan) | siap |
| `~k~~PED_FIREWEAPON~` dalam teks server | nama kekunci pemain | sama, kekunci yang ditukar pun (P7); telefon dan gamepad: `(FIRE)` | siap |
| Fon `SetObjectMaterialText` (Webdings, Impact ...) | fon Windows | sama (P7) | siap |
| Senarai dalam dialog: klik = tanda, klik dua kali = butang kiri | ada | sama (P7; sebelum tu satu klik pada baris yang sudah ditanda terus memilihnya) | siap |

## P5 dalam source (31 Dis 2026)

| Perkara | Tempat |
|---|---|
| Tukar kekunci (tab Controls) | `platform/pc/cpp/key_bindings.cpp`: satu pilih atur pada kekunci yang masuk, jadi GTA, SA-MP, menu server dan voice semuanya ikut. Dua tindakan tak boleh berkongsi: ia bertukar tempat |
| Tetapan launcher <-> menu jeda GTA | `source/controls/pc_options.cpp` |
| Stereng dan terbang dengan tetikus | `source/controls/pc_controls.cpp` |
| Anti-Aliasing, saiz tetingkap, monitor lebar | `source/graphics` |
| Tetingkap: tarik, ALT+ENTER, simpan | `platform/pc/cpp/SDL_pc.cpp` |
| 120 FPS | pintu #186 - #200 untuk semua platform; ukuran: `docs/KAJIAN_BUG.md` D. 144 belum: jam GTA membuang pecahan ms (14% lambat), perlu simpan baki dahulu |

Nota asal sebelum dibina:

- **Resolusi / tetingkap ditarik:** dunia dilukis dalam gambar dalaman (`emu_SetAltRenderTarget` dalam `Idle`, dibuat semula sendiri bila saiznya berubah), HUD terus ke tetingkap. Kamera pula ikut `rsCAMERASIZE` (`osw.cpp`), sekali di permulaan:
  hantar semula bila `windowSize` berubah, dan susun semula widget (`CTouchInterface::m_WidgetPosition` ikut nisbah skrin).
- **Tepi licin (AA):** gambar dalaman tu tempatnya (`GL_EXT_multisampled_render_to_texture` ANGLE); pasca-kesan membaca gambar yang sama.
- **FPS lebih 90:** `CTimer::UpdateVariables` membuang pecahan ms setiap frame (`(uint32)millisecondsElapsed`): jam game lambat 4% pada 60 dan 120 FPS, 1% pada 90, **14% pada 144**. Jadi 120 selamat macam 60; 144 perlu simpan baki. Fizik: ujian
  baru yang mengukur jalan, lompat, kereta, motor, heli, renang pada 30 / 60 / 90 / 120, dan `KAJIAN_BUG.md` D (enjin terbakar habis 2 kali cepat pada 60 FPS, semua platform).
- **Tukar kekunci:** jadual dalam `source/controls/pc_pad.cpp` + `pc_keys.cpp`, kekunci SA-MP dalam `mc_pc_ui.cpp` (`samp_key`) dan `pc.js` (`FKEYS`).

## P6 dalam source (31 Dis 2026)

| Perkara | Apa jadi pada pemain | Tempat | Dibuktikan |
|---|---|---|---|
| 64-bit + 32-bit | dua folder app dari source yang sama; pemasang / kemas kini mengambil yang betul | `platform/pc/cmake/windows-{x64,x86}.cmake`, `units.py`, pintu #201 #202 | semua ujian "PC" + "PC UI layer" pada dua-dua saiz; game penuh 64-bit: "PC screens" `cpu=x64` |
| Fon kepala / pembesar suara dicucuk kemudian, dicabut | bunyi keluar sendiri di peranti baru; tanpa peranti game terus jalan dalam senyap. Dulu: senyap sampai app ditutup (R25, **telefon pun**) | `platform/shared/openal/alc_sdl.c` | `tools/audio_out_check/sound_device_check.cpp` (juga dengan ThreadSanitizer); kad bunyi sebenar: PC dia |
| Pemacu grafik dimulakan semula (tersekat, dikemas kini) | server diberitahu, program dibuka semula: launcher "Game Closed ... Press PLAY to continue." | `SDL_pc.cpp` `McGraphicsLost`, `pc_main.cpp` `--graphics-lost` | `tools/pc/gpu_check` (d3d11.dll ujian) + `launcher_check.py` + `drive.py` bahagian `gpu` |
| Kad grafik lama (DirectX 10) | sama, tanpa perbezaan rupa | ANGLE | "PC UI layer" "an old graphics card" (`MC_TEST_LEVEL=10.0`) |
| PC tanpa pemacu grafik (Windows melukis dengan CPU) | tepi panel dalam game tak bergerak dan tiada kabur, supaya CPU untuk game | `mc_pc_ui.cpp` `NoGpu`, `pc.css` `html.still` | ukuran di bawah |
| Komputer riba dua GPU | yang kuat dipakai | dua nama yang dieksport `SDL_pc.cpp` | jadual eksport exe; kesannya: PC dia |
| Kemas kini app sendiri | kotak "New Version" launcher, hanya fail berbeza dimuat turun, exe ditukar semasa jalan, gagal = kembali macam asal | `launcher/app_update.cpp`, `file_fetch.cpp`, `hosting.py` | `update_check.py`, `launcher_check.py` `app_update` di Windows sebenar |
| Pautan `samp://host:port` | launcher dibuka, PLAY masuk ke server tu, alamat yang disimpan tak berubah | `pc_main.cpp` `link_address`, `Launcher::join` | `launcher_check.py` `server_link`. Didaftar kepada Windows oleh pemasang |
| Pemasang + WebView2 | satu `MALAYCITY_Setup.exe` kecil untuk semua PC, tanpa admin; mengambil app 64 / 32-bit yang terbaru dari `pc_app/`, memasang WebView2 bila tiada, buang lewat Settings > Apps | `platform/pc/setup` (README bahagian "Pemasang") | `setup_check.py`, `setup_look.py` di Windows sebenar |

Panel terbuka di mesin tanpa GPU ("PC UI layer", halaman sahaja): tepi bergerak = 25 - 35 gambar halaman sesaat, 0.7 ms CPU setiap frame; diam = 0 gambar, 0.2 ms. Dalam game sebenar: 15 FPS dengan
senarai pemain terbuka, 14 tanpanya (P3: 30 jadi 12).

**Game penuh 64-bit** ("PC screens" 52995313502, Windows 11): 233 lulus, 20 gagal, semuanya silap ujian; butiran dalam `docs/SAMBUNG.md`.

## 3. Risiko terbesar: UI di atas game (P3), jadi dibuktikan dulu

Dua cara dengan WebView2:
1. Halaman sebagai lapisan depan tetingkap. Mudah, tapi pelayar melukis dalam proses lain: rakaman jenis "Game Capture" (OBS) dan gambar F8 dijangka tak dapat UI. Pembangun lain melaporkan
   masalah rakaman dan overlay dengan game WebView2 (forum OBS #183764, isu OBS #13359, blog Construct "Trying to show the Steam overlay").
2. Halaman dibaca jadi tekstur dan **dilukis dalam gambar game sendiri** (`CreateCoreWebView2CompositionController` + `Windows.Graphics.Capture`, contoh lengkap: gist pabloko
   `5b5bfb71ac52d20dfad714c666a0c428`). Rakaman, F8 dan skrin penuh dapat semuanya, dan cara yang sama boleh jadi TV dalam game (CEF C4). Yang dilaporkan sukar: fokus papan kekunci selepas klik
   tetikus dihantar (WebView2Feedback #547), kadar gambar ikut vsync, saiz berubah kena bina semula.

Cadangan: cara 2, cara 1 sebagai sandaran. Langkah pertama P3 = contoh kecil di Windows CI (halaman lut atas game bergerak, klik tembus, menaip) sebelum apa-apa dibina di atasnya.

**Hasil, 31 Dis 2026: cara 2 jalan, dan kedua-dua cara dipakai.** `platform/pc/webview` (`WebLayer` + `WebPicture`), diuji dengan `tools/pc/ui_proof` + `ui_check.py` di Windows Server 2022 (inti
Windows 10, WebView2 131) dan 2025 (inti Windows 11, WebView2 158): run "PC UI layer" 52871725726, 0 gagal di dua-dua.

| Yang dirisaukan | Hasil |
|---|---|
| Halaman lut dalam gambar game | warna tepat pada setiap titik yang disemak (kosong = game, separuh hitam, merah), dibaca balik dari GPU dan dari skrin. Jadi OBS "Game Capture" dan F8 patut nampak UI; OBS sendiri belum dicuba |
| Klik | tempat kosong = game sahaja; butang = halaman sahaja; roda tetikus menatal senarai halaman |
| Fokus papan kekunci (#547) | klik biasa pada butang halaman memang mencurinya. Diselesaikan: halaman hanya memegang papan kekunci bila panel terbuka (`setModal` / `showIme`), selain tu terus dipulangkan. Menaip dua kali, tiada huruf bocor ke game, ENTER = balik ke game |
| Saiz tetingkap berubah | tangkapan Windows kekal pada saiz asal, jadi item + sesi baru dibuat setiap kali saiz bertukar |
| Game sibuk memuat (thread tetingkap + lukisan berhenti 4 saat) | halaman terus bergerak: Windows menindannya atas tetingkap (cara 1, `on_top`). Untuk loading screen |
| Laju | 0.2 - 0.6 ms CPU setiap frame di mesin tanpa GPU, FPS sama dengan dan tanpa UI (62 / 62). Dari skrip sampai nampak dalam gambar: purata 53 - 61 ms, paling lama 96 ms |
| Proses Edge mati | halaman dibuka semula sendiri dalam 1 - 4 saat |
| ALT+F4 semasa menaip | menutup game (kekunci tu sampai ke Edge, kita hantar ke tetingkap) |
| PC tanpa WebView2 | jawapan jelas, game terus melukis. Pemasang (P6) mesti memasangnya |
| Halaman telefon (`source/ui/mcui`) | dibuka tanpa diubah, `ready` sampai, klik SPAWN sampai |

**Dalam game sebenar, 31 Dis 2026** (dari launcher sampai `/q`, Windows 11, data penuh, server open.mp; run "PC screens" 52895282761 dan 52892224622):

| Perkara | Hasil |
|---|---|
| Launcher | tetingkap keluar dalam 0.2 saat, halaman 0.7 - 1.6 saat; muat turun, tetapan, seret, tanpa internet, tanpa WebView2 semuanya betul dengan tetikus dan papan kekunci sebenar |
| PLAY sampai halaman dalam game siap | 0.1 - 0.4 saat. Kali pertama selepas Windows dibuka: 7 - 15 saat (Windows memuat ~250 MB Edge), tapi masa tu launcher yang menanggungnya, bukan game |
| Skrin loading | bergerak setiap kali disemak walaupun GTA menyekat thread tetingkap 4 saat |
| Menaip sejurus selepas T | kotak chat ada dalam proses lain, jadi ia lewat beberapa frame. **Dijumpa:** huruf pertama sampai kepada game ("/s10" = pemain naik kereta; "n" = KEY_NO kepada server). Sekarang huruf, ENTER, BACKSPACE dan ESC dalam masa tu disimpan dan diberi kepada kotak. Diuji pada 100 dan 8 frame sesaat (`tools/pc/ui_proof/keys_proof`) |
| W ditahan semasa ENTER | terus berjalan. ENTER / ESC / TAB yang masih ditekan bila panel tertutup tak jadi kekunci game |
| FPS | sama dengan dan tanpa UI (26 - 33 di mesin tanpa GPU). Panel terbuka: tepinya bergerak 60 kali sesaat, 30 jadi 12 di mesin tanpa GPU; dengan GPU sebenar belum diukur (P6, PC lemah). Tepi berhenti bila Windows / telefon ditetapkan "kurang gerakan" |
| Seluruh skrin 1920 x 1080, pergi tetingkap lain, balik | betul |

Belum dicuba: GPU sebenar, PC dengan dua GPU, skrin 120 / 144 Hz, HDR, papan kekunci IME, skala Windows 125% / 150%.

## 4. Fakta yang disemak 30 Dis

- **64-bit Windows rupanya dekat.** Seluruh source (1,098 fail) dicuba dengan pengkompil x86_64: **3 fail sahaja** kena dibetulkan: `AEStreamingChannel.cpp` (6 tempat, `unsigned long` 32-bit di
  Windows), `longjmp` dalam `rtpng_compat.h`, dan `mc_pc_crash.c` (nama daftar CPU 32-bit). Penunjuk 64-bit memang dah jalan di Android arm64 dan iPhone. **31 Dis: siap dan jalan (P6 di atas).** Sebab nak: 32-bit
  ada had memori 4 GB (exe kita dah guna had tu), jadi DFF berat / grafik HD / memori model ikut RAM perlukan 64-bit. Jadi P6 = dua exe, launcher pilih sendiri, macam APK 32 + 64-bit.
- **GPU lama:** ANGLE kita guna Direct3D 11, kad grafik DirectX 10 ke atas. `ANGLE_DEFAULT_PLATFORM=d3d9` tak dilayan oleh binaan Electron ni; kalau perlu Direct3D 9, exe mesti minta sendiri. Tahap 10
  diuji di CI (P6).
- **WebView2:** sebahagian Windows 11; Microsoft dah pasang di kebanyakan Windows 10, sebilangan kecil tiada, jadi pemasang kita mesti pasang bila tiada (Microsoft Learn: "Distribute your app and the WebView2 Runtime").
  Windows 7 / 8.1 tak disokong.
- **Amaran "Windows protected your PC":** exe tanpa tandatangan kena amaran SmartScreen. Dengan sijil apa pun (EV termasuk, sejak 2024) amaran masih keluar di awal sampai fail tu dikenali (Microsoft Learn: "Code
  signing options"). Disemak semula 1 Jan 2027 selepas dia tanya "ada ka sijil free atau ada yang murah":
  - **Percuma, SignPath Foundation:** lesen OSI, tiada kod proprietari langsung, mesti dah dikeluarkan, dibina di CI dari repo, diluluskan ikut budi bicara mereka; nama yang keluar "SignPath Foundation". App kita ada kod
    GTA yang dibina semula dan fail APK GTA: dijangka ditolak. (signpath.org/terms)
  - **Murah, Certum Open Source Code Signing in the Cloud:** dari EUR 49 setahun (~RM 220), individu, dengan pengenalan diri + bil utiliti atas nama sendiri. Projek mesti awam dan **bukan komersial** (dijual / dikomersialkan =
    sijil dibatalkan), dan nama penuhnya keluar sebagai penerbit ("Open Source Developer, ...").
  - Certum biasa EUR 209 setahun (cloud), individu atau syarikat, tanpa syarat projek. Azure Artifact Signing USD 9.99 sebulan: individu di AS + Kanada sahaja, **bukan Malaysia**. Microsoft Store menandatangani MSIX percuma, tapi
    client GTA di kedai tu tak realistik.
  - Cadangan: **jangan beli dulu.** Pemasang kita sengaja tak bertukar antara versi, jadi Windows boleh mengenali fail tu sendiri. Kalau Defender tersilap menandanya: hantar percuma ke microsoft.com/wdsi/filesubmission.
- **Windows 10:** GitHub tiada mesin Windows 10; paling hampir `windows-2022`. "PC screens" dijalankan di situ juga masa P6.
- Client PC dengan source terbuka mudah diubah orang (cheat). Perlindungan sebenar = semakan di server (`server/`), bukan fasa app.

## 5. P7: siapa uji apa

Aku (CI, Windows 11 + `windows-2022`): S0-S20 dengan skrip PAWN yang sama macam telefon (`mc_test.pwn`, ditaip lewat chat), dua client serentak di server ujian (sync, voice, `OnPlayerClickPlayer`), main lama
(memori, game beku), semua saiz tetingkap (`layout_check` + saiz PC), pasang / kemas kini / buang. Kod SA-MP dikongsi, jadi pepijat yang dijumpa dibaiki untuk Android dan iPhone sekali.

Dia (PC sebenar, sekali): bunyi, FPS dengan GPU sebenar, Windows 10 kalau ada, rasa tetikus, voice dengan mikrofon, server awam. Panduan satu fail, langkah demi langkah.

**Hasil (1 + 2 Jan 2027):** semua bahagian "Aku" dijalankan dan lulus: `source/samp/test/PC_PANDUAN.md` "Yang dah dibuktikan tanpa dia" (run, bilangan, apa yang gagal dan dibaiki). Bug yang dijumpa dan
dibaiki untuk semua platform: `docs/SAMP_TERTINGGAL.md` J78 - J88. Ujiannya: `tools/pc/final.py` + `phases.py`; satu bahagian sahaja: `gh workflow run pc_screens.yml -f run=<run PC> -f parts=phases -f phases="s8e s9b" -f skip=...`.

Dua client di satu PC: boleh (bahagian `two` membukanya dengan `--name` lain), tetapi launcher tiada suis untuknya; belum ditanya sama ada dia nak.
