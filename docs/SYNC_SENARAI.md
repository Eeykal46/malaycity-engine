# Apa yang seorang pemain buat, dan adakah orang lain nampak

Dibuat 1 Jan 2027 atas pesanan dia (17:44, 17:57, 18:01, 20:31): "apa saja buat semua nampak semua platform", "kau check semua pasal sync yang other player
tak nampak", "pemain A buka pintu kereta pastu tak jadi buka pintu ... check yang lain sama".

**Cara diuji.** `tools/gta_harness/two_phones`: dua client penuh atas kod GTA sebenar, disambung dengan server palsu. Ali membuat sesuatu, dan setiap frame skrin Bob
dibanding dengan skrin Ali sendiri: tempat, arah, animasi, kaki, kepala, tangan, senjata, tembakan, tayar, pedal, pintu, bahagian kereta, api, asap. 177 babak atas
9 talian: wifi 62 / 30 / 125 FPS, 40 pemain, 4G, 4G teruk, dan pemain SA-MP PC asal. Kod yang sama dibina untuk iPhone, Android 32-bit, Android 64-bit dan PC.

Tanda: **S** = sama di skrin orang lain (babak `two_phones`); **U** = ada ujian lain yang disebut; **T** = ditulis, belum boleh dibuktikan dalam ujian ni; **P** = macam SA-MP PC asal:
setiap telefon mengiranya sendiri. Apa yang dulu salah: `docs/SAMP_TERTINGGAL.md` J1-J175.

## Atas kaki

| Perbuatan | Keadaan |
|---|---|
| Berdiri, berpusing, jalan perlahan, separuh jalan separuh lari, lari, pecut, pecut lebih laju dengan ketukan, penat selepas ~1 minit, gelongsor berhenti | S |
| Jalan perlahan dengan kekunci PC (ALT / `KEY_WALK`) | S |
| Duduk, jalan sambil duduk, guling ke sisi, merangkak ke belakang | S |
| Lompat, lompat pagar, panjat tembok rendah dan tinggi, batal panjat | S |
| Jatuh dari tinggi, mendarat, terbaring, bangun | S |
| Kepala ikut kamera; juga dalam kereta, atas motosikal, semasa naik dan turun | S |
| Tumbuk, tendang, tahan, pijak orang yang terbaring, tendang sambil lari, tikam dari belakang: pukulan yang sama pada masa yang sama | S |
| Angkat tangan, telefon, tarian, botol, rokok, air, gari, mengusung, kencing | S |
| Animasi server, dan bila server membatalkannya (`ClearAnimations`) | S |
| Terkena tembakan, tumbukan, letupan; dilanggar kereta; mati dan spawn semula | S |
| Cara mati: ditembak, letupan (badan terpelanting), jatuh dari tinggi, dilanggar, lemas, terbakar | S |
| Gaya gaduh: tinju, kung fu, lutut, pegang dan tendang, siku | S |
| Batuk dalam gas, disembur, badan terbakar (molotov, pelontar api) | S |
| Gaya memegang AK, shotgun, minigun, bazuka, bat dan gergaji semasa berjalan (server dengan gaya jalan CJ) | T |
| Berdiri dan berjalan atas kereta yang bergerak, objek yang bergerak, objek yang telefon lain tak terima | S |
| Keluar dari app semasa bermain | S: dia berhenti; animasinya sendiri berhenti di telefonnya |

## Air dan udara

| Perbuatan | Keadaan |
|---|---|
| Terapung, renang gaya bebas dan gaya dada, laju, selam, meluncur, naik semula, lompat keluar | S |
| Jetpack: jalan, naik, terapung, turun, ke sisi, tembak dari udara, buang di udara | S |
| Payung terjun: jatuh bebas, buka, terbang, mendarat | S (dengan skrip telefon sebenar: di mesin pembangun sahaja, fail game tak masuk repo); CI: `/s9i`, `parachute_check` |
| Jatuh ke dalam air bersama kereta, berenang keluar; naik bot dari air | S |

## Senjata

| Perbuatan | Keadaan |
|---|---|
| Tukar senjata, bidik, bidik sekejap dan batal, turunkan, bidik sambil jalan, kunci sasaran | S |
| Tembak: pistol, shotgun, SMG, M4 / AK, rifle, sniper, minigun, pelancar roket, pelontar api, penyembur, pemadam api | S |
| Tembak tanpa membidik (pemain PC) | S |
| Berjalan dan berlari sambil membidik pistol, Uzi, Tec-9, sawn-off; dua senjata di tangan | S |
| Mengisi semula peluru: bermula dan tamat pada masa yang sama | S |
| Balingan: grenade, gas, molotov, satchel dan alat letupnya | S |
| Kaca mata malam / haba, kamera gambar | S |
| Tembak dari tingkap kereta, sebagai penumpang dan pemandu | S |
| Senjata diambil server semasa membidik | S |

## Kenderaan

| Perbuatan | Keadaan |
|---|---|
| Berjalan ke pintu, buka, duduk, tutup; sebagai pemandu dan penumpang; kereta, lori, helikopter, kapal terbang, motosikal, basikal | S |
| **Batal**: sebelum sampai, semasa membuka, selepas terbuka, semasa masuk, semasa menutup, sebagai penumpang; dibekukan, dipindahkan, dipukul atau dihentikan server di tengah jalan; bertukar fikiran antara tempat pemandu dan penumpang | S |
| Dikeluarkan server (`RemovePlayerFromVehicle`), turun dan terus naik semula, naik dari pintu yang dihalang orang | S |
| Dua orang naik ke kerusi yang sama serentak | S: seorang mengalah (bawah) |
| Tarik pemandu keluar, kemudian pergi begitu sahaja; rebut pintu yang sama; kereta dipandu pergi semasa pintunya dipegang | S |
| Kereta terkunci, juga yang terkunci untuk sesetengah orang sahaja | S |
| Naik dari sebelah lain bila pintu pemandu terhalang; naik di sebelah Bob kemudian memandu | S |
| Turun, turun dan terus lari (pintu terbuka), lompat keluar semasa bergerak (pemandu dan penumpang), lari dari kereta terbakar, merangkak keluar dari kereta terbalik | S |
| Mati dalam kereta, atas motosikal, sebagai penumpang; kereta dengan mayat di dalamnya diambil orang lain | S |
| Pandu: stereng, tangan pemandu, gas, brek, lampu brek, undur, brek tangan, hon | S |
| Butang brek tayar pusing (burnout), tayar terkunci, tayar tergelincir | S |
| Motosikal: condong, angkat tayar, jatuh, angkat motosikal yang tumbang; basikal: kayuh, lompat | S |
| Kereta rosak: bumper, bonet, but, pintu (terbuka, terhayun, penyok, tercabut), cermin depan, lampu, panel, tayar pecah | S |
| Asap enjin, api enjin, letupan, roda yang tercabut; kereta di atas bumbungnya; kereta yang nyawanya dihabiskan oleh bom meletup pada masa yang sama | S |
| Nitro, hidraulik, siren polis, hon | S |
| Warna, paintjob, alat ganti; rupa yang GTA pilih secara rawak (kotak lori, bumbung, rak, papan teksi, badan motosikal, warna ketiga / keempat) | U fasa S8 (`samp_test`), `vehicle_check` |
| Rampa Packer, lori tunda, treler | S; Andromada, garpu forklift, jentolak, dumper: U `vehicle_check` |
| Keretapi, helikopter, kapal terbang (gear, muncung Hydra, asap), bot dan buihnya, kereta mainan RC | S, U `vehicle_check` |
| Helikopter terhempas; melompat atau turun dari helikopter yang terapung | S; bangkainya boleh bergolek sampai 3 m lain selepas meletup (tiada siapa menghantar bangkai, PC pun begitu) |
| Meriam Rhino, air lori bomba dan SWAT, roket dan peluru Hunter, roket Hydra | S; Seasparrow, Rustler: U `shot_check` |
| Kereta kosong ditolak atau ditembak, kereta yang ditinggalkan, kereta yang ada penumpang tanpa pemandu | S; kalau ia bergerak di satu skrin sahaja, ia kembali ke tempatnya selepas setengah saat |
| Kotor dan calar | GTA tiada calar; kotoran dimatikan di semua platform (macam SA-MP PC), jadi kereta sentiasa sama bersih |

## Tak disync oleh SA-MP (asal pun begitu)

| Perkara | Keadaan |
|---|---|
| Tiang lampu, pagar, kaca dan tong yang pecah | P: pecah di setiap telefon bila kereta atau peluru pemain tu sampai di situ |
| Api kecil di atas tanah selepas molotov | P: merebak secara rawak di setiap telefon; rosaknya dikira di telefon mangsa |
| Darah, kesan peluru, percikan air | P |
| Kesan tayar atas jalan, habuk tayar | dimatikan di semua platform (pilihan client lama) |
| Radio | P |
| Gas dan brek separuh (gamepad) | paket SA-MP hanya ada ditekan atau tidak; lajunya tetap betul |
| Dua orang menekan butang naik pada pintu yang sama dalam saat yang sama | setiap telefon menunjukkan orangnya sendiri masuk dahulu. Setengah saat selepas duduk: yang nombornya lebih kecil kekal, yang lain beralih ke kerusi kosong atau turun |

## Isyarat antara client kita

Paket SA-MP tiada tempat untuk sebahagian perkara di atas. Client kita menaruhnya dalam medan yang client SA-MP PC tak baca, atau nilai yang PC tak pernah hantar.
Medan kosong = pemain PC, cara lama dipakai. Yang skrip server boleh nampak: bit 15 (32768) dalam `GetPlayerKeys` semasa pemain turun atas perintah server, dan
nyawa kenderaan 1 selama 1 sampai 3 saat sebelum ia meletup.

| Paket | Medan | Isi |
|---|---|---|
| 207 (jalan kaki) | bait "delta" animasi | di air 112 + arah badan; di darat 128 + 1 pintu dibiarkan terbuka + 2 badan terbakar + 4 kaca mata malam; jetpack 192 + keadaan enjin |
| 207 | nombor animasi | animasi badan penuh yang sedang dimainkan (naik kereta, jatuh, bangun, berpusing) |
| 200, 211 (dalam kenderaan) | bit 15 kekunci | dia turun atas perintah server |
| 200 | nombor condong / laju keretapi | 200000 + arah meriam (Rhino, bomba, SWAT); 150000 + keadaan (hidraulik, lampu cari, asap, bahagian bergerak) |
| 200, 209 | nyawa kenderaan | 1 = dihabiskan oleh letupan, sumbunya sedang berjalan; 0 = sudah meletup |
| 207 semasa mati | tempat dan laju | badannya terpelanting ke tempat yang sama |
