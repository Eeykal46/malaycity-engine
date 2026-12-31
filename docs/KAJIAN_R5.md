# Kajian: source SA-MP 0.3.7-R5 (zyqvolt) lawan client kita (31 Dis 2026)

User (31 Dis 12:09): "di github ni https://github.com/zyqvolt ada source samp r5 dan r3 dan r4 source samp dia lagi bagus atau source samp
yang kita buat lagi bagus check balik sebelum sambung".

**Keputusan: kekal source kita, R5 dia jadi buku jawapan.** Source dia ialah `samp.dll` 0.3.7-R5 yang ditulis semula dari kod mesin,
hampir tepat (commit `0bd8900`, 29 Dis 2026), tapi hanya untuk GTA SA PC 1.0 32-bit: penuh alamat memori GTA PC (`0x5e6080` ...) dan DirectX 9. Ia tak boleh jalan di
iPhone, Android atau atas GTA kita. Yang berharga: ia menunjukkan dengan tepat apa yang SA-MP PC buat.

Peraturan: **baca sahaja**. Lesennya lesen SA-MP (tiada karya terbitan), jadi kodnya tak disalin ke repo GPL-3 kita. Setiap peraturan yang
diambil ditulis semula dan disahkan dengan kod mesin (`original/samp.dll`, `llvm-objdump`) atau ujian. Repo dia tak dijalankan.

| Repo | Isi | Guna |
|---|---|---|
| `zyqvolt/samp-0.3.7-R5` | client PC R5 penuh + `samp.dll` asal | rujukan utama |
| `SAMP-0.3.7-R4`, `SAMP-0.3.7-R3` | versi lama | tak perlu: R5 yang terakhir |
| `samp-mobile`, `SAMPMOBILEX` | client Android biasa (hook `libGTASA`) | tiada yang baru untuk kita |

## Yang sudah sama (disemak, jangan ulang)

Semua pengendali RPC (`scriptrpc.cpp`, `netrpc.cpp`), sync jalan kaki / kenderaan / penumpang / treler / kenderaan kosong, rosak x 0.33,
menumpang kenderaan (surf), aksi khas, spectate, menu server, pickup, objek (termasuk `MoveObject` diabaikan semasa objek diedit), TextDraw,
zon geng, "Car Jacked", bot memandu tak boleh dirampas, nyawa tak terhingga, mabuk, `TogglePlayerControllable`, `ClearAnimations`.

## Yang berbeza dan dibetulkan 31 Dis (Android 32 + 64-bit, iPhone, PC sekali)

Butiran sebelum / selepas: `docs/SAMP_TERTINGGAL.md` J44 - J55.

| Perkara | Bukti dalam R5 | Ujian kita |
|---|---|---|
| Titik kena peluru ikut paksi sasaran (lag compensation 1), dunia (2) | `GameRecordBulletHit`, hook garis peluru | `gta_harness/shot_check` |
| Tembakan bawah 1 m, penunggang motosikal, orang dalam kereta, melebihi jarak senjata, asal garis kamera | `CLocalPlayer::SendBullet` | `shot_check` |
| Sniper x 50 dan diuji terus, tiada gegaran | tampalan `CWeapon::FireSniper` | `shot_check` |
| Lag compensation mati: tiada 206, bidikan ikut kadar senjata server | `g_netStatsShotCompMode` | `shot_check`, `pc_rules_check` |
| Drive-by penumpang dengan semua senjata | `CPed::EnablePassengerDrivebyMode` | `shot_check`, `pc_rules_check` |
| Peluru negatif | `CPed::GiveWeapon` -> GTA `GiveWeapon` | `shot_check`, `pc_rules_check` |
| Dialog kosong diabaikan, termasuk id -1 | 0x1000fc4b | `pc_rules_check` |
| Penggera turut menukar siren | `ScrSetVehicleParams` | `pc_rules_check` |
| Spawn semula lepas mati perlu jawapan RequestClass | 0x10007d8b, 0x1000410c | `pc_rules_check` |
| `SetWorldTime` = jam sahaja, `GameText` 1 - 200 huruf | `ScrSetWorldTime`, `ScrDisplayGametext` | `pc_rules_check` |

## Yang dibiarkan berbeza (dengan sebab)

- Sync bidikan pemandu 500 ms sekali (R5 1000 ms): lebih kerap, orang lain nampak lebih licin.
- H sekali lagi = berhenti drive-by (R5 tiada cara berhenti selain turun atau peluru habis): perlu untuk skrin sentuh.
- Lepas animasi mesin air orang lain (`VEND_USE`) R5 mainkan `VEND_EAT_P`, tapi paket seterusnya memotongnya: tak nampak.
- Arahan client `/togobjlight`, `/cmpstat`, `/logurls`: alat pembangun SA-MP sahaja.
- Model khas 0.3.DL (RPC 181, 182, 184): S21 / K7, tunggu keputusan user.
- R5 guna memori model 1 GB kalau RAM PC lebih 4 GB (512 MB > 2 GB, 256 MB > 1 GB, 128 MB > 500 MB, lain 96 MB). Kita 512 MB; menambah = "kerja
  ni nanti aku tanya dulu".

## Kekunci dan skrin PC yang tepat (untuk P4)

| Kekunci | SA-MP PC 0.3.7-R5 |
|---|---|
| T, t, \` | buka chat (bukan masa dialog atau menu jeda terbuka) |
| F6 (lepas) | buka / tutup chat |
| Chat ditutup tanpa dihantar | teks yang ditaip **kekal** dalam kotak sampai kali seterusnya |
| ESC | tutup yang teratas: chat, senarai pemain, dialog (butang kanan), editor objek, pilih objek, pilih TextDraw. Menu jeda tak keluar masa salah satu terbuka |
| ENTER | dialog: butang kiri |
| TAB (lepas) | buka / tutup senarai pemain (bukan masa menu server TextDraw terbuka) |
| PAGE UP / PAGE DOWN (lepas) | tatal chat, walaupun kotak taip tertutup; log kekal di situ sampai ditatal ke bawah atau ayat dihantar |
| Roda tetikus | tatal chat semasa kotak taip terbuka |
| Anak panah atas / bawah | teks lama dalam kotak taip |
| Klik luar kotak | tutup chat / senarai pemain |
| F1 (tahan) | dialog "SA-MP Keys:" (kalau tiada dialog lain) |
| F4 | sekali: "Returning to class selection after next death" |
| F5 (tahan) | HUD hilang, "Client Network Stats": kadar muat turun / naik, bilangan kenderaan, objek, ped, kadar sync, memori |
| F7 (lepas) | tukar mod chat: biasa, tanpa garis tepi, tersembunyi. Tersembunyi = **HUD GTA hilang juga** |
| F8 (lepas) | gambar `screens\sa-mp-000.png` ... 999, baris chat "Screenshot Taken - sa-mp-000.png" |
| F9 (lepas) | kill feed hidup / mati |
| F10 (tahan) | HUD hilang. Statistik server yang sepatutnya keluar di situ **kosong dalam 0.3.7-R5**: fungsinya ada tapi tak melukis apa-apa |
| ALT + ENTER | tetingkap / skrin penuh |
| Pilih kelas | 2 saat pertama diabaikan; SHIFT = spawn (bukan semasa menaip); anak panah kiri / kanan, 250 ms sekali (bunyi 1053 / 1052) |
| Menu server | anak panah GTA (diulang setiap 0.15 saat); kekunci pecut (SPACE, dalam kereta W; RPC 132) = pilih, kekunci naik kenderaan (F / ENTER; RPC 140) = keluar |
| Pilih objek / editor objek | klik dikira bila butang tetikus **dilepaskan**; SPACE ditahan = pusing kamera; penunjuk di atas pemegang atau objek menandakannya |
| Tab dan ruang dalam dialog | tab = titik henti setiap 8 huruf dari awal baris, ruang berganda kekal (skrip menyusun lajur begitu) |
| Peta menu jeda | klik kanan pada penanda = RPC 119 (`OnPlayerClickMap`) |
| Klik dua kali nama dalam senarai | RPC 23, senarai ditutup |
| Tetingkap hilang fokus | chat dan senarai pemain ditutup |

HUD GTA (radar, wang, nyawa): hilang semasa pilih TextDraw, senarai pemain, F5, F10, chat tersembunyi (F7), sangat mabuk. **Kekal** semasa pemain dibekukan server.

Kursor: chat, dialog, pilih kelas, pilih TextDraw = kamera dan kekunci dikunci. Senarai pemain, pilih objek, editor objek = kamera dikunci,
kekunci jalan masih berfungsi.
