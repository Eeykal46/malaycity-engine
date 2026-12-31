# Kawalan PC: papan kekunci + tetikus macam GTA SA PC (fasa P2)

Dibina untuk PC sahaja (`MC_PC_CONTROLS` dalam `platform/pc/CMakeLists.txt`). Di Android dan iPhone folder ni tak dibina, dan setiap pintunya hilang semasa kompil
(`mc_keyboard_pad()` = `0` dalam `source/doors/mc_doors.h`), jadi kawalan telefon tak berubah satu baris pun. Bukan SA-MP: hidup juga bila SA-MP dimatikan.

## Cara ia jalan

Source mudah alih masih ada jadual kekunci PC Rockstar (`CControllerConfigManager`), yang mengisi `CPad::NewState` setiap frame. Yang tak ada: fungsi `CPad::Get...` mudah alih
tak membacanya (skrin sentuh + `CHID` sahaja). Jadi 74 fungsi dalam `Pad.cpp` dapat satu baris `if (mc_keyboard_pad()) return McPcPad::...`, dan jawapannya dikira macam GTA SA PC.
Rujukan setiap jawapan: `Almamu/sa_modern` (kod PC yang disusun semula, GPL-3); dibaca, tak disalin fail.

| Fail | Isi |
|---|---|
| `pc_controls.h` | senarai semua fungsi; dimasukkan oleh `mc_doors.h` |
| `pc_pad.cpp` | jawapan `CPad` + jadual butang setiap kekunci (di atas fail) |
| `pc_camera.cpp` | tetikus terus memusing kamera (tiada kelicinan telefon), V, kamera kereta, lepas bidikan |
| `pc_weapons.cpp` | tahan butang kanan = bidik, semua senjata pukul boleh membidik, jetpack |
| `pc_vehicles.cpp` | siren, kunci sasaran Hydra, kapal terbang + helikopter (kekunci atau tetikus), muncung jet, roda pendaratan, asap |
| `pc_keys.cpp` | jadual kekunci untuk bahagian GTA yang tak lalu `CPad` (menu, cutscene, mini game, skrip), kekunci yang GTA mudah alih tersalah petakan, penunjuk tetikus |

Kekunci dan tetikus Windows masuk lewat `platform/shared/oswrapper/os_input.inl` + `platform/pc/cpp/os_mouse.inl`. Kekunci yang dihantar ke server: `source/samp/game_mobile/pad_keys_gta.cpp`.

## Kekunci (lalai GTA SA PC)

| Kekunci | Berjalan kaki | Memandu |
|---|---|---|
| W A S D | jalan | pecut, stereng, brek / undur |
| Anak panah | jalan | stereng; atas / bawah = condong (motor, kapal terbang) |
| SPACE | lari pecut | brek tangan |
| SHIFT kiri | lompat; dengan bidikan tangan kosong: tangkis | |
| ALT kiri | jalan perlahan | senjata kenderaan |
| Tetikus kiri, CTRL kiri | tembak / tumbuk | tetikus: senjata kenderaan; CTRL: nitro, senjata kedua, lompat BMX |
| Tetikus kanan (tahan) | bidik | kapal terbang: tetikus memandang, bukan memandu; Hydra: cari sasaran |
| Tetikus tengah | toleh belakang | toleh belakang |
| Roda tetikus | tukar senjata, zum teropong | radio |
| Q, E | senjata sebelum / seterusnya | toleh kiri / kanan (dua-dua = belakang), ekor kapal terbang |
| F, ENTER | naik / turun kenderaan, buka jetpack | turun |
| G | naik sebagai penumpang | |
| C | tunduk | |
| H, CAPS LOCK | | hon; siren polis: ketuk = hidup / mati, tahan = hon; penumpang: mula menembak dari tingkap; hidraulik: angkat / turun |
| 2 | | submisi, roda pendaratan, asap |
| Numpad 8 2 4 6 | | hidraulik, garpu, cangkuk, bilah, turret, muncung Hydra |
| V | jarak kamera | jarak kamera, dalam kereta, sinematik |
| Y, N, H, TAB, F, 2 ... | sampai ke server selagi ditekan (`GetPlayerKeys`, `OnPlayerKeyStateChange`) | sama |

## Kekunci SA-MP (P4)

Bukan kawalan GTA: dibaca oleh `platform/pc/cpp/mc_pc_ui.cpp` (game memegang papan kekunci) atau `source/ui/mcui/pc.js` (panel terbuka); kerjanya dalam `source/samp/core/hotkeys.cpp`.
Tingkah laku asal: `docs/KAJIAN_R5.md` "Kekunci dan skrin PC yang tepat".

| Kekunci | Kerja |
|---|---|
| F1 | senarai kekunci; sekali lagi = tutup |
| T, \`, F6 | buka chat (F6 tutup juga; teks yang belum dihantar kekal) |
| TAB | senarai pemain; klik dua kali pada nama = `OnPlayerClickPlayer` |
| PAGE UP / PAGE DOWN | tatal chat, kotak tertutup pun |
| F4 | pilih kelas selepas mati |
| F5 (tahan) | graf FPS, ping dan kelajuan 60 saat yang lepas, dengan angka lain; HUD dan chat hilang |
| F7 | chat biasa, tanpa garis tepi, tersembunyi (dengan HUD GTA) |
| F8 | gambar skrin `data/SAMP/screens/sa-mp-000.png` ... 999 |
| F9 | kill feed hidup / mati |
| F10 (tahan) | sorok semua UI dan HUD |
| Kekunci yang skrip daftar dengan `SvAddKey` (contoh B, Z) | bercakap selagi ditahan |
| Pilih kelas | anak panah kiri / kanan, SHIFT = spawn |
| Menu server | W / S atau anak panah, SPACE = pilih (dalam kereta W), F / ENTER = keluar. Tetikus bila pemain dibekukan |
| Pilih / edit objek | tetikus; SPACE ditahan = pusing kamera; ESC = batal |
| Pilih TextDraw | tetikus; ESC = berhenti memilih |
| Peta menu jeda | klik kanan (atau klik kiri tanpa menyeret) = letak / buang penanda, `OnPlayerClickMap` |

Gamepad (semua platform): susunan butang GTA mudah alih kekal. Tambahan untuk SA-MP: anak panah kanan = Y, kiri = N, bawah = H, atas = G, R3 = 2, L3 dalam kereta = hon. Menu server: anak panah atau kayu kiri, A = pilih, Y = keluar.

## Yang sengaja berbeza dari source mudah alih atau dari cerita GTA

- Pemain yang server bekukan (`TogglePlayerControllable 0`): kamera pun diam macam SA-MP PC, tapi kekuncinya masih sampai ke server.
- TAB dalam SA-MP tak tunjuk statistik CJ (senarai pemain SA-MP yang keluar).
- F11 / F12 = suis ujian Rockstar yang mengunci GTA dalam mod sentuhan: dibuang.
- ENTER papan angka = kekunci sendiri (senjata seterusnya), bukan naik kenderaan.
- Tiada butang sentuh, dan dalam SA-MP tiada kotak petunjuk kekunci GTA.
- Tekan SHIFT lima kali tak buka tetingkap "Sticky Keys" Windows selagi game di depan (`mc_pc_shortcuts`); Windows dipulihkan bila game ditutup atau hilang fokus.

## Belum (fasa lain)

F11 tak dipakai: mikrofon dipilih dalam launcher. P5: tukar kekunci, kelajuan tetikus, suis "terbang dengan tetikus" dan
"stereng dengan tetikus", radar + HUD cara PC.

## Uji

- `tools/gta_harness/run.sh <folder> pc_controls_check`: kekunci dan tetikus palsu SDL, kod GTA sebenar, ped + kamera + kenderaan + kekunci sync. Di CI: workflow "GTA code".
- `tools/pc/drive.py` bahagian `samp` (kawalan) dan `pcway` (kekunci SA-MP): papan kekunci dan tetikus sebenar Windows, server open.mp dengan `source/samp/test/mc_keys.pwn`. Workflow "PC screens".
- `tools/hotkeys_check`: kekunci SA-MP dalam teras, tanpa GTA (`tools/net_test/offline_checks.sh`).
- Dengan tangan: `/keys` dalam server ujian satu klik, tekan kekunci, chat tulis nama kekunci dan berapa lama ditahan.
