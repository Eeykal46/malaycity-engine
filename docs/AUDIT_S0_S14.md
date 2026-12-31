# Semakan semula S0 sampai S14 (22 + 23 Dis 2026)

Semua kod SA-MP dari S0 dibaca semula dan dibanding dengan: SA-MP PC 0.3.7 (nota bongkar `ghosty2004/sa-engine`, 384 tampalan
GTA), source R5 (`dashr9230`), client Android MALAYCITY lama (81 ujian telefon), open.mp, dan source GTA 2.10 sendiri.
Kolum **Baiki** = apa yang dibuat. Semua belum diuji di telefon (ujian sekali bila semua fasa siap). Apa nak tengok di
telefon: `source/samp/test/S14D_SEMAKAN_PANDUAN.md`. Pintu: `source/doors/README.md` #54 sampai #137.

## 1. Besar (nampak jelas masa main)

| Masalah | Kesan | Baiki |
|---|---|---|
| Ped pemain lain diberi bendera kalis rosak | Kita tembak / tumbuk orang, `OnPlayerGiveDamage` **tak pernah** dihantar (GTA pulang sebelum pintu #38). CI tak nampak sebab game palsu panggil pintu terus | Bendera dibuang; nyawa ped dia tetap ikut server (pintu #38 pulang 1) |
| Pemain lain tak melompat / memanjat | Ped meluncur atas tanah masa dia lompat | `KEY_JUMP` baru ditekan = lompat GTA sebenar (`CTaskComplexJump`) |
| Pemain lain jatuh, payung terjun, berenang | Ped tersentak setiap 3 m | Laju ikut sync di udara + dalam air |
| Ped pemain lain ada akal GTA | Lari dari tembakan, elak kereta, jalan keliling dinding, lawan kedudukan server | Otak kosong + pintu `CEventGroup::Add` |
| Pemain lain masuk air dalam = **mati lemas** di skrin kita (bendera ped biasa), atau terapung tegak | Mayat palsu di laut, dia sebenarnya masih berenang | Dia berenang macam pemain: gaya dada, laju, menyelam (badan condong), lompat keluar (pintu #131, #132) |
| Pemain lain tak boleh panjat tembok, pagar, dermaga | Dia "terbang" naik dengan animasi jatuh | Panjat GTA sebenar ikut kekunci + kedudukan dia (pintu #133, #134, #136) |
| Pemain lain menembak **tanpa henti semasa isi semula**; animasi + bunyi isi semula tiada | Server yang matikan lag compensation: peluru percuma yang kena kita. Keadaan senjata dalam aim sync (203) dibaca tapi tak pernah dipakai | Klip dikira setiap tembakan macam ped SA-MP PC, isi semula ikut paket dia |
| Pisau dari belakang (stealth kill) pada kita tak pernah jadi | Kita kebal; server yang kenal tikaman tak dapat rosak 0.0 | Dikira macam PC, RPC 115 pisau 0.0 dihantar |
| Tembak dari jarak kurang 1 m = 49.5 rosak, katana boleh bunuh terus | Rosak kritikal GTA untuk ped biasa | Dimatikan untuk semua pemain (sama PC) |
| Hon pemain lain, enjin heli + kapal terbang dia senyap | GTA hanya bunyikan untuk "pemain" | Pintu #118, #119 |
| Heli pemain lain yang terbakar | Melepas letupan roket rawak, tak meletup masa terhempas | Pintu #120 |
| Orang dalam kereta hilang lebih 16 sampai 25 m | Kereta nampak bergerak sendiri | Pintu #123 |
| Skil senjata pemain sendiri 0 | Tembak perlahan, peluru berserak, tiada pistol berkembar | Semua stat ditahan macam SA-MP (skil 1000 lalai / ikut `SetPlayerSkillLevel`) |
| Nyawa penuh 125 | Hidup semula dan pickup hati beri 125 HP (server anggap curang), bar HUD 80% | Pintu `CPlayerInfo::Process`: 100 |
| Berjalan sambil bidik mustahil lebih 35 FPS | Watak kaku masa bidik di iPhone (60 FPS) | Langkah kecil tak dibulatkan ke 0 |
| Kenderaan dicipta sebelum tanah dimuat | Kereta parkir atas peta server / tempat jauh jatuh ke bawah tanah | Dibeku sampai kolisi di bawahnya ada (sama PC) |
| Enjin mati (`SetVehicleParamsEx`) masih boleh dipandu | Motosikal, bot dan heli bergerak walau enjin mati; server `/engine` nampak kau bergerak tanpa enjin | Pedal dibaca 0 oleh GTA, nilai sebenar tetap dihantar dalam sync |
| Semakan tanah tak kira objek server | Turun kereta atas jambatan / bumbung server = jatuh ke bawah, `SetPlayerPosFindZ` letak bawah lantai | Pintu `ProcessVerticalLine` (PC hook tempat sama) |
| Kapal terbang, heli dan bot pemain lain "mati" | Tiada baling-baling, bunyi enjin, roda pendarat, asap | Enjin, permukaan kawalan, gear dan asap ikut sync dia |
| Memori model 50 MB, 1500 entiti | Objek server + kenderaan hilang timbul, tersekat | Ikut RAM telefon (128 sampai 512 MB), 12000 entiti |
| Pool `VehicleStruct` 50 | Lebih 50 jenis kenderaan dimuat = crash | 512 |
| Senarai lukis 1000 tanpa semak had, penimbal lukis 1 MB | Peta server padat = memori rosak / crash rawak | 20000 entiti, 16 MB |
| TextDraw panjang (> 400 aksara) | Penimbal huruf GTA rosak = crash masa panel maklumat server keluar | Penimbal 4096 |
| Papan jalan GTA yang dibuat / dibuang server | Crash penunjuk NULL | Pintu `RenderRoadsignAtomic` |
| Giliran paket antara thread rangkaian dan thread game (RakNet lama) cuma selamat untuk CPU PC | Di CPU ARM (iPhone + Android) thread game boleh baca penunjuk paket sebelum isinya sampai = crash rawak lepas main lama | `std::atomic` ganti `volatile`; ThreadSanitizer: 32 amaran jadi 0 |
| Paket rosak / server nakal (RakNet lama) | Tulis luar memori (paket pecah, panjang RPC melimpah) = crash, dan lubang keselamatan client SA-MP lama; julat ack 0 sampai 65535 = gelung tak tamat | Panjang + ruang disemak; ujian fuzz lebih 600 ribu input selepas dibaiki, tiada masalah |

## 2. Pemain dan senjata

| Masalah | Baiki |
|---|---|
| Semua skin jalan macam CJ walau server tak guna `UsePlayerPedAnims` | Gaya jalan ikut skin (pintu `ProcessAnimGroups`) |
| Kepala watak tak ikut kamera (kita dan pemain lain) | Ditambah macam PC, `/headmove` untuk mati / hidup |
| Arah serakan peluru tetap | Rawak macam PC |
| Api muncung hilang pada peluru terakhir klip | Dibetulkan |
| Crosshair skrin lebar lebih tinggi dari tempat peluru kena | Titik bidik dikira ikut nisbah skrin |
| Tembak kawan sepasukan: server tak dapat tahu | RPC 115 tetap dihantar, rosak dibatalkan (sama PC) |
| Kena langgar masa berdiri atas kenderaan / objek bergerak | Rosak palsu ditapis (sama PC) |
| Skrin gelap bila mati | `CCamera::Fade` mati lepas spawn pertama (sama PC) |
| Peta dimuat semula setiap kali mati (tersekat) | `DeleteRwObjectsAfterDeath` mati (sama PC) |
| Tukar skin masa animasi main: penunjuk animasi berjuntai | Animasi dipindah ke model baru (cara GTA) |
| Skin yang tak dipakai lagi kekal dalam memori | Dilepaskan |
| `TogglePlayerControllable(1)` tak bersihkan animasi | Task dibersihkan (sama PC) |
| `SetPlayerArmedWeapon` dalam kenderaan tiada kesan | Ditukar terus (sama PC, untuk halang drive-by) |
| Spawn / mati: aksi khas, gari dan mabuk kekal | Dibersihkan (sama PC) |
| Mabuk: memandu tiada kesan, HUD kekal masa mabuk teruk | Stereng goyang bila tahap > 2000; HUD + radar hilang bila > 5000 |
| Server mula semula (`gmx`) / sambung semula: duit lama kekal | Duit + armor 0 dulu macam PC (kalau tak, HUD tunjuk jumlah berganda) |
| Pilih kelas bermula walau dialog log masuk terbuka | Tunggu dialog dijawab |
| Server yang guna dialog log masuk + `SetSpawnInfo` + `SpawnPlayer` (tanpa pilih kelas): lepas mati kali pertama keluar skrin pilih kelas | ~~Terus spawn semula (PC: cukup ada maklumat spawn)~~ **Salah, dibetulkan 31 Dis**: kod mesin samp.dll R5 (0x10007d8b) spawn semula hanya kalau server pernah menjawab RequestClass "boleh". Tanpa jawapan tu PC memang ke pilih kelas dulu, dan skrip server yang spawn |
| Pernah lemas sekali = semua kematian lepas tu dilapor "lemas" (`OnPlayerDeath` sebab 53) | Punca mati dikosongkan setiap spawn |
| Cangkung tak dihantar sebagai kekunci: `KEY_CROUCH` tak sampai ke skrip server, pemain PC tak nampak kita cangkung | Denyut 200 ms setiap kali cangkung bertukar (client lama 22 Okt) |
| Kekunci lari (`KEY_SPRINT`) cuma dihantar bila betul-betul memecut; semasa animasi butang lari + tumbuk hilang, jadi "tekan SPACE untuk berhenti" tak boleh | Butang ditekan = kekunci; kedua-dua butang kekal di skrin selagi animasi server main |
| Butang masuk kereta tak dikira `KEY_SECONDARY_ATTACK` | Dikira (sama PC) |
| Bergari: lompat + tumbuk pun disekat; angkat barang: cangkung tak disekat | Bergari sekat pecut + senjata sahaja, angkat barang sekat pecut + lompat + cangkung (sama PC) |
| `OnPlayerRequestClass` pulang 0 (belum log masuk): butang SPAWN masih boleh minta spawn | Butang tunggu server benarkan kelas (sama PC) |
| Butang SPAWN ditekan dua kali = dua permintaan | Sekali sampai server jawab (3 saat) |
| Tumbukan pemain lain: gerak AI rawak, kekuatan salah, tiada tumbukan sambil lari, tendangan, gaya khas, tangkis, gergaji ditahan | Ikut kekunci dia dan peraturan pemain (pintu #129) |
| Shotgun / Deagle kena dada, atau kereta sentuh perlahan = pemain lain terjatuh; setiap peluru mula semula animasi sakit | Macam pemain GTA: tak jatuh, ada selang (pintu #124, #125) |
| Letupan melempar pemain lain | Kalis letupan (sama PC, nyawa dia dikira di game dia) |
| Tembakan pemain lain pecahkan tayar kereta secara rawak dan terpesong rawak | Ketepatan 100, tayar hanya bila kena tayar (pintu #127) |
| Pemain lain terbakar 7 sampai 8 saat, air tak padamkan | 2.3 saat, padam dalam air (pintu #137) |
| Pemain lain mendarat berat bila lompat sambil lari, pusing badan lambat, suara tak ikut skin | Dibetulkan (pintu #135) |
| Pemain lain yang lag berjalan di tempat | Berdiri selepas 1 saat tanpa paket |
| Pemain lain boleh lompat sambil bidik / pegang senjata berat | Tak boleh (sama pemain) |
| Renang laju, menyelam dan lompat keluar air kita tak dihantar sebagai kekunci | Dihantar: kawan nampak kita menyelam |
| Angkat TV / perabot rumah GTA | Dimatikan |
| `ApplyAnimation` pustaka SEX | Diabai (sama PC) |
| `SetPlayerName` gagal tukar nama pemain lain | Hanya bila server kata berjaya |
| Bot server (`ConnectNPC`): ada nama atas kepala, kena tembak ada kesan, kereta dia boleh dirampas, terbakar | Tiada nama, tiada reaksi, tak boleh dirampas, kalis api + letupan (sama PC) |

## 3. Kenderaan

| Masalah | Baiki |
|---|---|
| Kekunci pecut / brek dalam kapal terbang, heli dan bot tak pernah dihantar | Dibaca dari pad GTA, sync 200 lengkap |
| Condong motosikal ikut animasi penunggang | Ikut sudut motosikal, dua hala |
| Treler pemain lain tercabut sebab sync lambat | Hanya pemandu dia / server boleh lepas |
| Keretapi terkeluar landasan | Laju dihad macam PC |
| Kenderaan RC: pemandu nampak berdiri, RPC 154 palsu | Pemandu disorok, tiada 154 |
| Setiap telefon yang nampak kereta musnah lapor `OnVehicleDeath` | Hanya pemandu terakhir (sama PC) |
| Mati masa memandu: server simpan kedudukan lama | Satu sync terakhir dihantar |
| Heli abaikan `SetGravity` | Ikut server |
| Fizik 60 FPS: geseran gelek, redaman pusing, burnout, badan kereta goyang, Skimmer, pancutan air | Didarab masa frame |
| Lampu belakang kiri ikut kerosakan lampu kanan | Dibetulkan |
| Basikal terbakar; Pay 'n' Spray tolak sesetengah kenderaan; kereta kotor | Macam PC |
| Pemain bergari / angkat barang boleh jadi pemandu | Kerusi penumpang sahaja (sama PC) |
| Titik radar kenderaan kosong dekat (200 m) tiada | Ditambah |
| Pemain lain pandu heli: kipas tak mula perlahan, tiada habuk + angin, bilah tak kena orang | Macam pemain (pintu #121) |
| Roda depan dia pusing penuh masa laju; tangan tak ikut stereng; penunggang tak condong ke depan | Dibetulkan (pintu #122, #130) |
| Forklift, jentolak, dumper, Packer, lori simen, Andromada, lori tunda, traktor: bahagian bergerak pemain lain kaku | Ikut sync dia |
| Senjata heli / kapal terbang pemain lain: sebaran salah | Macam pemain |
| Lengan orang jalanan keluar tingkap kereta pemain lain | Dibuang (pintu #126) |
| Combine Harvester buang ped pemain lain dari dunia | Diabai (pintu #128) |

## 4. Dunia, objek, cuaca

| Masalah | Baiki |
|---|---|
| Objek / kenderaan / pemain luar 3000 m hilang, peluru sniper terhenti, pickup tak nampak dari jauh | Had dilonggarkan macam PC |
| Peta objek ada tompok gelap | Objek server guna kecerahan tempat pemain |
| Tekstur bergerak (papan tanda, air terjun) hitam / kaku | Animasi UV dihidupkan |
| Kesan api yang sudah dibuang dibaca oleh audio | Disemak dulu (boleh crash) |
| Lampu isyarat lain warna untuk setiap pemain, mentol tak bercahaya | Ikut jam server, cahaya dilukis |
| `SetWeather` 23 sampai 255 (langit khas server) | Warna sama macam PC (jadual cuaca dibina macam memori PC) |
| `AttachObjectToObject` SyncRotation 0 | Objek kekal arah sendiri |
| `SetObjectMaterial` model 0 dan -1 | 0 = tak nampak, -1 = tekstur asal kekal |
| Teks bahan: huruf kecil (x 0.75), latar separa lut sinar, tepi huruf gelap | Saiz penuh, latar penuh, tepi bersih (sama PC) |
| Senarai lut sinar 200 | 1000 (kaca / pagar tak hilang) |
| Pool task 1524 / event 456 | 6000 / 1000 (ped pemain lain guna task GTA penuh) |

## 5. Rangkaian, teks, UI

| Masalah | Baiki |
|---|---|
| Paket diterima 30 kali sesaat | Setiap frame |
| Chat: baris baru, tab dan `~k~` kekunci keluar mentah | Jadi ruang / nama butang |
| Gelembung chat: baris baru tak jalan, warna server separa lut sinar | Dibetulkan |
| Huruf é ç ñ ü € jadi kosong dalam nama / gelembung | Fon cp1252 penuh |
| Dialog senarai: tab berturut dalam tajuk buat lajur kosong | Digabung |
| `SetPlayerHealth` / `SetPlayerArmour` 1000000 atau infiniti (cara biasa skrip buat "kebal") diabai; `SetVehicleHealth` infiniti jadi 1000 | Diterima (sama PC) |
| Kedudukan mengarut dari skrip (contoh 1e30) buat gelung sektor dunia GTA tak tamat = game beku | Dihadkan 100 km; bukan nombor = diabai |
| TextDraw dengan koordinat mengarut: kotak sentuhan tak tentu | Dihadkan |
| Editor objek: buka editor lain / mod pilih tak batalkan yang lama | Jawapan 0 dihantar, mod saling tutup, `MoveObject` tunggu (sama PC) |

## 6. Sisa GTA seorang pemain yang dimatikan (S14d, pintu #54 sampai #68)

Trafik + keretapi rawak + kapal terbang + ambulans / bomba, kereta parkir peta, pejalan kaki, orang dalam kedai / rumah,
hadiah kenderaan khas (shotgun polis, duit teksi, armor Enforcer, kayu golf), kotak bantuan GTA, tulisan "Wasted", lapar,
animasi bosan, bunyi tembakan jauh Los Santos, cheat papan kekunci. Duit $100 bila mati kekal (sama PC).

## 7. Dilihat, sengaja tak diubah

| Benda | Sebab |
|---|---|
| Rumput, matahari / bulan, bayang masa nyata, legenda peta | Lukisan asal GTA mudah alih, bukan SA-MP |
| Bidik automatik (lock-on) | Kawalan sentuh perlukan; PC guna tetikus |
| Zum radar masa penumpang, skil senjata pemain lain | Tak nampak pada orang lain, tiada kesan server |
| `SpawnPlayer` tak tukar nyawa, dialog kosong tetap keluar, mesej 145 sampai 255 aksara keluar | Sama / lebih baik daripada PC, server tak terjejas |
| Nametag di sebalik dinding | Ikut tetapan server (`ShowNameTags` + LOS); PC sentiasa semak |
| Warna ikon peta bawah 4000, saiz teks bahan yang salah | Nilai yang server biasa tak hantar; dilukis paling hampir |
| RPC mentah 64, 92, 98, 102, 125, 150, 151 | Tiada fungsi PAWN yang hantar |
| Gaya BMX lompat + pecut berdiri, animasi terjun masa mula menyelam, jeritan masa terbakar | Hiasan sahaja, kedudukan tetap ikut sync |
| Badan pemain lain tersorok bila kamera betul-betul di dalam dia; pemain lain tak menolak kereta parkir | Cara GTA; kereta parkir ikut sync kenderaan kosong |
| Gaya khas kita (ketik dua kali) tak dihantar sebagai kekunci masuk kereta | Ketikan laju akan buka "masuk" di server; rosak tetap dikira dari `KEY_FIRE` |
| Ikon AFK, kekunci F4 (pilih kelas lepas mati), simpan `/headmove` | S19 / S20 (`docs/SAMP_TERTINGGAL.md` bahagian G) |
| RPC lain yang belum ada | Milik S15 (17, 36, 58, 85, 108, 120, 121), S16 (81, 82, 124, 126, 127, 170), S17 (16, 33, 41, 42, 112), S18 (76 sampai 78, 171 sampai 178) |

## 8. Cara disemak

- Semua fail jambatan dan semua fail GTA bertampal compile arm64; empat program luar talian lulus; ujian penuh dengan
  server open.mp dalam CI; build iOS dalam CI (unit gagal 0).
- **Ujian fuzz** baru (`tools/fuzz_check`, juga dalam CI): RPC, paket, mesej mcui, sentuhan dan perbuatan pemain rawak ke
  teras dengan AddressSanitizer + UndefinedBehaviorSanitizer (lebih 700 ribu urutan). Disemak juga: setiap JSON ke mcui
  sah, setiap paket sync yang keluar betul saiz + nombornya, tiada nombor rosak sampai ke GTA. RakNet: datagram rawak.
- mcui sebenar dalam Chrome terima setiap mesej ujian tu + teks HTML dalam setiap medan teks: tiada ralat JavaScript, tiada
  teks server jadi HTML / skrip; 3000 mesej setiap jenis tak buat halaman membesar.
- Client dibina dengan ThreadSanitizer dan AddressSanitizer lawan server open.mp (`samp_test.yml` input `sanitize`).
- clang static analyzer + clang-tidy (corak bug) pada semua teras + jambatan: tiada masalah sebenar.
- Cuaca: 39 baris nombor dibanding dengan pengiraan bebas pada `timecyc.dat` SA-MP. Nametag, gelembung dan teks bahan:
  gambar dilihat sendiri.
- Nota ukuran client PC 0.3.7 asal semasa berjalan ("MEASURED", tembakan, mati, projektil, kamera, animasi, kenderaan) dan
  senarai ciri hidup samp.dll dibaca habis dan dibanding satu-satu: yang belum ada semuanya milik S15 sampai S20.
- **Belum**: ujian lawan server SA-MP asal 0.3.7-R2. CI guna open.mp sahaja.
- **Belum**: telefon. Fizik, bunyi, lukisan dan gerak ped cuma boleh disahkan masa main.
