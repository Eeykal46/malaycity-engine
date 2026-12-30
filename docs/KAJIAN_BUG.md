# Kajian bug: apa yang pemain lapor, dan app kita macam mana (24 Dis 2026)

Permintaan user 24 Dis 09:20 + 09:23: "kaji lebih dalam lagi pasal orang report bug game" "dan buat game jadi crash". Laporan dikumpul dari forum SA-MP, dokumen
open.mp, senarai pembaikan MTA / SilentPatch / JPatch, client SA-MP mobile lain dan ulasan pemain. Setiap satu **disemak dalam kod kita**, dan yang crash
**diulang atas kod GTA sebenar** (`tools/gta_harness/crash_check.cpp`) sebelum dibaiki. Belum satu pun disahkan di telefon.

## A. Dilaporkan di luar, ADA dalam app kita, sudah dibaiki

| # | Laporan | Apa jadi dalam game | Pembaikan |
|---|---|---|---|
| R1 | Objek pintu garaj server berhampiran bengkel / Pay 'n' Spray (0x0044A503, 0.3d sampai 0.3.7) | Crash sebaik pintu muncul | Pintu #158: pintu server duduk diam di tempat server letak |
| R2 | Palang keretapi yang dibuat server (MTA "Train crossings") | Crash bila server buang palang atau keretapi lalu | Pintu #159 + #160 |
| R3 | Objek tag geng 1490, 1524 sampai 1531 (0x0049CD77, "6000 crash sehari") | Setiap objek masuk senarai 150 tempat yang tak pernah dikosongkan; peta GTA guna 100. Lepas tu ingatan lain ditulis, crash di tempat rawak | Pintu #161 + #162 |
| R4 | Terlalu banyak objek besar (open.mp 0x00544BC8, "kerap") | Had kita 5000 tempat. Objek 180 x 180 m ambil 36 tempat, jadi 140 objek macam tu = crash | Had 100000 (`doors.cpp` `mc_samp_enlarge_pool`): 1000 objek besar guna 36600 |
| R5 | Satchel yang tuannya keluar server atau pergi jauh (MTA "Satchel crash fix") | Crash 2 saat selepas dibaling. Satchel tu pun tak pernah hilang: 32 yang tertinggal = tiada siapa boleh baling apa-apa lagi | Pintu #163 + satchel dibuang sekali dengan ped tuannya |
| R6 | Crash dalam bunyi tapak kaki (MTA "PlayFootSteps") | Pemain lompat, server beri animasi (atau dia naik kereta) tepat masa mendarat, kemudian dia mati = crash untuk semua yang nampak dia | Pintu #157 + bendera mendarat yang tertinggal dipadam |
| R7 | Pandang kiri / kanan masa kereta dipadam server (0x0058370A) | Radar baca kereta yang tiada | Pintu #166. Dalam app kita susah berlaku (paket server diproses sebelum kamera), dijaga juga |

## B. Tiada siapa lapor, dijumpa sendiri

`tools/gta_harness/monkey_check.cpp`: permainan rawak atas kod GTA sebenar. 52 jenis kejadian server + 21 jenis untuk pemain sendiri, 8 pemain, 14 kenderaan (33 model),
objek, aktor, letupan, api. Benda yang dipadam diisi sampah supaya penunjuk lama crash serta-merta.

| # | Apa | Pembaikan |
|---|---|---|
| R8 | Bot dipadam server masa seseorang berjalan ke stereng = crash | Pintu #164 |
| R9 | Rhino yang mendarat hidung ke atas selepas dipindah server (atau yang baru dibuat): terpelanting tanpa had, kemudian **game tersekat** | Pintu #165 + titik sentuh tayar kereta baru disediakan |
| R10 | Dua lori yang server suruh menarik satu sama lain: melantun 110 m sesaat | `vehicle_attach_trailer`: yang sedang menarik kita tak boleh kita tarik |
| R11 | Arkib model (mod) yang dua angka saiznya berlainan: penimbal baca melimpah | Pintu #167. Dari baca kod sahaja, arkib asal tak kena |
| R12 | (25 Dis) Orang yang dilanggar atau lompat keluar tembus kereta tu selama-lamanya bila task bangunnya dipotong | `touch_vehicles_again` (`remote_gta.cpp`): 20 daripada 120 permainan -> 0 |
| R13 | (25 Dis) Kapal terbang kita meletup, kita masih hidup = kita sendiri halimunan | `seen_on_foot`; ujian dalam `vehicle_check` |
| R14 | (25 Dis) Kalau arah seorang ped jadi "bukan nombor", api / semburan dekat dia = **game beku** (`CPed::GetLocalDirection` berpusing tanpa henti). Dijumpa dalam ujian sahaja | `number_guard_gta.cpp`: dibaiki pada frame berikutnya, dan laju + pusingan dalam paket dihadkan |
| R15 | (25 Dis, telefon user) Butang GTA yang diminta dengan bingkai > 0 (`IsTouched(id, NULL, 1)`) dalam kod yang jalan **sebelum** `CTouchInterface::Clear`: tak pernah dilukis tapi tetap mengambil jari. Payung terjun tak boleh dibuka | Minta lewat `keep_attack_button()` / `keep_sprint_button()` (`touch_buttons_gta.cpp`), dihidupkan di hujung frame. Dalam kod awal frame baca dengan bingkai 0 sahaja |
| R16 | (26 Dis, bangku) Ped tanpa kolisi (`SetUsesCollision(false)`: kod kita untuk penumpang, atau GTA sendiri masa dia naik kereta) **tak wujud** untuk garis peluru, tiada graviti, dan mayatnya tergantung di udara | Peluru: pintu #171 memberi badan kepada setiap pemain lain atas kaki. Kod yang mematikan kolisi mesti menghidupkannya semula di setiap jalan keluar, termasuk mati |
| R17 | (26 Dis) Aksi khas 3 (`ENTER_VEHICLE`) bukan sentiasa "sedang masuk": ghost mode open.mp menghantarnya selama-lamanya | Tanya task GTA (`RemoteSeat::entering`) dan sama ada 200 / 211 sudah sampai; jangan percaya aksi tu seorang diri |
| R18 | (27 Dis, emulator Android 14 64-bit) **Game crash sejurus lepas PLAY, kadang-kadang sahaja** (nasib: ikut mana telefon letak memori). RenderWare memindah paip lukisan dengan `realloc` dan mengira beza alamat dalam 32 bit. Kod asal GTA mobile 64-bit; iPhone pun boleh kena, Android 32-bit tidak | Pintu #173. Diulang di bangku: kod asal rosakkan 8 daripada 8 paip bila memori jauh, kod baru 0 (`start_check`, `far_heap.c`) |
| R19 | (27 Dis, emulator) Papan kekunci Bluetooth / emulator Android di PC: satu huruf sahaja, dan **kamera berpusing tanpa henti** + semua butang sentuh hilang; huruf yang ditaip dalam chat ikut masuk ke game (iPad); kekunci yang ditekan masa panel terbuka tersangkut. Kod asal GTA mobile, iOS dan Android sama | `os_input.inl` (`OS_PointerLock`, `SendKey`, `ReleaseKeys`) + pintu #174 + `mc_samp_panel_open`; ujian `keyboard_check` (kod asal gagal 6 daripada 12) |
| R20 | (27 Dis, emulator) Lepas bar chat ditutup, ketik pada log chat **tak membuka chat** sampai ada baris chat baru: kawasan sentuh dikira sebelum log balik ke tempatnya. Nampak di server yang senyap, iOS dan Android | `source/ui/mcui` `updHot` (kira semula pada bingkai seterusnya) + `closeChat` / `chatSend`; ujian dalam `check_chat.py` |
| R21 | (27 Dis, emulator) **Android melukis semula seluruh lapisan UI pada setiap bingkai skrin** sepanjang permainan, walaupun tiada apa berubah: LED kecil pada kekunci di kiri log chat berdenyut tanpa henti. Makan FPS, bateri dan panas, paling terasa di telefon lama | LED berdenyut 3 kali bila kekunci muncul, lepas tu diam (rupa sama). Semua lapisan lain memang diam. Ujian: `check_chat.py` (tiada animasi tanpa henti semasa main) + emulator (`dumpsys gfxinfo`) |
| R22 | (27 Dis, semakan data hosting) Folder `SAMP/` di hosting jadi `samp/`. Sistem fail iPhone membezakan huruf: **pasang baru di iPhone tak jumpa fon** (kill feed tunjuk nama senjata, bukan ikon; tulisan objek guna fon ganti), dan iPhone yang dah ada data lama **terus guna fail lama** (dua folder, yang lama menang) | `mc_files.cpp`: fail yang ada dijumpai dalam apa-apa ejaan huruf, dua salinan = yang terbaru. `arial_bold.ttf` kini Arial tebal. Ujian `files_check` (kod lama gagal 3) |
| R23 | (27 Dis, semakan kod) **GTA offline (SA-MP dimatikan) crash atau tersangkut pada cutscene pertama** kalau `anim/cuts.img` atau `audio/STREAMS/CUTSCENE.osw` tiada dalam data. Kod asal GTA; iOS dan Android sama. Data user sekarang lengkap, jadi dia belum pernah kena | Pintu #175-#177 + `mc_cutscene_files`: tiada gambar = cutscene dilangkau, tiada suara = main senyap. #143 (pek bunyi tiada) kini hidup tanpa SA-MP juga. Ujian: bahagian offline dalam `tools/android_screen_check/drive.py` |

**Main lama:** 20 pusingan (setiap satu 48 saat penuh kejadian, kemudian semua orang pergi): kolam GTA kembali seperti asal setiap kali dan ingatan kekal 19.8 MB. Ini logik
ped, kenderaan, objek dan senjata sahaja; tekstur, bunyi dan model sebenar hanya boleh diukur di telefon.

## C. Dilaporkan di luar, app kita memang sudah selamat

| Laporan | Kenapa selamat |
|---|---|
| Komponen kereta yang salah (0x007F0BF7, crash paling terkenal) | Jadual komponen setiap model (`vehicle_components.cpp`); yang salah ditolak dengan log |
| Tukar skin masa naik, dalam atau turun kenderaan (0x006E3D17), `SetPlayerSkin` crash orang berdekatan | Permainan rawak buat ini beribu kali, untuk kita dan pemain lain |
| Dimasukkan ke kenderaan yang baru dibuat; animasi masa naik kenderaan; mati masa animasi | Sama |
| Pustaka animasi yang tiada | Ditolak (`AnimResult::Invalid`) |
| Ikon peta, dialog, menu, kerusi, data peluru dan offset yang salah dari server | Teras tolak; ujian fuzz dengan pengesan memori setiap CI |
| Objek dengan model ped, kenderaan atau tanpa kolisi | `object_model_kind` |
| Kedudukan yang bukan nombor atau terlalu jauh (game beku) | `source/samp/core/numbers.h`: ditolak / dihadkan sebelum sampai ke GTA |
| `samp.img` tiada (0x0059F8B4) | Launcher semak fail; arkib yang tiada dilangkau dengan log |
| Angkat perabot rumah (0x00593C6F) | Fungsi tu dimatikan bila SA-MP ON |
| Kacamata malam pemain lain menukar skrin semua orang | Kesan tu hanya untuk task kacamata kita sendiri |
| Penumpang turun = kereta kita berhenti | Kod turun kereta hanya brek kereta pemandu AI |
| Letupan server menggegar skrin tak henti-henti sampai keluar | Kuat gegaran dihadkan (`r5_camera_shake`, `combat.cpp`), habis dalam beberapa saat |
| Aksesori (topi, beg) menutup skop sniper | Objek tulang dikeluarkan dari dunia bila badan kita disorok kamera (`player_object_gta.cpp`) |
| Objek bergerak lari kedudukan selepas game dijeda | Kedudukan dikira dari masa mula, bukan ditambah setiap frame (`objects.cpp`) |
| Skimmer tak boleh terbang | Pintu #88 |
| Jalan sambil bidik, tayar, burnout, badan kereta, bot, pancutan air, tolakan ped dan awan salah pada 60 FPS (MTA, SilentPatch, JPatch) | Pintu #85 sampai #93, #147, #148 |

## D. Beza kecil pada 60 FPS yang kita tahu, belum disentuh (bukan crash)

Serpihan kaca berputar laju, serpihan barang pecah hilang 2 kali cepat, hujan lebih lebat, enjin yang terbakar habis nyawa 2 kali cepat (GTA tolak 2 setiap frame),
brek bot lebih mengejut.

## E. Belum pasti

- Crash selepas main lama di telefon (ulasan App Store GTA SA): belum ada sesi panjang di telefon. `crash.txt` akan beritahu.
- Client lain (GS-SAMP) pernah nampak bacaan model 2 sektor lebih besar dari penimbal, punca tak diketahui. Dalam kod kita jumlah bacaan sentiasa dihadkan.
- Tapak peluru berpandu Area 51: GTA asal tembak pesawat kita di situ. Tak dapat disahkan SA-MP PC matikan atau tidak, jadi tak diubah.
- Kesan penyembur api / pemadam api / cat pada 60 FPS (MTA kata hilang di PC pada FPS tinggi): kod nampak betul, tengok di telefon.
- Dua pepijat client PC yang belum disemak: kaku lepas dibuang dari motosikal, treler separuh nampak lepas tukar dunia maya.

## F. Ulang sendiri

```
tools/gta_harness/run.sh /tmp/gtah crash_check                 # setiap laporan dalam proses sendiri
/tmp/gtah/crash_check gang_tags                                # satu, dengan tempat crash
tools/gta_harness/run.sh /tmp/gtah monkey_check                # 60 permainan rawak (~30 saat)
LD_PRELOAD=/tmp/gtah/far_heap.so /tmp/gtah/monkey_check 1234 6000           # satu permainan, dengan 48 kejadian terakhir
LD_PRELOAD=/tmp/gtah/far_heap.so /tmp/gtah/monkey_check 2 3000 20           # 20 pusingan: apa yang bocor
PHONE_MATH=1 tools/gta_harness/run.sh /tmp/gtah_phone monkey_check   # matematik telefon (folder build lain)
MC_TRAP=1 LD_PRELOAD=/tmp/gtah_phone/far_heap.so /tmp/gtah_phone/monkey_check 110       # setiap kiraan GTA yang bukan nombor
```

Kedua-duanya dalam CI "GTA code". Bila tambah fungsi SA-MP baru yang sentuh ped / kenderaan / objek: tambah satu `case` dalam `server_event()`.

## Sumber

open.mp https://open.mp/docs/client/CrashAddresses. Forum SA-MP (arkib): pepijat client https://sampforum.blast.hk/showthread.php?tid=151670, crash 0.3.7
https://sampforum.blast.hk/showthread.php?tid=661851, pintu garaj tid=343753, 378577, 302176 dan https://forum.sa-mp.com/showthread.php?t=645542, wiki
https://sampwiki.blast.hk/wiki/Bugs. Senarai pembaikan: https://github.com/multitheftauto/mtasa-blue (`Client/multiplayer_sa/CMultiplayerSA_CrashFixHacks.cpp`,
`..._FrameRateFixes.cpp`), https://github.com/CookiePLMonster/SilentPatch, https://github.com/AndroidModLoader/JPatch. Client mobile: https://github.com/mehdigm4life/GS-SAMP-Mobile.
Pemain: https://play.google.com/store/apps/details?id=ru.unisamp_mobile.launcher, https://apps.apple.com/us/app/grand-theft-auto-san-andreas/id763692274,
https://gta.fandom.com/wiki/Glitches_in_GTA_San_Andreas.
