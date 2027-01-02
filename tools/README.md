# tools

Skrip build, semak data, salin upstream.

- `ci/`: skrip GitHub Actions (semak token GL, ringkasan ralat compile/link).
- `compile_check/`: uji compile unit GTA di Linux.
- `demo/demo_launcher.py`: demo gambar (+ video) launcher HTML pada saiz skrin iPhone 13 Pro landskap, untuk ditunjuk
  kepada user sebelum tulis kod UI (Playwright + Chrome). Contoh:
  `python3 -I tools/demo/demo_launcher.py <salinan folder assets/launcher> /tmp/demo --video`
- `demo/demo_chat.html` + `demo_chat.py`: demo log chat S4 gaya A/B/C (`?v=A|B|C`, `&k=1` menaip, `&chat=0` tanpa
  log, `&tags=0` tanpa nametag/gelembung). `demo/check_chat.py`: mcui sebenar (mesej `cmsg`) atas demo `&chat=0`,
  banding kawasan log chat dengan demo A; juga cap masa, saiz tulisan, bilangan baris (S20) dan panel kekunci di bawah log.
- `demo/demo_settings.py`: demo S20 tempat tetapan SA-MP (user pilih tab launcher). `demo/check_launcher.py`: tab SA-MP launcher sebenar
  (`platform/shared/launcher/samp_settings.js`) dengan jambatan palsu: alamat betul / salah, had FPS ikut skrin, app lama tanpa SA-MP.
- `nametag_check/`: kod teras nametag + gelembung chat (`nametags.cpp`) dilukis atas latar demo, banding dengan demo
  Chrome: `check.py` (nametag B, `demo_nametag.html`), `check_bubble.py` (gelembung + nametag, `demo_chat.html`).
- `net_test/`: client SA-MP tanpa GTA untuk CI (`samp_test`, game palsu `fake_game.cpp`). `phase/<fasa>.client` +
  `.server` = skrip bot + semakan setiap fasa S3-S20 (`.walker` = bot kedua MC_Walker kalau fasa perlu dua pemain),
  `phase_test.sh <fasa> [<fasa> ...]` = uji satu fasa atau beberapa dalam satu sesi (CI: Actions > SA-MP test > Run workflow >
  phase, ~4 minit), `connect_test.sh` = S1 + S2 (gmx, pilih kelas), `check_server_log.sh` = semak log server. Ujian penuh CI = lima
  kumpulan serentak, ~12 minit. `fake_sound.cpp` = bunyi palsu S17.
  `build.sh` = bina `samp_test` (ke `build/`), `offline_checks.sh` = semua ujian tanpa server (~90 saat). CI + mesin sendiri guna skrip yang sama;
  job `arm64` + `armv7` jalankan dua-dua untuk CPU telefon (mesin ARM sebenar / emulator).
- `objedit_check/check.py`: matematik paksi editor objek S13 (matriks GTA) + gizmo sebenar (`source/samp/core/gizmo.cpp`)
  dilukis atas dunia demo gaya A, jarak setiap pemegang dari demo. `objedit_check/rpc_check.cpp`: editor dipacu RPC buatan
  sendiri + jari palsu tanpa server (kes tepi). `demo/check_objedit.py`: bar + nilai mcui `#oe` lawan demo + tingkah laku
  butang.
- `marker_check/marker_check.cpp`: pickup, checkpoint, ikon peta S14 dipacu RPC buatan sendiri tanpa server (lebih 620
  pickup, radar GTA penuh, id / jenis / kedudukan salah, paket pendek). `net_test/offline_rpc.h` = asas ujian luar talian
  (RakClient palsu, dikongsi dengan `rpc_check.cpp`).
- `audit_check/audit_check.cpp`: perkara kecil dari semakan S0-S14 (baris chat, nametag bot, gelembung, huruf cp1252, objek
  dilekat tanpa ikut putaran, bahan model 0 / -1, teks bahan, HUD mabuk) tanpa server.
- `label_check/label_check.cpp`: zon geng, label 3D + sempadan dunia S15 tanpa server (pemotongan zon pada radar yang
  berpusing lawan kiraan baris demi baris, lekatan pemain / kenderaan, garis pandang, baris + kod warna teks, tolakan
  sempadan, paket salah).
- `spectate_check/spectate_check.cpp`: kamera + spectate S16 tanpa server: setiap turutan RPC yang server boleh hantar, frame
  demi frame dengan jam palsu, dan paket / RPC yang dibalas (212, 203, 207, 52, 53, 128, 154, 168). Atas game + sambungan
  palsu `fuzz_check.cpp` lewat `fuzz_check/scenario.h`; cara yang sama boleh dipakai untuk fasa lain.
- `actor_check/actor_check.cpp`: aktor + menu server S18 dengan cara yang sama: setiap RPC 171 sampai 178 dan 76 sampai 78, id /
  nombor / paket rosak, kolam ped penuh, 1000 aktor, JSON tepat ke mcui, jawapan 132 / 140 / 177, sasaran dalam 204 + 168.
  `demo/check_menu.py`: panel menu mcui `#mn` lawan demo gaya B (`demo_menu.html`) + ketik, tatal, warna, kawasan sentuh,
  panel lain di atasnya, telefon kecil + tablet. Game palsu: `net_test/fake_actor.cpp`.
- `client_check/client_check.cpp`: ikon AFK (masa tepat), arahan client, teks `/dl` + `/ctd` dan chatlog.txt S19; fail `sa-mp.cfg`, rentak frame
  dan `/f4` S20, dengan jam + sambungan palsu ujian fuzz.
- `stream_check/stream_check.cpp`: bunyi S17 tanpa server SA-MP: audio stream dengan server radio kecil dalam ujian tu
  sendiri (MP3 / Ogg / WAV, tajuk ICY, chunked, 302, senarai main, putus + sambung semula, server lambat / rosak), RPC 16, 33,
  112. Nada yang sampai ke peranti bunyi palsu (`net_test/fake_sound.cpp`) diukur. `data/` = nada dijana sendiri
  (`make_data.sh`). `net_test/radio_server.py`: server radio yang sama untuk urutan `/s17` (baris `%radio` dalam fail fasa).
  `stream_check/tls_server.py` = pintu https (OpenSSL) di depan server tu, dengan sijil betul, luput, salah nama, tak dikenali ...
- `audio_out_check/run.sh <folder>`: keluaran audio stream (`game_mobile/audio_out.cpp`) atas OpenAL Soft game **sebenar** yang
  campur bunyi ke memori: nada, kuat, kiri / kanan, sambungan penimbal, giliran penuh / kering, HRTF. CI: "GTA code".
  `sound_device_check.cpp` (skrip yang sama): `alc_sdl.c` dengan SDL palsu: tiada peranti, dicucuk kemudian, dicabut, masa bunyi tetap betul.
- `png_check/run.sh <folder>`: pembaca gambar PNG GTA (`rtpng.cpp`, pintu #201) lawan libpng sebenar; gambar yang sama dengan menu bahasa Russia.
- `gta_harness/run.sh <folder> [ujian]`: kod GTA **sebenar** (semua unit source, pintu `source/doors` ditampal) + jambatan sebenar
  `source/samp/game_mobile` dijalankan di Linux tanpa telefon dan tanpa fail data. Ped, kereta, dinding dibina oleh ujian. Kali
  pertama ~90 saat, lepas tu ~20 saat. `camera_check.cpp`: kamera + spectate S16 (ikut pemain berlari, tetap, sisi, kereta,
  dinding, kamera terbang, butang, sasaran kamera). `sound_check.cpp`: bunyi skrip, lagu GTA, radio kenderaan semasa audio
  stream, ayat radio polis, angin, nama kedai (S17). `actor_check.cpp`: aktor S18 dalam `CWorld::Process` sebenar (berdiri,
  pusing, animasi, ditembak, mati, ditolak, lantai yang lambat muncul, kolam 240 ped penuh). Fungsi yang perlukan data:
  `skip.txt` (`<ujian>.real` = baris yang ujian tu guna yang sebenar). CI: workflow "GTA code". Ujian baru = satu fail `.cpp`
  dalam folder ni.
  `pc_controls_check.cpp`: kawalan PC (ujian bernama `pc_*` dibina dengan `MC_PC_CONTROLS` dalam folder `<folder>_pc`): kekunci, tetikus dan gamepad palsu SDL
  lewat `os_input.inl` + `os_mouse.inl`, `CPad` + pintu sebenar, sampai ped, kamera, kenderaan dan kekunci dalam sync. `frame_rates`: perkara yang sama pada
  30 / 60 / 90 / 120 FPS; `GTA_DATA=<folder dengan handling.cfg>` guna angka kendalian sebenar (`real_data.h`; fail data tak masuk repo).
  `entity_check.cpp`: dua crash + skrin hitam uji telefon 1 (model keretapi kekal, objek tulang tak dipadam semasa melukis, skrin tak
  kekal gelap). `touch_check.cpp`: butang sentuh GTA tak masuk takuk pada 11 telefon.
  24 Dis 2026, pemain lain diukur (jarak ped / kenderaan di skrin kita dari tempat dia yang sebenar, paket buatan): `radar_check.cpp` warna + saiz
  titik; `remote_check.cpp` jalan, lari, lompat, jatuh, berenang, paket hilang; `enter_check.cpp` naik / turun kenderaan, dipotong pada 16 saat yang
  berbeza; `vehicle_check.cpp` rampa, asap, roda, lampu suluh, bot, basikal, pesawat, kereta, treler; `surf_check.cpp` berdiri atas objek dan kereta yang
  bergerak. Dunia dikongsi: `people.h` (ped), `vehicles.h` (kenderaan). `MC_LOG=1` tunjuk log `[SAMP]`.
  `crash_check.cpp`: setiap crash yang pemain laporkan di luar, diulang dalam proses sendiri (`docs/KAJIAN_BUG.md`; `crash_check <nama>` = tempat crash).
  `monkey_check.cpp`: 60 permainan rawak (52 jenis kejadian server + 21 untuk pemain sendiri), benda yang dipadam diisi sampah, kolam GTA mesti kosong semula bila
  semua orang pergi. `monkey_check <benih> <frame>` = satu permainan dengan 48 kejadian terakhir; `<pusingan>` = ukur kebocoran main lama.
  Selepas setiap permainan semua orang mesti boleh berdiri, memandu kereta baru dan turun semula macam biasa ("somebody is stuck after it").
  `sync_check.cpp` (25 Dis 2026): sync dari hujung ke hujung. Pemain sendiri memandu (rata, bukit, lompat, bonggol), paketnya dibundarkan macam server,
  lalu rangkaian bagus / telefon / teruk, dan dimainkan semula sebagai pemain lain; jarak dari tempat sebenar diukur setiap frame. Juga jalan kaki,
  pesawat, bot, kawasan yang petanya belum dimuat, server memindah kenderaan orang, nombor rosak. `MC_KIND` 0-4 / 100 / 101 = satu jenis, `MC_TABLE=1` =
  jadual, `MC_PC=1` = kiraan PC 0.3.7 untuk banding.
  `button_check.cpp` (25 Dis 2026): butang sentuh GTA **sebenar** + kod kita + bait skrip GTA dalam turutan satu frame yang sebenar. Butang yang kita minta kekal
  nampak (animasi server, minuman) mesti nampak, dan tak boleh mencuri sentuhan butang lain (payung terjun, kedai). Jari dan skrin: `touch.h`.
  `start_check.cpp` (27 Dis 2026): RenderWare **sebenar** dimulakan dengan semua plugin game (OpenGL palsu, header `gles/` + apt `libgles-dev`); setiap alamat
  dalam setiap paip lukisan mesti menunjuk ke bloknya sendiri. Semua ujian dijalankan dengan `far_heap.so` (`far_heap.c`): setiap blok memori jauh
  berpuluh-puluh GB dari yang lain dan diisi sampah tetap, macam malloc Android 11+ pada hari yang malang. Kod yang mampatkan alamat 64-bit jadi 32 bit
  gagal setiap kali (pintu #173 dijumpai macam ni).
  `draw_check.cpp` (1 Jan 2027): pelukis, paip bangunan dan shader GTA **sebenar** melukis atas OpenGL ES sebenar (Mesa, tanpa kad grafik; apt `libgles-dev libegl-dev
  libgl1-mesa-dri`), dan warna di skrin dibaca balik: 4 jenis model x tekstur biasa / "camnormals" x setiap benda yang `SetObjectMaterial(Text)` boleh buat, dalam
  turutan rawak dan semasa pudar. Dinding hitam dan dinding yang tak pernah berwarna dijumpai macam ni (pintu #205 - #207).
  `texture_check.cpp` (1 Jan 2027): tekstur yang server sebut ikut TXD + nama (TextDraw, `SetObjectMaterial`), atas pangkalan tekstur GTA yang sebenar dengan nama yang
  bertembung di hosting ("white" ada dalam lima pangkalan), walau apa pun model yang GTA baru muat; tekstur yang dipakai semula boleh dipadam kemudian. Skrin: `screen.h`.
  `keyboard_check.cpp` (27 Dis 2026): papan kekunci Bluetooth, iPad dengan papan kekunci dan emulator Android di PC, atas `os_input.inl` kita yang
  sebenar: kamera tak berpusing sendiri, satu jari pulangkan butang sentuh, huruf dalam chat tak menggerakkan pemain, tiada kekunci tersangkut.
  `modshop_check.cpp` (1 Jan 2027): apa yang server diberitahu tentang bengkel mod. Dengan `MC_SCRIPTS=<scriptv1.img telefon>` (tempatan) skrip `carmod1`
  telefon yang sebenar dijalankan dari pintu Transfender sampai keluar; `MC_TRACE=1` = setiap arahan skrip dengan nombor tempatnya. Server yang tarik
  pemandu keluar di tengah-tengah bengkel juga diuji: kawalan, kamera, peta dan interior mesti pulih, dan kereta seterusnya tak membuka bengkel di jalan.
  `special_check.cpp`: angkat tangan (`SetPlayerSpecialAction` 10) kekal sampai server hentikan. Di sebelah kereta dan dilanggar orang: babak "hands up" `two_phones`.
  `parachute_check.cpp`: skrip payung terjun telefon yang sebenar dari jatuh sampai mendarat. Perlu data game, jadi tempatan sahaja (tanpa fail tu: "skipped"):
  `MC_SCRIPTS=<scriptv1.img> tools/gta_harness/run.sh /tmp/gtah parachute_check`.
  `ghost_check.cpp` (26 Dis 2026): siapa boleh ditembusi dan siapa boleh ditembak. Pemain hantu (ghost mode open.mp), `DisableRemoteVehicleCollisions`, dan
  tembakan + tumbukan GTA **sebenar** ke pemain yang berdiri, menumpang, dan naik kereta / motosikal (tembakan setiap 0.16 saat sampai dia duduk).
  `shot_check.cpp` (31 Dis 2026): apa yang server diberitahu tentang setiap tembakan, dibanding dengan `samp.dll` R5 (`docs/KAJIAN_R5.md`): titik kena ikut lag compensation,
  tembakan rapat, penunggang motosikal, orang dalam kereta, sniper, senapang patah, drive-by dengan semua senjata, peluru negatif.
  **`two_phones.cpp`** (1 Jan 2027): dua telefon (dua proses, masing-masing client **penuh**: teras SA-MP + jambatan + GTA sebenar) disambung oleh server
  tiruan (`line.cpp`: lengah, lewat, tersekat, paket hilang). Ali main (jalan, lompat, memandu, menembak, bertumbuk, roket, bom tangan, api, jetpack,
  basikal, motor, heli, kapal terbang, bot, lori + treler, keretapi, berenang, mati, tinggalkan app ...), Bob menonton; setiap frame kedua-dua
  telefon difilemkan dan apa yang Bob nampak dibanding dengan apa yang sebenarnya berlaku: jarak, sudut, lompatan, kerusi, senjata, arah
  senjata, tembakan, letupan, rosak. Babak dalam `two_phones_stories.h`, setiap satu 8 kali (30 / 60 / 120 FPS, server 40 orang, 4G, 4G teruk),
  ~1 minit semuanya. `two_phones <babak>` = jadual, `two_phones <babak> <ms> [talian]` = garis masa. `two_phones random <benih> <bilangan>` =
  kedua-dua orang main rawak 47 saat kemudian tenang 13 saat (`two_phones_random.h`): apa-apa yang kekal salah di telefon seorang lagi = gagal;
  `random <benih> 1 <ms>` = garis masa; `MC_LOG=1` = log SA-MP kedua-dua telefon; `MC_WATCH="Ali Bob 57000 57600"` = di telefon Ali, badan Bob setiap
  frame antara dua masa tu (tugas, animasi, apa yang dia pijak). **Jalankan setiap kali sync disentuh.** `clock.h` = jam sistem palsu dengan angka lain dari jam game.
  `weapons.h` = jadual senjata buatan. `BUILD_ONLY=1` = bina sahaja.
  **`PHONE_MATH=1` (folder build lain): matematik telefon.** `-O2`, darab-campur bercantum dan `-ffinite-math-only` untuk kod GTA macam build iOS: pembundaran dan
  cara "bukan nombor" merebak sama macam di telefon, `-O0` sorokkan. `MC_TRAP=1 monkey_check <benih>` senaraikan setiap kiraan GTA yang hasilnya bukan
  nombor (yang dibuat awal oleh compiler dan dibuang pun keluar, jadi semak nilainya dulu).
- `voice_check/voice_check.cpp`: pencampur suara voice chat M4 (`source/samp/core/voice_sound.cpp`): nada, kuat, kiri / kanan, kelajuan, tiada bunyi "tik", thread, laluan rakaman,
  dan perangai butang TALK (`talk_button.h`). `microphone_check.cpp`: `platform/shared/microphone` dengan peranti palsu (lambat, gagal, senyap). Dijalankan oleh `offline_checks.sh`.
  `voice_check/packets.sh <folder> <saat>` = server voice jahat atas teras SampVoice Plus sebenar (paket 222 + datagram suara rosak, AddressSanitizer; `SANITIZE=thread` = pengesan thread). CI kerja "fuzz".
- `net_test/voice_test.sh`: voice chat hujung ke hujung, plugin SampVoice sebenar + dua client (satu bercakap ke mikrofon palsu, satu mendengar lewat peranti bunyi palsu yang mengukur). CI kumpulan "M4 voice".
- `sync_rate_check/`: bila sync pemain sendiri dihantar (kadar di 30 / 60 / 120 FPS, kayu bedik, paket hilang, app ditinggalkan) dan bagaimana sync orang
  lain ditafsir (silang bidik, lepas bidik, tembak tanpa bidik, tekan singkat, senyap, kenderaan dipindah server, dirampas). Dijalankan oleh
  `offline_checks.sh`.
- `resume_check/`: app ditinggalkan dan dibuka semula (jam dilompat): semak server, tahan RPC, sambung semula. Dijalankan oleh `offline_checks.sh`.
- `layout_check/layout_check.py <folder> [--sheets]`: **layout ikut skrin masing-masing** (arahan user 23 Dis 2026). mcui sebenar (16
  keadaan, `states.py`) + launcher sebenar (8 skrin) dalam Chrome pada 31 saiz (`screens.py`: iPhone SE sampai Pro Max, Android, iPad,
  tablet, PC) dengan takuk + bar rumah, dan butang GTA sendiri (`gta_buttons.py`: jalan kaki, kereta, kedai + kasino): tiada yang terkeluar, bertindih, terpotong atau terlalu
  kecil untuk jari. ~4 minit; `--state` / `--screen` / `--page` untuk sebahagian. **Jalankan setiap kali UI berubah**; UI baru = tambah
  keadaan dalam `states.py`. CI: workflow "Layout" (gambar dalam artifact).
- `ios_launcher_check/run.sh <folder>` (macOS, dalam CI workflow "iOS"): fail launcher iOS sebenar lawan hosting palsu: apa yang iPhone minta, apa yang
  dibuang dari telefon yang dah ada data lama.
- `android_check/run.sh <folder>`: kelas launcher Android dalam JVM biasa (muat turun lawan server HTTP yang sengaja rosak: putus, tiada Range,
  416, bait salah, 404; tetapan; status server). `android_check/old_phone.sh <abi> <libmalaycity.so> <folder>`: fail sistem **Android 5.0** ARM
  sebenar dengan qemu-user: pustaka app mesti boleh dimuat, dan enam cara crash mesti tinggalkan `crash.txt` dengan nama fungsi betul.
  Kedua-duanya dalam CI workflow "Android".
- `android_screen_check/` (workflow **"Android screens"**, tangan sahaja): APK sebenar dimainkan dalam emulator macam pemain: launcher, muat turun
  penuh (2 GB dari hosting), PLAY, server open.mp sebenar, pilih kelas, jalan + chat dua jari, dialog, Back, telefon dipusing, Home, kunci
  skrin, app ditutup Android, crash. Android 14 = 64-bit, Android 11 = 32-bit atau 64-bit (emulator menterjemah ARM). Gambar dalam log job
  (`PICTURE nama base64`).
- `ci/check_apk.py <apk> <build-tools> [llvm-nm]`: isi APK siap. `ci/android_symbolize.py <crash.txt> ...`: crash.txt jadi nama C++ + fail:baris.
- `ios_microphone_check/run.sh <folder>` (Mac sahaja, workflow **"iOS microphone"**): mikrofon voice chat sebenar app dalam simulator iPhone sambil bunyi "game" jalan,
  dibuka dan ditutup tiga kali; sesi audio, sampel dan jeda bunyi diukur.
- `ios_screen_check/run.sh <folder> ["nama peranti" ...]` (Mac sahaja): keadaan yang sama dalam simulator iPhone + iPad, dengan lapisan
  mcui sebenar (`MCUiOverlay.swift`) dan WebKit iOS sebenar, dinilai dengan peraturan yang sama; gambar "game" mesti nampak di bawah
  UI. CI: workflow "iOS screens" (tangan, atau bila alat ni berubah).
- `zone_check/run.sh <folder>`: jambatan GTA **sebenar** `gang_zone_gta.cpp` dijalankan di Linux dengan beberapa fungsi GTA
  ditulis semula, hasil lukisan radar + peta dibanding piksel demi piksel dengan rujukan (perlu submodule GTA; tak dalam CI).
  Contoh cara uji jambatan kecil tanpa telefon.
- `fuzz_check/`: ujian fuzz teras SA-MP (`source/samp/core`) dengan AddressSanitizer + UndefinedBehaviorSanitizer: RPC, paket
  sync, mesej mcui, sentuhan + frame rawak, setiap JSON ke mcui mesti sah. `build.sh <folder>` bina, `seeds.py <folder>` =
  satu paket sah setiap jenis. `raknet_fuzz.cpp`: datagram + paket RPC rawak ke RakNet vendor. `stream_fuzz.cpp` + `stream_seeds.py`:
  jawapan server radio + fail lagu rosak ke audio stream S17. `check_ui.py`: setiap
  mesej yang teras hantar masa ujian, dan teks HTML dalam setiap medannya, ke mcui sebenar (Chrome): tiada ralat
  JavaScript, tiada teks server jadi HTML. CI: job `fuzz` dalam SA-MP test.
- `files_check/`: carian fail data (`platform/shared/files/mc_files.cpp`): huruf besar / kecil folder di hosting, fail kembar, fail baru. Dalam
  `net_test/offline_checks.sh`.
- `hosting_check/` (workflow **"Hosting check"**, tangan sahaja, selepas data di hosting ditukar): senarai JSON lawan fail sebenar, texdb setiap jenis GPU, `.img`,
  bunyi, dan fail yang game perlukan (`needed.txt`). `inputs[shapes]=true` baca semua tekstur PVR (~190 MB): GPU Apple hanya terima PVRTC petak. Alamat dan
  kata laluan server dalam JSON tak pernah dicetak. `inputs[textures]=samp voice|mic` (`texture_view.py`): tunjuk rupa beberapa tekstur kecil sahaja,
  gambar dicetak dalam log. `inputs[models]=19353 1271 ...` (`model_view.py`): geometri, cahaya, warna dan tekstur beberapa model di hosting (bendera RenderWare).
- `pc_rules_check/pc_rules_check.cpp`: peraturan kecil SA-MP PC R5 dalam teras (dialog kosong, siren + penggera, `SetWorldTime`, spawn semula, kadar bidikan, peluru negatif, drive-by). Dalam
  `net_test/offline_checks.sh`.
- `hotkeys_check/hotkeys_check.cpp`: kekunci SA-MP PC (P4) dalam teras: F4, F7, F9, F10, anak panah + SHIFT pilih kelas, menu server dengan papan kekunci, kekunci voice. Dalam `net_test/offline_checks.sh`.
  Pilih + edit objek dengan tetikus: `objedit_check/rpc_check.cpp` `mouse()`.
- `material_text_check/`: teks bahan objek S12e (`source/samp/core/material_text.cpp`) dilukis tanpa GTA ke fail RGBA,
  `sheet.py` jadikan PNG atas papan dam (piksel telus nampak) untuk disemak dengan mata.
- `vendor/update_mbedtls.sh`, `vendor/update_roots.py`: salin semula Mbed TLS dan senarai akar sijil Mozilla (lagu https). Jalankan
  sebelum setiap keluaran app; cara dalam `source/samp/vendor/README.md`.
- `pc/`: app Windows (F6). `get_deps.py` = pengkompil llvm-mingw + ANGLE (versi dan SHA-256 dikunci), `make_gl_def.py` = senarai fungsi GL untuk pustaka import. Ujian, di Windows atau dengan Wine:
  `crash_check.py` + `crash_cases.c` (12 cara crash, beku, bahagi dengan sifar), `download_check.py` (hosting palsu yang rosak), `lan_check.py` + `lan_check.cpp` (server di PC yang sama),
  `window_check.py` (tetingkap + ANGLE + bunyi tanpa data, dan bunyinya boleh dibaca sewaktu ia jalan: `ears.py`, paip bernama, sebab Windows mengunci fail yang masih ditulis). `drive.py` (workflow **"PC screens"**, tangan sahaja: muat turun data dari hosting) main game sebenar dengan papan kekunci dan tetikus;
  bahagian `samp` tekan setiap kekunci kawalan dan semak apa yang server open.mp nampak (`source/samp/test/mc_keys.pwn`, arahan lewat fail `scriptfiles/mc_keys.txt`); bahagian `pcway` = kekunci SA-MP (F4 - F10, menu server,
  TextDraw, edit objek, ALT+TAB, X); bahagian `options` = tetapan P5; bahagian `gpu` = pemacu
  grafik dimulakan semula semasa bermain; **ujian akhir P7** = bahagian `phases` (`phases.py`: /s3 sampai /s20 dengan kekunci dan tetikus sebenar, semakan yang sama dengan `net_test/phase/`), `connect`, `two` (dua game), `voice`
  (dua game, SampVoice sebenar, bunyi diukur) dan `tour` (`final.py`); `samp_bot/` = client ujian `net_test/samp_test.cpp` untuk Windows, pemain kedua di situ; bahagian `scenes` = gambar 1920 x 1080 dengan
  dan tanpa HUD, latar untuk demo. `update_check.py` = app mengemas kini dirinya dari hosting palsu (`fake_hosting.py`). `setup_check.py` + `setup_check/program.c` = pemasang;
  `setup_proof/` + `setup_look.py` = rupanya pada setiap skala Windows lawan `demo/demo_setup.html`. `gpu_check/` = `d3d11.dll` ujian (kad grafik lama, pemacu dimulakan semula) + `lost_check.c`. `ui_check.py` + `ui_proof/` (workflow **"PC UI layer"**): lapisan UI WebView2 tanpa game. `webview2_check.py`: fail WebView2 = fail asal Microsoft.
- `demo/demo_g2.html` (31 Dis 2026): demo butang penumpang, 4 pilihan atas gambar skrin dia (dia pilih 2). `demo/check_passenger.py`: butang `#pb` mcui sebenar lawan demo tu + tekan,
  gerak, sorok bila panel lain terbuka.
- `demo/demo_pc.html` + `demo_pc.py`: demo P3 susun atur UI PC (4 pilihan) dan launcher mod PC dengan tab GRAPHICS + CONTROLS, atas gambar game sebenar dari `scenes`.
  `demo/demo_pc_keys.py` = demo P4: F1 senarai kekunci, F5 statistik (2 gaya), F11 pilih mikrofon, atas halaman mcui sebenar.
  `demo/demo_pc_stats.py` = demo kedua (31 Dis petang): F5 gaya 3 - 6, dan tab Voice dalam Settings launcher (ganti F11), susunan A / B.
  `ci/pc_symbolize.py` = alamat dalam `crash.txt` / `log.txt` jadi fungsi + fail:baris.
  **Wine di ruang kerja Claude jalan** (dulu disangka rosak): `unset TMPDIR` dulu, sebab Wine 9 Ubuntu crash `free(): invalid pointer` kalau `TMPDIR` ditetapkan.
- `test_server/`: server ujian Windows satu klik. `make_zip.sh <folder baru> <malaycity.dll>` bina zip (open.mp + SampVoice Plus rasmi + plugin kita + skrip ujian + halaman ujian CEF untuk hosting), `START.bat` + `BACA_DULU.txt`
  masuk dalam zip, `windows_check.py` = ujian CI di Windows ("Test server").
