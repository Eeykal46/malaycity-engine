# Apa yang seorang pemain buat, dan adakah orang lain nampak

Dibuat 1 Jan 2027 atas pesanan dia (17:44, 17:57, 18:01, 20:31): "apa saja buat semua nampak semua platform", "kau check semua pasal sync yang other player
tak nampak", "pemain A buka pintu kereta pastu tak jadi buka pintu ... check yang lain sama".

**Cara diuji.** `tools/gta_harness/two_phones`: dua client penuh atas kod GTA sebenar, disambung dengan server palsu. Ali membuat sesuatu, dan setiap frame skrin Bob
dibanding dengan skrin Ali sendiri: tempat, arah, animasi, kaki, kepala, tangan, senjata, tembakan, tayar, pedal, pintu, bahagian kereta, api, asap. 118 babak atas
9 talian: wifi 62 / 30 / 125 FPS, 40 pemain, 4G, 4G teruk, dan pemain SA-MP PC asal. Kod yang sama dibina untuk iPhone, Android 32-bit, Android 64-bit dan PC.

Tanda: **S** = sama di skrin orang lain (babak `two_phones`); **U** = ada ujian lain yang disebut; **T** = ditulis, belum boleh dibuktikan dalam ujian ni; **P** = macam SA-MP PC asal:
setiap telefon mengiranya sendiri. Apa yang dulu salah: `docs/SAMP_TERTINGGAL.md` J1-J135.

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
| Batuk dalam gas, disembur, badan terbakar (molotov, pelontar api) | S |
| Gaya memegang AK, shotgun, minigun, bazuka, bat dan gergaji semasa berjalan (server dengan gaya jalan CJ) | T |
| Berdiri dan berjalan atas kereta yang bergerak, objek yang bergerak, objek yang telefon lain tak terima | S |
| Keluar dari app semasa bermain | S: dia berhenti; animasinya sendiri berhenti di telefonnya |

## Air dan udara

| Perbuatan | Keadaan |
|---|---|
| Terapung, renang gaya bebas dan gaya dada, laju, selam, meluncur, naik semula, lompat keluar | S |
| Jetpack: jalan, naik, terapung, turun, ke sisi, tembak dari udara, buang di udara | S |
| Payung terjun: jatuh bebas, buka, terbang, mendarat | U fasa S9 `/s9i` (paketnya), `parachute_check` (pemain sendiri dengan skrip telefon sebenar). Belum dibanding dua skrin |

## Senjata

| Perbuatan | Keadaan |
|---|---|
| Tukar senjata, bidik, bidik sekejap dan batal, turunkan, bidik sambil jalan, kunci sasaran | S |
| Tembak: pistol, shotgun, SMG, M4 / AK, rifle, sniper, minigun, pelancar roket, pelontar api, penyembur, pemadam api | S |
| Tembak tanpa membidik (pemain PC) | S |
| Balingan: grenade, gas, molotov, satchel dan alat letupnya | S |
| Kaca mata malam / haba, kamera gambar | S |
| Tembak dari tingkap kereta, sebagai penumpang dan pemandu | S |
| Senjata diambil server semasa membidik | S |

## Kenderaan

| Perbuatan | Keadaan |
|---|---|
| Berjalan ke pintu, buka, duduk, tutup; sebagai pemandu dan penumpang; kereta, lori, helikopter, kapal terbang, motosikal, basikal | S |
| **Batal**: sebelum sampai, semasa membuka, selepas terbuka, semasa masuk, semasa menutup, sebagai penumpang; dibekukan, dipindahkan, atau dihentikan server di tengah jalan | S |
| Dikeluarkan server (`RemovePlayerFromVehicle`), turun dan terus naik semula, naik dari pintu yang dihalang orang | S |
| Tarik pemandu keluar, kemudian pergi begitu sahaja; rebut pintu yang sama; kereta dipandu pergi semasa pintunya dipegang | S |
| Kereta terkunci, juga yang terkunci untuk sesetengah orang sahaja | S |
| Turun, turun dan terus lari (pintu terbuka), lompat keluar semasa bergerak, lari dari kereta terbakar | S |
| Pandu: stereng, tangan pemandu, gas, brek, lampu brek, undur, brek tangan, hon | S |
| Butang brek tayar pusing (burnout), tayar terkunci, tayar tergelincir | S |
| Motosikal: condong, angkat tayar, jatuh, angkat motosikal yang tumbang; basikal: kayuh, lompat | S |
| Kereta rosak: bumper, bonet, but, pintu (terbuka, terhayun, penyok, tercabut), cermin depan, lampu, panel, tayar pecah | S |
| Asap enjin, api enjin, letupan, roda yang tercabut | S |
| Nitro, hidraulik, siren, warna, paintjob, alat ganti | U fasa S8 dan S9 (`samp_test`), `vehicle_check` |
| Rampa Packer dan Andromada, garpu forklift, jentolak, dumper, cangkuk lori tunda, treler | S treler, U `vehicle_check` |
| Keretapi, helikopter, kapal terbang (gear, muncung Hydra, asap), bot dan buihnya | S, U `vehicle_check` |
| Senjata Hunter, Hydra, Seasparrow, Rustler, Rhino, semburan lori bomba dan SWAT | U `shot_check` |
| Kereta kosong ditolak, kereta yang ditinggalkan, kereta yang ada penumpang tanpa pemandu | S |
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
| Dua orang menekan butang naik pada pintu yang sama dalam saat yang sama, di talian teruk | server memilih; seorang daripada mereka nampak dirinya masuk sekejap, kemudian berdiri di luar |
