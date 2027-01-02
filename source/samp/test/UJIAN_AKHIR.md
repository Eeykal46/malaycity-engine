# Ujian akhir SA-MP asli di server awam (semua fasa S0 sampai S20)

Keputusan user 16 Dis 2026: uji telefon **sekali** bila semua fasa siap, di server SA-MP awam yang besar. Semua kod dah lulus CI, tapi
belum pernah jalan di telefon lawan server. Beri user **satu langkah setiap mesej**, tunggu dia jawab.

## Sebelum mula

1. User minta IPA dulu. Beri IPA dari run iOS terakhir (artifact `MalayCity-ipa`), pasang guna ESign macam biasa.
2. (Kalau dah lebih sebulan dari 23 Dis 2026) kemas kini akar sijil + Mbed TLS dulu: `docs/SAMP_TERTINGGAL.md` bahagian H.
3. Data di hosting lengkap sejak 27 Dis (bunyi misi + radio polis `SCRIPT.osw`, ikon kill feed `samp/fonts/gtaweap3.ttf`). Data ditukar lagi = jalankan workflow
   "Hosting check" dulu. Tak wajib: `arial.ttf`, `impact.ttf`, `webdings.ttf`, `wingding.ttf` dalam `samp/fonts/` (tulisan + ikon pada objek).

## Pilih server

Senarai server: https://www.open.mp/servers . Cari yang ramai, versi **0.3.7** (bukan 0.3.DL sahaja), tanpa kata laluan. Elok dua jenis: satu roleplay
(dialog daftar, textdraw, pekerjaan) dan satu deathmatch / stunt (tembak, kenderaan). Server yang sekat pemain mobile akan tolak atau
tendang kita: tukar server lain, itu bukan pepijat.

## Langkah

| # | Buat | Patut nampak |
|---|---|---|
| 1 | Launcher > gear > **SA-MP** > Server Address: taip `IP:port`, Done (23 Dis: `play.uifserver.net:7776`) | `SERVER SAVED`; skrin utama tunjuk bilangan pemain server tu |
| 2 | PLAY | skrin muat cip M (wayar menyala satu-satu, logo M penuh dari bawah) → terus ke game bila bersambung, `Connected`, chat server keluar. Server lambat (lebih 6 saat) atau ada masalah: skrin muat tutup dan pulau tunjuk `Connecting to server…` atau sebabnya |
| 3 | Pilih kelas / isi dialog daftar | huruf jelas, butang OK jalan, papan kekunci tak tutup kotak |
| 4 | Jalan, lompat, chat | 60 FPS, pemain lain jalan licin, nama + nyawa di atas kepala |
| 5 | Naik kereta sebagai pemandu, kemudian penumpang (butang ikon kerusi, PC: G) | pintu, enjin, pemain lain nampak kita |
| 6 | Tembak, kena tembak, mati | nyawa turun betul, kill feed, spawn semula |
| 7 | Rayau 10 minit | pickup, checkpoint, ikon peta, zon geng, teks 3D, bangunan tambahan server, muzik login |
| 8 | Tekan Home 30 saat, buka semula | sambung semula sendiri |
| 9 | Main 30 minit | tiada crash, telefon tak terlalu panas |

## Bila ada masalah

Minta user hantar dari Files > On My iPhone > MALAYCITY: `log.txt`, `SAMP/chatlog.txt`, dan `crash.txt` kalau ada (`CRASH_PANDUAN.md`). Tambah nama
server + gambar skrin. Untuk asingkan punca: benda yang sama pada server ujian kita (`/sNN` fasa berkenaan), kemudian SA-MP Client OFF
(`docs/PELAN_FASA.md` "Cara asingkan bug").

## Keputusan setakat ni

| Bila | App | Apa jadi | Punca + pembetulan |
|---|---|---|---|
| 23 Dis 23:05 | build 154, `play.uifserver.net:7776` | Sambung OK, chat + kill feed jalan. Crash masa server cipta keretapi | GTA buang model gerabak dari memori semasa keretapi dibina. `model_gta.cpp` pegang model sampai entiti siap (`9865765`) |
| 23 Dis 23:09 | build 154 | **Skrin hitam** (UI kita nampak, gambar GTA tidak) + crash masa melukis | Objek tulang pemain dipadam semasa GTA melukis: kini hujung `CGame::Process` sahaja (pintu #46) |
| 23 Dis 23:28 | build 154, rakaman skrin | Gambar hilang tepat pada frame pertama yang guna cara papar baru S20 (`presentRenderbuffer:afterMinimumDuration:`); HUD GTA pun hitam, jadi bukan pudar | Papar biasa SDL dipakai balik. **Belum disahkan di telefon.** Log baru tulis sendiri: `picture: 14 of 15 points lit` atau `BLACK, 0 of 15` |
| 24 Dis 03:03 | build 162 (`e4f971c`) | **Gambar keluar** (`picture: 15 of 15 points lit`), 60 FPS, memori ≤ 378 MB, tiada crash dalam 3 kali main (log dia 04:27). Pilih kelas, spawn, kenderaan, tembak, textdraw, objek, label 3D jalan | Selain di atas: teks chat 1.6 kali terlalu besar, butang GTA + launcher di bawah takuk |
| 24 Dis 04:27 | build 162 | Titik pemain di radar kuning / merah, bukan warna dia. Putus bila app ditinggalkan. Nak kenderaan macam Thunder SAMP (Packer, asap pesawat, berdiri atas kereta) | Semua dibaiki (`3919ead` sampai `66cdfdd`), senarai: `docs/SAMP_TERTINGGAL.md` J |
| 24 Dis 07:00 | build 169 (`66cdfdd`) diberi | tunggu jawapan user | |
| 24 Dis 11:35 | build 170 (`bbf14ef`) diberi: 169 + pembaikan crash (`docs/KAJIAN_BUG.md`) | belum dicuba: log 25 Dis masih build 162 | |
| 25 Dis 10:56 | **build 162** (lima log) | Kenderaan pemain lain melompat, satu motosikal hilang (`nan m away`), kereta berkelip | Log dari app lama. Semua diulang + dibaiki, `docs/SAMP_TERTINGGAL.md` J18-J27 (`29f650c`) |
| 25 Dis 13:02 | build 171 (`29f650c`) diberi | dicuba 21:21 | |
| 25 Dis 21:21 | **build 171** (log + 2 rakaman skrin, `play.uifserver.net:7776`) | 12 minit, 60 FPS, tiada crash, tiada `is broken`. **Payung terjun tak boleh dibuka.** Bulatan merah mengembang keliling setiap pemain di peta menu jeda | Dua-dua dibaiki, sekali dengan butang yang terlindung: `docs/SAMP_TERTINGGAL.md` J28-J32 (`8ae3987`) |
| 25 Dis malam | build 173 (`8ae3987`) diberi | tunggu jawapan user | |

Nombor app seterusnya dan jawapan user: tambah baris di sini.

## Pusingan 7: apa yang patut dicuba dalam build 2 Jan 2027 (Android + iPhone + PC)

Kebanyakannya perlu **dua telefon** (atau telefon + PC) di server yang sama. Yang di bawah (pusingan 6) ada juga dalam build ni.

| # | Buat | Patut nampak |
|---|---|---|
| 1 | Kawan pegang M4, sniper atau minigun: bidik ke kau, pusing, lepas | Senjata diangkat dan menghala ke kau; berhenti membidik sebaik dia lepas. Dulu kekal membidik sesaat, sniper dan minigun tak pernah diangkat |
| 2 | Kawan lompat keluar dari kereta laju; kau rampas kereta dia; kawan tutup app semasa memandu | Lompatan nampak, dia tak "melekat" dalam kereta, dan keretanya berhenti. Dulu berjalan sendiri |
| 3 | Server ujian satu klik (zip baru): `/keys field`, kemudian `/keys walls` | Kiri ke kanan: dinding asal, merah, dua corak yang sama, hijau, biru bertulis MALAYCITY, dinding gelap asal dan merah. Tiada yang hitam, tiada yang hilang |
| 4 | Server dengan kotak TextDraw (log masuk, meter kereta, inventori): main 20 minit, keluar masuk interior | Kotak dan gambarnya kekal. Dulu kadang-kadang hilang. Butang yang tertutup oleh tulisan chat pun boleh ditekan (dulu kotak chat yang terbuka) |
| 5 | Arahan angkat tangan server (atau `/keys action 10` dalam server ujian) di sebelah kereta; minta orang langgar kau | Tangan kekal di atas di dua-dua skrin |
| 6 | Telefon di telinga (arahan server), berjalan, kemudian naik kereta | Berjalan macam biasa sambil menelefon; hilang bila naik, di dua-dua skrin |
| 7 | Bengkel mod (Transfender) di server yang ada sistem kereta sendiri | Kalau server menarik kau keluar: gambar dan kawalan kekal, dan bengkel boleh dimasuki lagi |
| 8 | Main sejam, kemudian baca `status:` yang akhir dalam log | `memory` tak terus naik |

**Semua orang nampak yang sama** (pesanan dia 1 Jan 17:44 - 20:31). Kawan buat, kau tengok; kemudian tukar. Kalau ada yang lain: rakam **dua-dua** skrin serentak, dan sebut peranti masing-masing. Senarai penuh: `docs/SYNC_SENARAI.md`.

| # | Kawan buat | Di skrin kau |
|---|---|---|
| 9 | Jalan perlahan, tolak kayu separuh, lari, pecut, kemudian lepas tiba-tiba | Lima cara yang sama; dia menggelongsor sedikit bila berhenti dari pecut |
| 10 | Duduk dan jalan; duduk, bidik dan tolak kayu ke sisi | Jalan sambil duduk; berguling ke sisi |
| 11 | Buka pintu kereta, kemudian lari balik; cuba juga masa dia tengah duduk, dan dari sebelah penumpang | Pintu dan badannya sama macam di skrin dia. Tiada pintu yang terbuka di satu skrin sahaja |
| 12 | Kereta berhenti, tekan butang tayar berpusing; kemudian pandu biasa | Tayar belakang berpusing di tempat; masa pandu biasa tayar bergolek biasa |
| 13 | Naik motosikal, pusing-pusing kamera; sebagai penumpang juga | Kepala dia ikut |
| 14 | Langgar sampai bumper, bonet dan pintu tercabut; tembak kereta sampai berasap, terbakar dan meletup | Bahagian yang sama tercabut sekali sahaja, asap dan api sama, letupan pada masa yang sama |
| 15 | Berenang, menyelam, naik semula; kemudian jetpack (`/keys action 2` dalam server ujian) | Gaya renang dan arah badan sama; jetpack ada api dan badannya condong |
| 16 | Tembak dari tingkap, ke depan dan ke belakang | Badannya keluar tingkap dan menghala ke arah yang betul |
| 17 | Mati dalam kereta (kau tembak dia semasa dia duduk), mati atas motosikal | Terkulai di kerusi, atau jatuh keluar kalau kereta perlahan: sama macam di skrinnya. Dulu dia muncul di luar |
| 18 | Baling grenade ke kereta dia | Kereta berasap, kemudian meletup pada masa yang sama di dua-dua skrin |
| 19 | Bidik dengan pistol atau Uzi sambil berjalan dan berlari | Dia berjalan dan berlari biasa. Dengan M4 atau AK: melangkah mengiring, di dua-dua skrin |
| 20 | Lompat keluar dari motosikal dan kereta yang bergerak; tarik dia dari motosikalnya | Terguling di tempat yang sama dan bangun pada masa yang sama |
| 21 | Terjun dengan payung | Gaya jatuh bebas, payung terbuka, mendarat |
| 22 | Pandu Rhino, lori bomba atau SWAT: pusing meriam, tembak | Meriam menghala ke tempat yang sama, peluru dan air sampai ke tempat yang sama |
| 23 | Panggil kenderaan yang rupanya dipilih secara rawak: lori 455 dan 578, motosikal 521 dan 581, kereta 439 dan 567 | Muatan, badan dan bumbungnya sama di dua-dua skrin |
| 24 | Kau berdiri di sebelah kereta kosong, kawan tembak kereta itu dengan shotgun dari jauh | Selepas dia berhenti menembak, kereta berdiri di tempat yang sama di dua-dua skrin |

## Pusingan 6: apa yang patut dicuba dalam build 31 Dis (Android + iPhone)

| # | Buat | Patut nampak |
|---|---|---|
| 1 | Server ujian satu klik: spawn, taip `/keys skin 0` | CJ dengan vest putih, jeans dan kasut. Dulu badannya halimunan |
| 2 | Forklift (530) atau lori tunda (525): tekan butang garpu, minta kawan tengok | Garpu naik di dua-dua telefon |
| 3 | Gamepad Bluetooth kalau ada: anak panah kanan / kiri / bawah / atas, R3 | Y, N, H, naik sebagai penumpang, 2. Cara mudah: `/keys` dalam server ujian satu klik, chat tulis nama kekunci |
| 4 | Taip `/s10` dalam server ujian, atau server yang buka profil bila nama diketik: buka senarai pemain, ketik nama sepuluh kali (buka semula setiap kali) | Setiap ketikan jadi. Dulu kadang-kadang tak jadi apa-apa |
| 5 | Berdiri dekat kereta | Satu butang bulat ikon kerusi di kiri butang kereta GTA = naik sebagai penumpang. Tiada lagi panel "Driver seat / Passenger seat" |
| 6 | Server yang bekukan pemain (contoh lepas teleport, menu kedai): `/keys menu 1` dalam server ujian satu klik | Radar dan duit kekal. Dulu hilang |
| 7 | Dialog yang skripnya susun lajur (contoh senarai harga) | Lajur lurus macam di PC |
| 8 | Launcher > Settings > Voice: pilih mikrofon, tekan TEST, cakap 4 saat | Dengar balik suara sendiri. Mikrofon Bluetooth memang tiada dalam senarai: membukanya menukar semua bunyi game jadi kualiti panggilan |
| 9 | FPS Limit 90 atau 120 (telefon yang boleh): naik motor laju, lepas minyak di atas bukit; kemudian helikopter dan bot | Motor turun macam biasa (dulu terapung), helikopter naik dan bot laju sama macam pada 30 FPS |
| 10 | Buka app semasa bercakap telefon, masuk game, tamatkan panggilan | Bunyi game keluar sendiri. Dulu senyap sampai app ditutup |

## Pusingan 5: apa yang patut dicuba dalam build 174

Semua yang dalam pusingan 4 ada juga dalam build ni; payung terjun (pusingan 4 #1) belum dijawab.

| # | Buat | Patut nampak |
|---|---|---|
| 1 | Tembak seseorang yang sedang buka pintu kereta (dari dia berhenti di pintu sampai duduk) | Kena: darah / animasi kena, `bullet sync sent ... hit player` dalam log. Dulu peluru tembus |
| 2 | Tembak seseorang yang berdiri atas kereta atau bot yang bergerak | Kena. Dulu tembus |
| 3 | Server open.mp yang ada ghost mode (kalau jumpa): jalan ke arah pemain hantu | Tembus dia; dia tetap nampak membidik dan menembak |

## Pusingan 4: apa yang patut dicuba dalam build 173

Satu langkah setiap mesej, ikut susunan. Yang di bawah (pusingan 3) masih berguna selepas ni.

| # | Buat | Patut nampak |
|---|---|---|
| 1 | Ambil payung terjun (kedai senjata atau arahan server), terjun dari tempat tinggi, tekan **sekali** butang bulat anak panah ke atas di kanan (tempat butang tumbuk) | Payung terbuka, turun perlahan, mendarat tanpa hilang nyawa. Ketik dua kali di mana-mana skrin pun membuka payung |
| 2 | Buka peta (menu jeda) masa ada pemain lain | Titik ikut warna nama dia, tiada bulatan yang mengembang |
| 3 | Pergi ke mesin air (Sprunk) atau meja kasino, kalau server tu ada | Butang bulat keluar di bawah butang kekunci kita, tak terlindung |
| 4 | Taip arahan animasi server (contoh `/dance`) | Butang lari + tumbuk kekal nampak semasa animasi; tekan = berhenti kalau server buat begitu |

## Pusingan 3: apa yang patut dicuba (build 171 ke atas)

**Mula dengan 0.** Log mesti tulis build 171 atau lebih baru.

| # | Buat | Patut nampak |
|---|---|---|
| 0 | Main 5-10 minit dekat pemain lain yang memandu, terbang dan berjalan, kemudian hantar `log.txt` | Kenderaan mereka licin, tiada yang melompat atau hilang. Dalam log: `sync, last 10 s: ... 0 jumps`, purata bawah 0.3 m; tiada `is broken` |
| A | Tengok radar dan peta jeda masa ada pemain lain | Titik ikut warna nama dia; pemain jauh titik kecil |
| B | Tekan Home, tunggu 10 saat, buka semula. Ulang dengan 1 minit | 10 saat: terus main. 1 minit: `Connecting…` sekejap, masuk semula sendiri |
| C | Ikut pemain lain berlari, berhenti, berenang | Tiada lompat-lompat, dia berhenti di tempat yang betul |
| D | Berdiri atas bumbung kereta kawan yang bergerak; kawan berdiri atas kereta kau | Tak tergelincir, tak tertinggal di belakang kereta |
| E | Tengok kawan naik dan turun kenderaan, lari terus lepas turun, batal naik | Dia tak melompat ke tempat lain, tak kejar kereta sendiri |
| F | Naik Packer / forklift / Andromada / lori simen: butang hidraulik GTA. Naik Stuntplane / Cropduster: panel kekunci > **2** | Rampa naik turun, asap keluar; kawan nampak sama |
| G | Naik kapal terbang beroda lipat (Shamal, Hydra): kekunci **2** | Roda pendaratan naik / turun |
| H | Tengok bot dan pesawat pemain lain bergerak laju | Licin, tak tersangkut |
| I | Main lama di server yang ramai (30 minit atau lebih) | Tiada crash. Kalau app tertutup sendiri: `crash.txt` |
| J | Kalau ada flamethrower, pemadam api atau tin cat: sembur | Api / buih / cat nampak sepanjang butang ditekan |

Lepas user kata OK: tukar `siap` jadi `diuji` dalam `docs/SENARAI_SAMP.md`, tick `docs/PELAN_FASA.md`.
