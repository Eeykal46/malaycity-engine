// PAWN, source/samp/test/mc_test.pwn, server SA-MP 0.3.7 atau open.mp (pengkompil pawn-lang 3.10.10, include samp-stdlib).
// Gamemode ujian MALAYCITY Engine: satu skrip untuk semua fasa SA-MP (docs/SAMP_FASA.md). Setiap fasa tambah bahagian
// sendiri di bawah tajuk fasanya; panduan uji: source/samp/test/<fasa>_PANDUAN.md. Compile di CI (.github/workflows/
// pawn.yml), .amx dalam artifact "amx".
//
// S1: server ujian di laptop (WiFi sama dengan telefon, port 7777). Log konsol server tunjuk "[TEST S1]" untuk setiap
// perkara yang telefon patut terima: masuk/keluar, skor 77, ClientCheck, jam dunia 21 (5 s selepas masuk). gmx:
// taip "gmx" dalam konsol server.
// S2: 3 kelas (kelas 3 sengaja ditolak masa spawn), kamera pilih kelas, lepas spawn pertama urutan automatik setiap
// 5 s (langkah 1-14: pindah, sudut, skin, nyawa, perisai, beku, interior, cari tanah, kamera, SetSpawnInfo +
// SpawnPlayer, mati, ForceClassSelection). Log konsol "[TEST S2] step N: ... (phone: ...)" cakap apa patut nampak.
// S3: pemain lain. NPC MC_Walker (server.cfg maxnpc 1 + folder npcmodes dari artifact amx: mc_walk.amx +
// recordings/mc_walk.rec) jalan ulang-alik di jalan depan rumah CJ. Urutan S2 mula bila spawn CLASS 02 (polis);
// spawn CLASS 01 (Grove) = urutan S3 setiap 5 s: warna, pasukan, nama, nametag, skin pemain lain, dunia maya, blip,
// sync on-foot + wang telefon. Log konsol "[TEST S3] step N: ...". CI: bot samp_test bernama MC_Walker ganti NPC.
// S4: chat. Taip /s4 dalam chat telefon = urutan S4 setiap 3 s (warna, kod warna, mesej panjang, huruf cp1252, chat
// dari MC_Walker, gelembung chat atas kepala MC_Walker). Chat biasa: OnPlayerText cetak "[TEST S4] OnPlayerText ..."
// dan server hantar balik ke semua. Arahan tak dikenali: "SERVER: Unknown command.". /rcon login: OnRconLoginAttempt.
// S5a: keadaan pemain. Taip /s5 = urutan S5 (bintang wanted, mabuk, gaya lawan + skil, graviti, lompat laju, tarian
// + ClearAnimations, MC_Walker melambai (forcesync), wang). Log konsol "[TEST S5] step N: ... (phone: ...)".
// S5b: special action. Taip /s5b = urutan S5B: jetpack, angkat tangan (F turunkan), telefon, tari (kayu bedik = gerak,
// F berhenti), bir (butang tumbuk = minum), rokok, wain, sprunk, kencing, gari, angkat barang; kemudian MC_Walker buat
// aksi yang sama (NPC: rakaman mc_show). Setiap langkah cetak special action yang server nampak dari sync telefon.
// Panel kekunci (ALT F H Y N 2): OnPlayerKeyStateChange cetak "[TEST S5B] key ...".
// S5c: aim + senjata. Taip /s5c = urutan S5C: Desert Eagle (bidik MC_Walker + tembak), M4, SetPlayerArmedWeapon,
// SetPlayerAmmo, ResetPlayerWeapons; kemudian MC_Walker pegang M4, bidik, tembak (kilat + bunyi, tiada peluru: S9),
// Desert Eagle (NPC: rakaman mc_aim). Setiap langkah cetak apa server nampak: senjata + peluru (paket 204), mod kamera
// bidik (paket 203) dan sasaran kunci (204) yang dicatat OnPlayerUpdate.
// S6a: kenderaan. 3 kenderaan di jalan utara spawn (Infernus merah, Sultan putih, NRG-500 hitam). Taip /s6 =
// urutan S6: naik sendiri (butang kereta), pandu sikit, SetVehicleHealth 500, SetVehiclePos balik, SetVehicleZAngle
// 180, SetVehicleVelocity + SetVehicleAngularVelocity (lompat + pusing), RemovePlayerFromVehicle, PutPlayerInVehicle
// pemandu + penumpang, keluar sendiri.
// Setiap langkah cetak keadaan pemain + kenderaan; OnPlayerEnterVehicle / OnPlayerExitVehicle / OnPlayerStateChange
// dicetak.
// S6b: pemain lain dalam kenderaan. Taip /s6b = urutan S6B: Sultan diletak di jalan MC_Walker, MC_Walker dimasukkan
// sebagai pemandu (sync 200: pandu, berhenti, undur), nyawa Sultan 600, pindah ke kerusi penumpang (sync 211),
// RemovePlayerFromVehicle (atas kaki semula), naik sendiri (RPC 26 = animasi naik) dan keluar sendiri (RPC 154 =
// animasi keluar). NPC: rakaman pemandu mc_drive (npc/mc_walk.pwn OnNPCEnterVehicle); NPC tiada sync penumpang dan tak
// boleh tekan butang kereta, jadi langkah penumpang + naik / keluar sendiri perlu client kedua bernama MC_Walker.
// S6c: naik sebagai penumpang. Taip /s6c = urutan S6C: Sultan diletak di hujung timur jalan MC_Walker, kau 11 m dari situ (terlalu
// jauh), lepas tu di sisinya: butang kerusi (PC: kekunci G) = naik sebagai penumpang (OnPlayerEnterVehicle passenger 1, keadaan
// penumpang), RemovePlayerFromVehicle, butang kereta GTA (PC: F / ENTER) = naik sebagai pemandu. Tiada NPC diperlukan.
// S7a: keadaan kenderaan. Taip /s7 = urutan S7: Buffalo hitam dicipta 6 m di utara kau, SetVehicleParamsEx (enjin,
// lampu, bonet, but, anak panah objektif), pintu + tingkap, penggera + kunci, UpdateVehicleDamageStatus (kerosakan
// nampak), dunia maya 10 -> 0 (StreamIn semula dengan kerosakan), nombor plat + SetVehicleToRespawn,
// LinkVehicleToInterior 5 -> 0, kau dimasukkan sebagai pemandu (langgar sesuatu: OnVehicleDamageStatusUpdate), lalu
// kereta dialih 25 m ke timur + nyawa 0 = terbakar + meletup (OnVehicleDeath), bangkai hilang 15 s kemudian.
// S7b: sync kenderaan tambahan. Taip /s7b = urutan S7B: trak Linerunner + treler Article Trailer di jalan MC_Walker,
// kau tolak NRG-500 sampai jatuh (sync 209: OnUnoccupiedVehicleUpdate), duduk penumpang Sultan tanpa pemandu (209
// kerusi 1, CI tolak kereta), AttachTrailerToVehicle, kau pandu trak + treler (sync 200 treler + sync 210:
// OnTrailerUpdate, GetVehicleTrailer), DetachTrailerFromVehicle, DisableRemoteVehicleCollisions 1 lalu MC_Walker pandu
// Sultan menembusi trak kau, DisableRemoteVehicleCollisions 0.
// S8a: mod kenderaan. Taip /s8 = urutan S8: Savanna warna SA-MP 128 / 200 + addsiren, AddVehicleComponent (nitro,
// hidraulik, roda), ChangeVehiclePaintjob, ChangeVehicleColor 135 / 240, RemoveVehicleComponent hidraulik, dunia maya
// 10 -> 0 (StreamIn semula dengan mod), kau pandu (hon = siren), di Loco Low Co sebagai penumpang (bengkel TAK buka)
// lalu pemandu (bengkel buka sendiri: beli, cuba warna, keluar = OnEnterExitModShop / OnVehicleMod / OnVehiclePaintjob
// / OnVehicleRespray). Skrip tolak nitro 2x (1009) dalam OnVehicleMod. MC_Walker bot / peranti kedua duduk kerusi
// belakang (penumpang ikut bengkel); NPC laptop tiada sync penumpang, jadi dia terus jalan.
// S8b: penumpang bergari. Taip /s8b: kereta polis, kau penumpang depan, CUFFED sambil duduk, NONE, keluar.
// S8c: surfing kenderaan. Taip /s8c = urutan S8C: (A) kau berdiri atas bumbung Sultan, MC_Walker pandu (NPC: rakaman
// mc_drive; bot CI: "drive"), server semak GetPlayerSurfingVehicleID kau setiap saat; (B) kau pandu Sultan, MC_Walker
// menumpang atas bumbung (NPC: rakaman mc_surf id surf 2 + offset; bot CI: SetPlayerPos atas bumbung), server semak
// GetPlayerSurfingVehicleID MC_Walker setiap saat.
// S8d: drive-by penumpang. Taip /s8d: Greenwood, kau penumpang depan dengan Micro Uzi, H = drive-by, tembak, H
// lagi = duduk semula, keluar.
// S8e: keretapi. Taip /s8e: Brown Streak + 3 gerabak di Unity Station (AddStaticVehicleEx), kau pandu, keluar
// (lompat 2.5 m, tiada OnPlayerExitVehicle), penumpang gerabak 1 (MC_Walker bot CI pandu), RemovePlayerFromVehicle,
// DestroyVehicle.
// S9a: mati + letupan. Taip /s9a: MC_Walker dekat kau, SetPlayerHealth 0 (mati, pembunuh dilapor kalau dia punca),
// CreateExplosion kecil 12 m timur, stunt bonus off / on.
// S9b: peluru + rosak. Taip /s9b: MC_Walker 4 m timur kau, Desert Eagle di tangan; tembak dia (OnPlayerWeaponShot +
// OnPlayerGiveDamage, dia OnPlayerTakeDamage), tembak dinding (jenis kena 0), pasukan sama 3 (friendly fire: tembak +
// tumbuk tiada rosak), pasukan dibuang (tumbukan dia kena kau).
// S9c: kill feed. Taip /s9c: warna kau 3EE6FF + MC_Walker FF2E4D, SendDeathMessage: MC_Walker bunuh kau (M4), kau bunuh
// dia (Deagle), lemas tanpa pembunuh, ikon masuk 200 / keluar 201, SendDeathMessageToPlayer (kau sahaja, sniper),
// 3 mesej kosong (senarai dikosongkan), kau mati betul (OnPlayerDeath panggil SendDeathMessage macam gamemode biasa).
// S9d: tumbukan + drive-by pemandu pemain lain. Taip /s9d: MC_Walker depan kau dengan kayu besbol, dia hayun (kena kau:
// rosak dari game telefon kau = OnPlayerTakeDamage), kau tumbuk dia, kemudian kau pandu Greenwood dengan Micro Uzi,
// MC_Walker 6 m di kiri: drive-by kiri (OnPlayerKeyStateChange KEY_LOOK_LEFT + KEY_FIRE), peluru kena dia.
// S9e: peluru pemain lain = peluru GTA sebenar. Taip /s9e: MC_Walker 5 m utara kau dengan Desert Eagle, dia tembak kau
// (darah, nyawa turun, OnPlayerTakeDamage dari game kau), kemudian kau dalam Sultan dan dia tembak kereta (kereta
// rosak). NPC laptop: rakaman mc_aim tembak ke selatan; NPC tiada 206, jadi peluru hanya bila server
// lag compensation mati (lagcompmode 0 dalam server.cfg). Lag compensation hidup: guna telefon kedua bernama MC_Walker.
// S9f: projektil + senjata kawasan pemain lain. Taip /s9f: MC_Walker 10 m utara kau muka ke timur: roket, bom tangan,
// molotov, flamethrower, satchel + detonator sepanjang jalan (letupan + api dibuat game kau sendiri ikut kekunci dia,
// macam SA-MP). NPC laptop: rakaman mc_arms (25 s); bot CI / telefon kedua: mesej "walker: ...".
// S9g: senjata kenderaan udara. Taip /s9g: kau dalam Hunter (arah barat), MC_Walker 30 m depan: senapang (AIR GUN),
// roket (ROCKET); kemudian Hydra: flare, kunci sasaran (butang sasaran 2 s) + peluru berpandu, peluru berpandu tanpa
// kunci. Server cetak kekunci KEY_ACTION / KEY_FIRE / KEY_HANDBRAKE pemandu (pemain PC nampak tembakan kau).
// S9h: turret. Taip /s9h: kau dalam Rhino (arah barat), MC_Walker 30 m depan: pusing kamera ke kiri (selatan, turret
// ikut), balik ke barat, tembak meriam sekali; kemudian bomba (tahan butang air 2 s) dan SWAT (tahan 1.5 s). Server
// cetak depan kamera kau dari aim 203 (GetPlayerCameraFrontVector) + kekunci pemandu.
// S9i: payung terjun, muncung Hydra, nitro pemain lain. Taip /s9i: MC_Walker 10 m utara kau: dia jatuh dengan payung
// terjun (objek payung atas dia, ikut animasi dia), kemudian dalam Hydra (muncung enjin berpusing), kemudian dalam
// Sultan bernitro (api nitro ekzos). NPC laptop: rakaman mc_para (payung sahaja); bot CI / telefon kedua: mesej
// "walker: ...". Server cetak animasi + senjata MC_Walker dan KEY_FIRE dia dalam kenderaan.
// S9j: hidraulik pemain lain. Taip /s9j: MC_Walker dalam Savanna berhidraulik 10 m utara kau: hon = naik, roda depan,
// roda kiri, hon = turun; kemudian kau pandu Savanna berhidraulik sendiri (hon + butang hidraulik). NPC laptop: rakaman
// pemandu mc_low; bot CI / telefon kedua: mesej "walker: ...". Server cetak KEY_CROUCH / KEY_ANALOG_* pemandu Savanna.
// S9k: tetapan server + carjack. OnGameModeInit: DisableInteriorEnterExits (penanda kuning hilang semua fasa). Taip
// /s9k: NRG-500 dengan bonus stunt OFF lalu ON (wheelie), kemudian Sultan kau dan MC_Walker diletak di kerusi pemandu =
// "Car jacked!" (kau keluar 1 m atas). Server cetak keadaan kau + dia lepas rampasan.
// S9l: ghost mode open.mp (TogglePlayerGhostMode; server SA-MP 0.3.7 tiada: mesej sahaja). Taip /s9l: MC_Walker jadi hantu 4 m
// di depan kau (jalan tembus badan dia), dia membidik dan menembak, dipandu Sultan 5 s, dikeluarkan server, hantu dimatikan.
// /ghost = hidup / mati untuk diri sendiri (kawan yang tengok kau boleh tembus kau).
// S10: dialog + senarai pemain. Taip /s10: 6 gaya dialog satu per satu (jawab ikut mesej: OK, taip hello MALAYCITY,
// pilih Item B, taip secret12 + Quit, pilih Sawnoff, pilih Sultan), dialog yang server sorok sendiri (ShowPlayerDialog
// -1), lepas tu buka senarai pemain (TAB) dan ketik MC_Walker (atau pemain lain / diri sendiri) = OnPlayerClickPlayer.
// Setiap langkah tunggu jawapan sampai 30 s. Server cetak setiap OnDialogResponse.
// S11a: dunia + teks skrin. Taip /s11a: GameText gaya 0-6 satu per satu (gaya 3 token kekunci jadi (FIRE), gaya 4 tilde
// ganjil, gaya 5 ruang di hujung), teks terlalu panjang + gaya 9 (telefon abaikan), malam 22:30 + ribut, jam HUD
// hidup (masa berjalan, cuaca beransur), jam mati (masa ditahan), skrin lebar (CI open.mp sahaja: server SA-MP 0.3.7
// tiada native), lepas tu 12:00 cerah semula.
// S11b: TextDraw. Taip /s11b: textdraw global (fon 1, tengah, kotak, garis), textdraw pemain (fon 3, kanan, bayang),
// tukar teks global (dua baris), sprite fon 4 LD_SPAC:white merah jambu, token kekunci jadi (FIRE), teks 900 aksara
// (kosong macam SA-MP), sorok, buang. Tengok sahaja; telefon log setiap RPC.
// S11c: pilih + klik TextDraw. Taip /s11c: mod pilih hidup (tiada notis; kekunci ESC dalam panel kekunci selepas TAB).
// Ketik ikut mesej: LOGIN, QUIT, segi empat merah jambu (textdraw pemain), RIGHT kanan atas, panel gelap tepi butang,
// gelongsor LOGIN ke QUIT lalu angkat di tempat kosong (tiada klik), ESC. Lepas tu server hidupkan semula (hover merah)
// dan batalkan sendiri, kemudian ketik LOGIN (tiada apa: mod pilih mati). Setiap ketikan tunggu sampai 30 s. Server
// cetak setiap OnPlayerClickTextDraw / OnPlayerClickPlayerTextDraw (batal = INVALID_TEXT_DRAW).
// S11d: gambar model (fon 5). Taip /s11d: lelaki Grove Street (skin 105) kiri, Infernus merah / putih tengah, M4 kanan
// tanpa latar (telus), lepas tu tengah jadi Sultan hitam lebih besar, enjin keretapi (gerabak 570 = enjin 538 macam
// SA-MP), bot Speeder, lelaki pusing belakang, model 74 kanan (tiada gambar), model 19300 (tanda soal 18631 = S12, kosong
// dulu), tukar teks (gambar kekal), sorok tengah, buang semua. Tengok sahaja; satu langkah setiap 3 s.
// S12a: objek. Taip /s12a: tong sampah 1337 4 m di timur, dinding SA-MP 19353 di utara, dua tanda soal 18631 (model
// 20001 tiada + model kenderaan 411), tong pindah + pusing 45, gelongsor 4 m (2 m/s), naik 2 m sambil pusing ke 90,
// gelongsor jauh lalu dihenti selepas 2 s, dinding baring (x 90), objek global naik 3 m, buang semua. Tengok sahaja;
// server cetak OnPlayerObjectMoved / OnObjectMoved.
// S12b: objek dilekat + surfing objek. Taip /s12b: tong atas bumbung Sultan baru (AttachObjectToVehicle), dinding SA-MP
// di barat bergerak 4 m dengan tong di atasnya (AttachObjectToObject), tong atas kepala kau (AttachObjectToPlayer), lepas
// tu kau dipindah atas papan baring 10 m di utara dan papan bergerak 6 m ke timur: kau patut dibawa sekali (server
// cetak GetPlayerSurfingObjectID). Jangan sentuh kayu bedik masa papan bergerak. Buang semua di akhir.
// S12c: objek pada tulang. Taip /s12c: topi keledar di kepala, beg bimbit di tangan kanan, beg payung terjun besar
// (skala 1.5) di belakang, topi keledar berwarna di lengan bawah kanan (warna = S12d), tulang 19 (diabaikan), model
// kenderaan (tanda soal), kepala tukar jadi cermin mata, beg bimbit dibuang, lepas tu semua dibuang. Tengok sahaja.
// S12d: bahan objek. Taip /s12d: dinding SA-MP timur jadi merah (warna sahaja), dinding barat jadi tekstur telur Easter
// SA-MP (egg_texts / easter_egg01), teks bahan "MALAYCITY" di dinding merah (dilukis S12e), tong objek pemain jadi
// hijau, dinding merah dilekat ke Sultan baru (server cipta semula objek dengan bahan dalam CreateObject), buang semua.
// S12e: teks bahan. Taip /s12e: empat dinding bertulis (timur teks wiki SA-MP berwarna di tengah, barat "LEFT" dua baris
// kiri atas latar telus, utara Courier New hijau kanan atas latar hitam separuh telus, selatan Times New Roman di
// tengah latar biru), barat jadi Webdings "g" (fon simbol tiada di telefon: latar merah sahaja), utara jadi bahan biasa
// biru muda (teks hilang), dua dinding objek pemain "SHARED" (satu tekstur dikongsi), timur jadi "XL" 512x512, dinding
// pemain timur jadi "Cafe Acao 5" beraksen + kod warna + tab (fon tak dikenali = Liberation Sans), buang semua.
// S12f: RemoveBuildingForPlayer + jarak lukis + kamera tembus. Taip /s12f: pokok model 615 seluruh peta (contoh wiki)
// + lampu jalan / lampu isyarat (1226, 1297, 1283, 1315) dalam 300 m hilang; buang sama sekali lagi (diabai), jejari
// salah (diabai), semua model di bawah peta (tiada); dinding timur jarak lukis 500 + dinding barat (objek pemain) jarak
// 50; kamera tembus kedua-dua dinding; dinding dibuang (bangunan kekal hilang sampai keluar server).
// S13: pilih + edit objek. Taip /s13: ketik tong sampah di utara (mod pilih, tiada notis) = editor dibuka: seret X / Y /
// Z, ROTATE, SAVE (server segerakkan setiap kemas kini macam contoh wiki); ketik dinding (objek pemain), alih, CANCEL =
// skrip pulangkan; topi keledar di kepala (SCALE ada), SAVE; mod pilih ditutup server selepas 3 s; ketik langit (tiada
// apa) + ESC dalam panel kekunci; tong diedit lagi lalu dimusnahkan server (bar tutup sendiri). Setiap edit tunggu
// sampai 90 s. Server cetak OnPlayerSelectObject / OnPlayerEditObject / OnPlayerEditAttachedObject.
// S14: pickup + checkpoint + peta. Taip /s14 (~65 s, jalan sendiri): enam pickup di utara (rumah kekal, hati = nyawa
// penuh dari 40, Desert Eagle, beg duit sekali, tanda soal = model tiada, anak panah untuk kenderaan), kau dipindah ke
// atas setiap satu; checkpoint merah (masuk, keluar, tukar, padam), checkpoint lumba (anak panah, garisan tamat, gelang
// udara); 6 ikon radar + peta (petak, rumah, duit x 2, hospital, semburan), tukar + buang satu. Langkah terakhir: buka
// menu jeda > peta, tekan satu tempat (penanda merah), tutup menu = kau dipindah ke situ. Server cetak
// OnPlayerPickUpPickup / OnPlayerEnterCheckpoint / OnPlayerEnterRaceCheckpoint / OnPlayerClickMap.
// S15: zon geng + label 3D + sempadan dunia. Taip /s15 (~65 s, jalan sendiri): tiga zon di radar + peta (hijau keliling
// kau, biru di barat, merah di timur laut), berkelip, berhenti, sorok, tukar warna; label 3D di utara (tiga baris tiga
// warna, nama butang, separuh telus, jarak lukis 5 m, tukar teks), dinding: hanya label tanpa ujian garis pandang nampak,
// label pada MC_Walker, pada Sultan yang dialih, pada diri sendiri (tak nampak), label pemain; sempadan 3 m keliling kau
// (cuba lari keluar: melompat balik ke dalam + mesej), sempadan masa memandu Sultan ke timur, sempadan dibuang. Server
// cetak sama ada kau di dalam sempadan.
// S16: kamera + spectate. Taip /s16 (~88 s, jalan sendiri): kamera meluncur dari barat ke timur sambil pandang kau, naik
// objek yang bergerak, server baca apa yang kamera kau pandang (Sultan, peti, MC_Walker); kau menonton MC_Walker (biasa,
// tetap, sisi) dan Sultan yang dia pandu, Sultan hilang (kamera ke tempat kosong macam SA-MP), spawn semula; kamera
// terbang bebas (kayu bedik = gerak, seret = pandang), spawn semula; kill cam: kau mati, tonton MC_Walker 1.5 saat, spawn
// sekali sahaja. Server cetak kedudukan kamera, sasaran, kekunci, bilangan mati + spawn.
// S17: bunyi. Taip /s17 (~85 s, jalan sendiri): bip di telinga, klik kamera 5 m di timur, lagu kelab GTA, hon (perlu
// audio/SFX/SCRIPT.osw), angin senyap, radio polis (dalam Sultan merah, kemudian berjalan kaki; perlu SCRIPT.osw), kedai
// piza (nama kedai FDPIZA: skrip kedai SA-MP boleh jual), radio internet (tajuk lagu = pulau notifikasi, senyap dalam
// menu GTA), radio di satu tempat (perlahan bila jauh), senarai main, alamat rosak, radio yang putus, henti.
// /s17 <alamat http / https> = main alamat kau sendiri, /s17 stop = henti. /s17radio (~32 s) = dua radio internet awam sebenar.
// S18: aktor + menu. Taip /s18 (~50 s + menu ikut kau): lima orang di utara (pengawal kebal silang tangan, sasaran, penari,
// orang duduk, mayat); sasaran pusing ke arah kau, pengawal datang dekat; tembak sasaran (server kira rosak, dia mati bila
// nyawa habis; pengawal tak lapor apa-apa); penari berhenti; semua hilang (dunia lain) dan balik semula. Lepas tu menu:
// kedai kereta 2 lajur (baris Rhino dimatikan), senarai 12 baris (tatal, tekan EXIT), menu baca sahaja yang server tutup.
// Setiap menu tunggu sampai 60 s. Server cetak OnPlayerGiveDamageActor / OnPlayerSelectedMenuRow / OnPlayerExitedMenu.
// S19: peluru kena objek + arahan client + ikon AFK + lagu https. Taip /s19 (~55 s, jalan sendiri): tembak peti (objek server)
// dan tong sampah (objek pemain) = OnPlayerWeaponShot jenis 3 / 4; 40 baris chat serentak + wang, label, teks skrin dalam satu
// paket; MC_Walker berhenti hantar sync 5 saat = ikon jeda di kiri nama dia (telefon kedua: buka menu jeda; NPC laptop tiada
// nametag); Sultan + peti di depan: taip /dl dan /ctd; pautan https bersijil luput (senyap, tiada apa rosak); radio https,
// terus main sampai /s17 stop. Kemudian cuba sendiri: /timestamp, /fontsize 3, /fontsize 0, /nametagstatus, /audiomsg, /mem,
// /testdw. /s19radio (~32 s) = dua radio internet awam lewat https.
// S20: tetapan sa-mp.cfg + kekunci F4. Taip /s20 (~40 s): 20 baris chat, kau taip /pagesize 15, /fontsize 1, /timestamp (log
// chat berubah terus, kekal walaupun app ditutup); taip /f4 (pulau "Returning to class selection after next death"); server
// bunuh kau = skrin pilih kelas dibuka, pilih dan SPAWN; server bunuh sekali lagi tanpa /f4 = hidup semula terus.
// Server satu klik (tools/test_server): mc_server.pwn di sebelah menghidupkan SVar "mc_menu" = urutan S2 / S3 tak mula sendiri masa spawn, taip
// /s2 atau /s3 (atau pilih dalam /menu). MC_PUBLIC_RADIO = MC_OPENMP dengan radio internet awam.
// Semua fasa: OnPlayerConnect padam PVar ujian (gmx samp-server 0.3.7 kekalkan PVar).
#include <a_samp>

#define TEST_PHASE "S20"
#define COLOR_TEST 0x33CCFFFF
#define COLOR_OK 0x33FF66FF

// Grove Street, Los Santos: tempat spawn + kamera pilih kelas
#define SPAWN_X 2495.0
#define SPAWN_Y -1687.0
#define SPAWN_Z 13.5

// S3: pemain lain yang berjalan (NPC di laptop, bot samp_test "walk" di CI)
#define WALKER_NAME "MC_Walker"
#define WALKER_SCRIPT "mc_walk"
#define COLOR_WALKER 0x33CCFFFF
#define COLOR_WALKER_RED 0xFF3355FF

new WalkerId = INVALID_PLAYER_ID;
new bool:S9fWatch;  // S9f: urutan /s9f jalan, OnPlayerKeyStateChange cetak KEY_FIRE MC_Walker
new bool:S9iWatch;  // S9i: urutan /s9i jalan, OnPlayerKeyStateChange cetak KEY_FIRE MC_Walker dalam kenderaan
new bool:S9jWatch;  // S9j: urutan /s9j jalan, OnPlayerKeyStateChange cetak kekunci hidraulik pemandu Savanna
new bool:S9kWatch;  // S9k: urutan /s9k jalan, OnPlayerStateChange cetak keadaan semua pemain
new bool:S16Watch;  // S16: urutan /s16 jalan, OnPlayerStateChange + kekunci penonton dicetak
new S16Car = INVALID_VEHICLE_ID, S16Object = INVALID_OBJECT_ID;  // S16: Sultan yang ditonton, peti yang kamera naiki
new S16Deaths, S16Spawns;  // S16: OnPlayerDeath / OnPlayerSpawn penguji semasa kill cam
new S6Car = INVALID_VEHICLE_ID, S6Car2 = INVALID_VEHICLE_ID, S6Bike = INVALID_VEHICLE_ID;  // S6a
new S8dFire[MAX_PLAYERS];  // S8d: KEY_FIRE ditekan sebagai penumpang semasa drive-by

main()
{
    printf("[TEST] MALAYCITY Engine test gamemode, phase %s", TEST_PHASE);
}

// SA-MP 0.3.7: native tak didokumenkan, tiada dalam sesetengah versi a_samp.inc
#if !defined SendClientCheck
native SendClientCheck(playerid, type, memAddr, memOffset, byteCount);
#endif
forward OnClientCheckResponse(playerid, actionid, memaddr, retndata);
forward TestS1Time(playerid);

public OnGameModeInit()
{
    new text[32];
    format(text, sizeof text, "MALAYCITY test %s", TEST_PHASE);
    SetGameModeText(text);
    format(text, sizeof text, "hostname MALAYCITY TEST %s", TEST_PHASE);
    SendRconCommand(text);
    SetWorldTime(12);
    SetWeather(1);
    UsePlayerPedAnims();
    // S9k B3: penanda kuning masuk / keluar bangunan GTA dimatikan (InitGame; kebanyakan server SA-MP buat ni)
    DisableInteriorEnterExits();
    // S2: kelas 1 Grove (106), kelas 2 polis (280) + Desert Eagle 50 butir, kelas 3 Woozie (294) spawn DITOLAK
    AddPlayerClass(106, SPAWN_X, SPAWN_Y, SPAWN_Z, 0.0, 0, 0, 0, 0, 0, 0);
    AddPlayerClass(280, 2488.6, -1666.9, 13.4, 180.0, 24, 50, 0, 0, 0, 0);
    AddPlayerClass(294, SPAWN_X, SPAWN_Y, SPAWN_Z, 0.0, 0, 0, 0, 0, 0, 0);
    // S6a: kenderaan di jalan utara spawn (jalan MC_Walker y -1674, 4.5 m ke utara), muka ke barat
    S6Car = AddStaticVehicleEx(411, 2484.0, -1669.5, 13.4, 90.0, 3, 3, -1);    // Infernus merah
    S6Car2 = AddStaticVehicleEx(560, 2492.0, -1669.5, 13.4, 90.0, 1, 1, -1);   // Sultan putih
    S6Bike = AddStaticVehicleEx(522, 2500.0, -1669.5, 13.4, 90.0, 0, 0, -1);   // NRG-500 hitam
    printf("[TEST S6] vehicles created: %d (Infernus), %d (Sultan), %d (NRG-500)", S6Car, S6Car2, S6Bike);
    // S3: blip pemain di radar + nametag
    ShowPlayerMarkers(PLAYER_MARKERS_MODE_GLOBAL);
    ShowNameTags(1);
    WalkerId = FindWalker();
    if (WalkerId != INVALID_PLAYER_ID)
    {
        printf("[TEST S3] walker %s already connected (id %d)", WALKER_NAME, WalkerId);
    }
    else if (GetConsoleVarAsInt("maxnpc") > 0 && !GetSVarInt("mc_menu"))
    {
        ConnectNPC(WALKER_NAME, WALKER_SCRIPT);
        printf("[TEST S3] ConnectNPC %s (npcmodes/%s.amx + npcmodes/recordings/%s.rec)", WALKER_NAME, WALKER_SCRIPT,
               WALKER_SCRIPT);
    }
    else
    {
        print("[TEST S3] maxnpc 0: no NPC walker (laptop: server.cfg maxnpc 1)");
    }
    return 1;
}

// ---- S1 Sambung ----

// PVar ujian mesti kosong bila pemain masuk. gmx: samp-server 0.3.7 kekalkan PVar (pemain tak putus sambungan,
// OnPlayerConnect dipanggil semula), open.mp padam. Tanpa ni urutan S3 tak mula lepas gmx ("step" kekal 99 dari S2).
stock ResetTestState(playerid)
{
    static const names[][] = {
        "class", "spawn", "step", "s3", "s3wait", "s4", "s5", "s5b", "s5c", "s6", "s6b", "s6c", "s7", "s7b", "s8",
        "s8wait", "s8b", "s8c", "s8d", "s8e", "s9a", "s9b", "s9c", "s9d", "s9dcar", "s9dkeys", "s9e", "s9ecar", "s9f", "s9g", "s9gcar", "s9h", "s9hcar",
        "s9i", "s9icar", "s9j", "s9jcar", "s9jcar2", "s9k", "s9kcar", "s9l", "s9lcar", "s10", "s11a", "s11b", "s11c", "s11d", "s12a", "s12b", "s12c", "s12d", "s12e", "s12f", "s13", "s14", "s15",
        "s16", "s17", "s18", "s19", "s20", "s20class"
    };
    new count = 0;
    for (new i = 0; i < sizeof names; i++)
    {
        if (GetPVarType(playerid, names[i]) != PLAYER_VARTYPE_NONE)
        {
            DeletePVar(playerid, names[i]);
            count++;
        }
    }
    if (count > 0)
    {
        printf("[TEST S1] id %d: %d test values kept from before gmx cleared, the test sequences start again", playerid,
               count);
    }
}

public OnPlayerConnect(playerid)
{
    new name[MAX_PLAYER_NAME], version[24], message[144];
    GetPlayerName(playerid, name, sizeof name);
    if (!strcmp(name, WALKER_NAME, true))
    {
        WalkerId = playerid;
        if (IsPlayerNPC(playerid))
        {
            printf("[TEST S3] walker %s joined (id %d, NPC)", name, playerid);
        }
        else
        {
            printf("[TEST S3] walker %s joined (id %d, test bot)", name, playerid);
        }
    }
    if (IsPlayerNPC(playerid))
    {
        return 1;
    }
    ResetTestState(playerid);
    GetPlayerVersion(playerid, version, sizeof version);
    format(message, sizeof message, "[TEST S1] %s (id %d) joined, client %s", name, playerid, version);
    SendClientMessageToAll(COLOR_TEST, message);
    print(message);
    SetPlayerScore(playerid, 77);                          // telefon: papan skor (tekan pulau) tunjuk skor 77
    SendClientCheck(playerid, 0x48, 0, 0, 2);              // telefon jawab 0: OnClientCheckResponse di bawah
    SetTimerEx("TestS1Time", 5000, false, "i", playerid);   // 5 s lepas masuk: jam dunia jadi 21 (malam)
    return 1;
}

public TestS1Time(playerid)
{
    if (!IsPlayerConnected(playerid))
        return 0;
    SetWorldTime(21);
    printf("[TEST S1] SetWorldTime(21) sent (id %d)", playerid);
    return 1;
}

public OnClientCheckResponse(playerid, actionid, memaddr, retndata)
{
    printf("[TEST S1] ClientCheck reply from id %d: type 0x%x address 0x%x result %d", playerid, actionid, memaddr,
           retndata);
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    printf("[TEST S1] id %d left, reason %d (0 timeout, 1 quit, 2 kick/ban)", playerid, reason);
    if (playerid == WalkerId)
    {
        WalkerId = INVALID_PLAYER_ID;
        print("[TEST S3] walker left");
    }
    return 1;
}

// ---- S2 Spawn + pemain sendiri ----

forward TestS2Step(playerid);

public OnPlayerRequestClass(playerid, classid)
{
    if (IsPlayerNPC(playerid))
    {
        return 1;
    }
    // CI: Test_B tak dibenarkan (macam server yang tunggu log masuk): butang client mesti tunggu, tiada RequestSpawn
    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof(name));
    if (!strcmp(name, "Test_B"))
    {
        printf("[TEST S2] OnPlayerRequestClass id %d class %d: REFUSED on purpose", playerid, classid);
        return 0;
    }
    SetPVarInt(playerid, "class", classid);
    S20Class(playerid);
    SetPlayerPos(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
    SetPlayerFacingAngle(playerid, 0.0);
    SetPlayerCameraPos(playerid, SPAWN_X, SPAWN_Y + 7.0, SPAWN_Z + 1.5);
    SetPlayerCameraLookAt(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
    printf("[TEST S2] OnPlayerRequestClass id %d class %d (phone: island CLASS %02d / 03, character in front of the camera)", playerid,
           classid, classid + 1);
    return 1;
}

public OnPlayerRequestSpawn(playerid)
{
    new class_id = GetPVarInt(playerid, "class");
    if (class_id == 2)
    {
        printf("[TEST S2] OnPlayerRequestSpawn id %d class %d: DENIED on purpose (phone: SPAWN DENIED)", playerid, class_id);
        return 0;
    }
    printf("[TEST S2] OnPlayerRequestSpawn id %d class %d: allowed", playerid, class_id);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    if (playerid == WalkerId)
    {
        SetPlayerColor(playerid, COLOR_WALKER);
        printf("[TEST S3] walker %s spawned (id %d), color 33CCFFFF", WALKER_NAME, playerid);
        return 1;
    }
    new count = GetPVarInt(playerid, "spawn") + 1, step = GetPVarInt(playerid, "step"),
        class_id = GetPVarInt(playerid, "class");
    SetPVarInt(playerid, "spawn", count);
    S16Spawns++;
    printf("[TEST S2] OnPlayerSpawn id %d #%d (class %d)", playerid, count, class_id);
    SendClientMessage(playerid, COLOR_OK, "[TEST] spawn OK");
    if (S20Spawn(playerid))
    {
        return 1;  // kelas baru dari /f4 tak mulakan urutan S2 / S3
    }
    if (step == 0 && GetSVarInt("mc_menu"))
    {
        return 1;  // mc_server.pwn: pemain pilih ujian dalam /menu, tiada urutan yang mula sendiri
    }
    if (step == 0 && class_id == 0)
    {
        // S3: CLASS 01 (Grove). Urutan S2 mula dengan CLASS 02 (polis).
        if (GetPVarInt(playerid, "s3") == 0)
        {
            SetPVarInt(playerid, "s3", 1);
            SetTimerEx("TestS3Step", 5000, false, "i", playerid);
            print("[TEST S3] test sequence started: step 1 in 5 s");
        }
        return 1;
    }
    if (step == 0)
    {
        SetPVarInt(playerid, "step", 1);
        SetTimerEx("TestS2Step", 5000, false, "i", playerid);
        print("[TEST S2] test sequence started: step 1 in 5 s");
    }
    else if (step == 15)
    {
        SetPVarInt(playerid, "step", 99);
        printf("[TEST S2] done: id %d respawned after ForceClassSelection, all S2 steps passed on the server",
               playerid);
    }
    return 1;
}

public TestS2Step(playerid)
{
    if (!IsPlayerConnected(playerid))
        return 0;
    new step = GetPVarInt(playerid, "step"), delay = 5000;
    switch (step)
    {
        case 1:
        {
            SetPlayerPos(playerid, 2480.0, -1680.0, 13.5);
            print("[TEST S2] step 1: SetPlayerPos 2480 -1680 13.5 (phone: player moves a little to the west)");
        }
        case 2:
        {
            SetPlayerFacingAngle(playerid, 180.0);
            print("[TEST S2] step 2: SetPlayerFacingAngle 180 (phone: player turns to face south)");
        }
        case 3:
        {
            SetPlayerSkin(playerid, 102);
            print("[TEST S2] step 3: SetPlayerSkin 102 (phone: skin becomes a Ballas in a purple shirt)");
        }
        case 4:
        {
            SetPlayerHealth(playerid, 50.0);
            print("[TEST S2] step 4: SetPlayerHealth 50 (phone: health bar drops to half)");
        }
        case 5:
        {
            SetPlayerArmour(playerid, 100.0);
            print("[TEST S2] step 5: SetPlayerArmour 100 (phone: armour bar full)");
        }
        case 6:
        {
            TogglePlayerControllable(playerid, 0);
            print("[TEST S2] step 6: TogglePlayerControllable 0 (phone: control buttons disappear, cannot walk)");
        }
        case 7:
        {
            TogglePlayerControllable(playerid, 1);
            print("[TEST S2] step 7: TogglePlayerControllable 1 (phone: control buttons come back)");
        }
        case 8:
        {
            SetPlayerInterior(playerid, 1);
            SetPlayerPos(playerid, 286.149, -40.644, 1001.516);
            print("[TEST S2] step 8: SetPlayerInterior 1 + pos Ammu-Nation (phone: inside the gun shop)");
        }
        case 9:
        {
            SetPlayerInterior(playerid, 0);
            SetPlayerPosFindZ(playerid, SPAWN_X, SPAWN_Y, 40.0);
            print("[TEST S2] step 9: SetPlayerInterior 0 + SetPlayerPosFindZ Grove z 40 (phone: on the ground at Grove)");
        }
        case 10:
        {
            SetPlayerCameraPos(playerid, SPAWN_X, SPAWN_Y - 13.0, 20.0);
            SetPlayerCameraLookAt(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
            print("[TEST S2] step 10: SetPlayerCameraPos + LookAt (phone: fixed camera from above, to the south)");
        }
        case 11:
        {
            SetCameraBehindPlayer(playerid);
            print("[TEST S2] step 11: SetCameraBehindPlayer (phone: camera back behind the player)");
        }
        case 12:
        {
            // y -1680: 10 m dari deretan kenderaan S6a (y -1669.5; dulu -1670 = dalam bonet Sultan)
            SetSpawnInfo(playerid, NO_TEAM, 105, 2490.0, -1680.0, 13.5, 90.0, 0, 0, 0, 0, 0, 0);
            SpawnPlayer(playerid);
            print("[TEST S2] step 12: SetSpawnInfo skin 105 + SpawnPlayer (phone: respawn, Grove skin 105)");
        }
        case 13:
        {
            SetPlayerHealth(playerid, 0.0);
            print("[TEST S2] step 13: SetPlayerHealth 0 (phone: dies, WASTED, respawns by itself with skin 105)");
            delay = 15000;
        }
        case 14:
        {
            ForceClassSelection(playerid);
            SetPlayerHealth(playerid, 0.0);
            print("[TEST S2] step 14: ForceClassSelection + death (phone: after respawn, class selection screen)");
            SetPVarInt(playerid, "step", 15);
            return 1;
        }
        default:
            return 0;
    }
    SetPVarInt(playerid, "step", step + 1);
    SetTimerEx("TestS2Step", delay, false, "i", playerid);
    return 1;
}

public OnPlayerDeath(playerid, killerid, reason)
{
    printf("[TEST S2] OnPlayerDeath id %d, killer %d, reason %d", playerid, killerid, reason);
    if (S16Watch && playerid != WalkerId)
    {
        S16Deaths++;
    }
    if (killerid != INVALID_PLAYER_ID)
    {
        // S9a: pembunuh dari RPC 53 (client lama FindDeathReasonAndResponsiblePlayer penuh)
        new victim[MAX_PLAYER_NAME], killer[MAX_PLAYER_NAME];
        GetPlayerName(playerid, victim, sizeof victim);
        GetPlayerName(killerid, killer, sizeof killer);
        printf("[TEST S9A] OnPlayerDeath: %s killed by %s, reason %d", victim, killer, reason);
    }
    new s9c = GetPVarInt(playerid, "s9c");
    if (s9c > 0 && s9c < 99)
    {
        // S9c: gamemode biasa tunjuk kematian dalam kill feed semua pemain
        SendDeathMessage(killerid, playerid, reason);
        printf("[TEST S9C] OnPlayerDeath: SendDeathMessage(%d, %d, %d) sent to everyone", killerid, playerid, reason);
    }
    return 1;
}

// S9b: peluru (paket 206) + rosak (RPC 115) dari client. Pulang 1 = peluru dihantar ke pemain lain (open.mp).
public OnPlayerWeaponShot(playerid, weaponid, hittype, hitid, Float:fX, Float:fY, Float:fZ)
{
    new name[MAX_PLAYER_NAME], target[MAX_PLAYER_NAME] = "-";
    GetPlayerName(playerid, name, sizeof name);
    if (hittype == BULLET_HIT_TYPE_PLAYER && IsPlayerConnected(hitid))
    {
        GetPlayerName(hitid, target, sizeof target);
    }
    printf("[TEST S9B] OnPlayerWeaponShot: %s weapon %d hit type %d id %d (%s) offset (%.2f, %.2f, %.2f)", name,
           weaponid, hittype, hitid, target, fX, fY, fZ);
    S19Shot(playerid, hittype, hitid);
    return 1;
}

public OnPlayerGiveDamage(playerid, damagedid, Float:amount, weaponid, bodypart)
{
    new name[MAX_PLAYER_NAME], victim[MAX_PLAYER_NAME] = "?";
    GetPlayerName(playerid, name, sizeof name);
    if (IsPlayerConnected(damagedid))
    {
        GetPlayerName(damagedid, victim, sizeof victim);
    }
    printf("[TEST S9B] OnPlayerGiveDamage: %s -> %s %.1f weapon %d body part %d", name, victim, amount, weaponid,
           bodypart);
    return 1;
}

public OnPlayerTakeDamage(playerid, issuerid, Float:amount, weaponid, bodypart)
{
    new name[MAX_PLAYER_NAME], issuer[MAX_PLAYER_NAME] = "nobody";
    GetPlayerName(playerid, name, sizeof name);
    if (issuerid != INVALID_PLAYER_ID && IsPlayerConnected(issuerid))
    {
        GetPlayerName(issuerid, issuer, sizeof issuer);
    }
    printf("[TEST S9B] OnPlayerTakeDamage: %s from %s %.1f weapon %d body part %d", name, issuer, amount, weaponid,
           bodypart);
    return 1;
}

public OnPlayerInteriorChange(playerid, newinteriorid, oldinteriorid)
{
    printf("[TEST S2] OnPlayerInteriorChange id %d: %d -> %d", playerid, oldinteriorid, newinteriorid);
    return 1;
}

// ---- S3 Jalan kaki + pemain lain ----

forward TestS3Step(playerid);

// arahan rakaman untuk bot: mesej (NPC samp-npc, npc/mc_walk.pwn) + skrip sampingan mc_server.pwn (NPC asli open.mp tiada skrip sendiri)
stock TellWalker(walker, const order[])
{
    SendClientMessage(walker, -1, order);
    CallRemoteFunction("OnWalkerOrder", "s", order);
}

// NPC asli open.mp tak naik / turun dengan native pemain: mc_server.pwn buat sendiri dan pulangkan 1
stock SeatWalker(walker, vehicleid, seatid)
{
    if (!CallRemoteFunction("OnWalkerSeat", "iii", walker, vehicleid, seatid)) PutPlayerInVehicle(walker, vehicleid, seatid);
}

stock UnseatWalker(walker)
{
    if (!CallRemoteFunction("OnWalkerSeat", "iii", walker, 0, -1)) RemovePlayerFromVehicle(walker);
}

stock FindWalker()
{
    new name[MAX_PLAYER_NAME];
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsPlayerConnected(i))
        {
            GetPlayerName(i, name, sizeof name);
            if (!strcmp(name, WALKER_NAME, true))
            {
                return i;
            }
        }
    }
    return INVALID_PLAYER_ID;
}

// kedudukan dari sync on-foot telefon (paket 207), wang + mabuk dari paket 205
stock S3Report(playerid, const label[])
{
    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    printf("[TEST S3] %s: id %d at %.1f %.1f %.1f, money %d, drunk %d", label, playerid, x, y, z,
           GetPlayerMoney(playerid), GetPlayerDrunkLevel(playerid));
}

public TestS3Step(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s3"), w = WalkerId;
    if (step <= 9 && (w == INVALID_PLAYER_ID || !IsPlayerConnected(w)))
    {
        new tries = GetPVarInt(playerid, "s3wait") + 1;
        SetPVarInt(playerid, "s3wait", tries);
        if (tries <= 6)
        {
            printf("[TEST S3] waiting for the walker %s (laptop: server.cfg maxnpc 1 + npcmodes folder), try %d/6",
                   WALKER_NAME, tries);
            SetTimerEx("TestS3Step", 5000, false, "i", playerid);
            return 1;
        }
        print("[TEST S3] no walker: steps 1-9 skipped, only your own sync is tested");
        step = 10;
    }
    switch (step)
    {
        case 1:
        {
            new Float:x, Float:y, Float:z;
            SetWorldTime(12);
            GetPlayerPos(w, x, y, z);
            printf("[TEST S3] step 1: SetWorldTime 12, walker id %d at %.1f %.1f %.1f, streamed for you %d (phone: midday, a player walks east on the road in front of CJ's house then runs back, blue radar blip)",
                   w, x, y, z, _:IsPlayerStreamedIn(w, playerid));
        }
        case 2:
        {
            SetPlayerColor(w, COLOR_WALKER_RED);
            print("[TEST S3] step 2: SetPlayerColor walker FF3355FF (phone: walker radar blip turns red)");
        }
        case 3:
        {
            SetPlayerTeam(w, 5);
            SetPlayerName(w, "MC_Runner");
            print("[TEST S3] step 3: SetPlayerTeam walker 5 + SetPlayerName MC_Runner (phone: nothing to see yet, name tags come in the next batch)");
        }
        case 4:
        {
            SetPlayerName(w, WALKER_NAME);
            ShowPlayerNameTagForPlayer(playerid, w, false);
            print("[TEST S3] step 4: SetPlayerName MC_Walker + ShowPlayerNameTagForPlayer hide (phone: nothing to see yet)");
        }
        case 5:
        {
            ShowPlayerNameTagForPlayer(playerid, w, true);
            SetPlayerSkin(w, 102);
            print("[TEST S3] step 5: ShowPlayerNameTagForPlayer show + walker SetPlayerSkin 102 (phone: walker becomes a Ballas in a purple shirt)");
        }
        case 6:
        {
            SetPlayerVirtualWorld(playerid, 1);
            print("[TEST S3] step 6: your SetPlayerVirtualWorld 1 (phone: walker and its blip disappear)");
        }
        case 7:
        {
            SetPlayerVirtualWorld(playerid, 0);
            print("[TEST S3] step 7: your SetPlayerVirtualWorld 0 (phone: walker comes back in the purple shirt)");
        }
        case 8:
        {
            SetPlayerColor(w, COLOR_WALKER & 0xFFFFFF00);
            print("[TEST S3] step 8: SetPlayerColor walker 33CCFF00, alpha 0 (phone: walker radar blip hidden)");
        }
        case 9:
        {
            SetPlayerColor(w, COLOR_WALKER);
            SetPlayerSkin(w, 106);
            print("[TEST S3] step 9: SetPlayerColor walker 33CCFFFF + SetPlayerSkin 106 (phone: blue blip back, green shirt again)");
        }
        case 10:
        {
            S3Report(playerid, "step 10: your sync");
            print("[TEST S3] walk and run around now: the console follows your position for 10 s");
        }
        case 11:
        {
            S3Report(playerid, "step 11: position");
        }
        default:
        {
            S3Report(playerid, "step 12: position");
            printf("[TEST S3] done: id %d, all S3 steps sent by the server", playerid);
            SetPVarInt(playerid, "s3", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s3", step + 1);
    SetTimerEx("TestS3Step", 5000, false, "i", playerid);
    return 1;
}

// ---- S4 Chat ----

#define S4_WALKER_TEXT "Hello! Is the S4 chat test working?"

forward TestS4Step(playerid);

public OnPlayerText(playerid, text[])
{
    printf("[TEST S4] OnPlayerText id %d: %s", playerid, text);
    return 1;  // 1 = server hantar "Nama: teks" ke semua pemain (telefon nampak mesej sendiri dalam log chat)
}

public OnRconLoginAttempt(ip[], password[], success)
{
    #pragma unused password
    printf("[TEST S4] OnRconLoginAttempt ip %s success %d (phone: /rcon login reached the server)", ip, success);
    return 1;
}

public TestS4Step(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s4"), w = WalkerId;
    switch (step)
    {
        case 1:
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S4] step 1: this line is light blue");
            SendClientMessage(playerid, COLOR_WALKER_RED, "[TEST S4] step 1: this line is red");
            SendClientMessage(playerid, COLOR_OK, "[TEST S4] step 1: this line is green");
            print("[TEST S4] step 1: SendClientMessage x3 (phone: 3 chat lines, light blue, red, green)");
        }
        case 2:
        {
            SendClientMessage(playerid, 0xFFFFFFFF,
                              "[TEST S4] step 2: {33CCFF}blue {FF3355}red {33FF66}green {FFFFFF}white");
            print("[TEST S4] step 2: color codes (phone: one line, each word blue, red, green, white in its own color)");
        }
        case 3:
        {
            SendClientMessage(playerid, 0xFFFFFFFF,
                              "[TEST S4] step 3: this is a long message to test line wrapping in the chat log. It is 140 characters long, so it should take two lines here.");
            print("[TEST S4] step 3: 140 character message (phone: one message on two lines, nothing cut off)");
        }
        case 4:
        {
            SendClientMessage(playerid, 0xFFFFFFFF, "[TEST S4] step 4: cp1252 Caf\xE9; \x80; 5 \xA9; \xFC;ber");
            print("[TEST S4] step 4: cp1252 letters (phone: Cafe with an accent, euro sign, copyright sign, u with two dots, no ? marks)");
        }
        case 5:
        {
            if (w != INVALID_PLAYER_ID && IsPlayerConnected(w))
            {
                SendPlayerMessageToPlayer(playerid, w, S4_WALKER_TEXT);
                printf("[TEST S4] step 5: SendPlayerMessageToPlayer from the walker id %d (phone: MC_Walker: %s, name in blue)",
                       w, S4_WALKER_TEXT);
            }
            else
            {
                print("[TEST S4] step 5: no walker, skipped");
            }
        }
        case 6:
        {
            if (w != INVALID_PLAYER_ID && IsPlayerConnected(w))
            {
                SetPlayerChatBubble(w, S4_WALKER_TEXT, 0xFFFFFFFF, 60.0, 15000);
                print("[TEST S4] step 6: SetPlayerChatBubble walker, 60 m, 15 s (phone: white text above the MC_Walker name tag for 15 s)");
            }
            else
            {
                print("[TEST S4] step 6: no walker, skipped");
            }
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S4] done: now type hello, then /nosuchcommand");
            printf("[TEST S4] done: id %d, all S4 steps sent by the server", playerid);
            SetPVarInt(playerid, "s4", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s4", step + 1);
    SetTimerEx("TestS4Step", 3000, false, "i", playerid);
    return 1;
}

// ---- S5a Keadaan pemain ----

forward TestS5Step(playerid);

public TestS5Step(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s5"), delay = 3000, w = WalkerId;
    new bool:walker = (w != INVALID_PLAYER_ID && IsPlayerConnected(w));
    switch (step)
    {
        case 1:
        {
            SetPlayerWantedLevel(playerid, 4);
            print("[TEST S5] step 1: SetPlayerWantedLevel 4 (phone: 4 stars under the HUD, no police come)");
            delay = 4000;
        }
        case 2:
        {
            SetPlayerWantedLevel(playerid, 0);
            print("[TEST S5] step 2: SetPlayerWantedLevel 0 (phone: stars gone)");
        }
        case 3:
        {
            SetPlayerDrunkLevel(playerid, 10000);
            print("[TEST S5] step 3: SetPlayerDrunkLevel 10000 (phone: camera sways like drunk, walking wobbles, HUD + radar hidden)");
            delay = 6000;
        }
        case 4:
        {
            printf("[TEST S5] step 4: drunk level now %d (lower than 10000: phone lowers it by 1 every frame), SetPlayerDrunkLevel 0 (phone: sway stops)",
                   GetPlayerDrunkLevel(playerid));
            SetPlayerDrunkLevel(playerid, 0);
        }
        case 5:
        {
            SetPlayerFightingStyle(playerid, FIGHT_STYLE_KUNGFU);
            SetPlayerSkillLevel(playerid, WEAPONSKILL_PISTOL, 999);
            if (walker)
            {
                SetPlayerFightingStyle(w, FIGHT_STYLE_BOXING);
                SetPlayerSkillLevel(w, WEAPONSKILL_SAWNOFF_SHOTGUN, 999);
            }
            print("[TEST S5] step 5: your fighting style KUNGFU + pistol skill 999, walker BOXING + sawnoff skill 999 (phone: punch with the attack button = kung fu moves)");
        }
        case 6:
        {
            SetGravity(0.002);
            print("[TEST S5] step 6: SetGravity 0.002 (phone: jump now, you fly higher and fall slowly, 8 s)");
            delay = 8000;
        }
        case 7:
        {
            SetGravity(0.008);
            print("[TEST S5] step 7: SetGravity 0.008 (phone: normal gravity again)");
        }
        case 8:
        {
            SetPlayerVelocity(playerid, 0.0, 0.0, 0.25);
            print("[TEST S5] step 8: SetPlayerVelocity 0 0 0.25 (phone: you are thrown about 4 m up and land)");
            delay = 4000;
        }
        case 9:
        {
            ApplyAnimation(playerid, "DANCING", "dnce_M_a", 4.1, 1, 0, 0, 0, 0);
            print("[TEST S5] step 9: ApplyAnimation DANCING dnce_M_a loop (phone: you dance, 6 s)");
            delay = 6000;
        }
        case 10:
        {
            ClearAnimations(playerid);
            print("[TEST S5] step 10: ClearAnimations (phone: dance stops, you can walk)");
        }
        case 11:
        {
            if (walker)
            {
                ApplyAnimation(w, "ON_LOOKERS", "wave_loop", 4.1, 1, 0, 0, 0, 0, 1);
                print("[TEST S5] step 11: ApplyAnimation walker ON_LOOKERS wave_loop, forcesync (phone: MC_Walker stops and waves, 6 s)");
            }
            else
            {
                print("[TEST S5] step 11: no walker, skipped");
            }
            delay = 6000;
        }
        case 12:
        {
            if (walker)
            {
                ClearAnimations(w, 1);
                print("[TEST S5] step 12: ClearAnimations walker, forcesync (phone: MC_Walker walks again)");
            }
            else
            {
                print("[TEST S5] step 12: no walker, skipped");
            }
        }
        case 13:
        {
            GivePlayerMoney(playerid, 1000);
            printf("[TEST S5] step 13: GivePlayerMoney 1000 (phone: money on the HUD goes up by 1000), server money %d",
                   GetPlayerMoney(playerid));
        }
        case 14:
        {
            ResetPlayerMoney(playerid);
            print("[TEST S5] step 14: ResetPlayerMoney (phone: money on the HUD goes to 0)");
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S5] done");
            printf("[TEST S5] done: id %d, all S5 steps sent by the server", playerid);
            SetPVarInt(playerid, "s5", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s5", step + 1);
    SetTimerEx("TestS5Step", delay, false, "i", playerid);
    return 1;
}

// ---- S5b Special action ----

#if !defined SPECIAL_ACTION_PISSING
    #define SPECIAL_ACTION_PISSING 68
#endif
#define S5B_NPC_SHOW "MC_S5B_SHOW"   // NPC MC_Walker tukar ke rakaman mc_show (npc/mc_walk.pwn)

forward TestS5bStep(playerid);

stock S5bSay(playerid, const text[])
{
    SendClientMessage(playerid, COLOR_TEST, text);
    print(text);
}

// special action + animasi yang server nampak dari sync on-foot telefon (paket 207)
stock S5bReport(playerid, step)
{
    new lib[32], name[32], message[144];
    new index = GetPlayerAnimationIndex(playerid);
    if (index)
    {
        GetAnimationName(index, lib, sizeof lib, name, sizeof name);
    }
    else
    {
        lib = "none";
        name = "none";
    }
    format(message, sizeof message, "[TEST S5B] step %d: special action now %d, animation %d %s:%s, drunk %d", step,
           GetPlayerSpecialAction(playerid), index, lib, name, GetPlayerDrunkLevel(playerid));
    print(message);
}

public TestS5bStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s5b"), delay = 4000, w = WalkerId;
    new bool:walker = (w != INVALID_PLAYER_ID && IsPlayerConnected(w));
    new bool:npc = walker && IsPlayerNPC(w);
    if (step > 1)
    {
        S5bReport(playerid, step);
    }
    switch (step)
    {
        case 1:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_USEJETPACK);
            S5bSay(playerid, "[TEST S5B] step 1: jetpack on your back. Fly with the stick, 8 s");
            delay = 8000;
        }
        case 2:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
            S5bSay(playerid, "[TEST S5B] step 2: jetpack removed (you fall down, no jetpack left on the ground)");
        }
        case 3:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_HANDSUP);
            S5bSay(playerid, "[TEST S5B] step 3: hands up. Open the key panel and press F to put them down");
            delay = 7000;
        }
        case 4:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_USECELLPHONE);
            S5bSay(playerid, "[TEST S5B] step 4: phone at your ear");
            delay = 5000;
        }
        case 5:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_STOPUSECELLPHONE);
            S5bSay(playerid, "[TEST S5B] step 5: phone put away");
            delay = 3000;
        }
        case 6:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_DANCE1);
            S5bSay(playerid, "[TEST S5B] step 6: you dance. Move the stick for dance moves");
            delay = 5000;
        }
        case 7:
        {
            S5bSay(playerid, "[TEST S5B] step 7: still dancing? Now press F to stop");
            delay = 5000;
        }
        case 8:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_DRINK_BEER);
            S5bSay(playerid, "[TEST S5B] step 8: beer in your hand. Tap the punch button to drink (drunk goes up)");
            delay = 6000;
        }
        case 9:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_SMOKE_CIGGY);
            S5bSay(playerid, "[TEST S5B] step 9: cigar in your hand. Punch button = smoke");
            delay = 5000;
        }
        case 10:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_DRINK_WINE);
            S5bSay(playerid, "[TEST S5B] step 10: wine bottle in your hand");
        }
        case 11:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_DRINK_SPRUNK);
            S5bSay(playerid, "[TEST S5B] step 11: sprunk cup in your hand. Press F to drop it");
            delay = 5000;
        }
        case 12:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_PISSING);
            S5bSay(playerid, "[TEST S5B] step 12: pissing (water stream in front). F stops it");
            delay = 5000;
        }
        case 13:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_CUFFED);
            S5bSay(playerid, "[TEST S5B] step 13: cuffed, hands behind your back. Try to run, jump and punch: none work");
            delay = 8000;
        }
        case 14:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_CARRY);
            S5bSay(playerid, "[TEST S5B] step 14: carry pose. Walk around: no running, jumping or punching");
            delay = 8000;
        }
        case 15:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
            S5bSay(playerid, "[TEST S5B] step 15: all special actions removed, you can run and jump again");
            delay = 3000;
        }
        case 16:
        {
            if (npc)
            {
                TellWalker(w, S5B_NPC_SHOW);
                S5bSay(playerid, "[TEST S5B] step 16: watch MC_Walker: phone at his ear");
            }
            else if (walker)
            {
                SetPlayerSpecialAction(w, SPECIAL_ACTION_USECELLPHONE);
                S5bSay(playerid, "[TEST S5B] step 16: walker USECELLPHONE");
            }
            else
            {
                S5bSay(playerid, "[TEST S5B] step 16: no walker, walker steps skipped");
                SetPVarInt(playerid, "s5b", 25);
                SetTimerEx("TestS5bStep", 1000, false, "i", playerid);
                return 1;
            }
        }
        case 17:
        {
            if (!npc && walker)
            {
                SetPlayerSpecialAction(w, SPECIAL_ACTION_HANDSUP);
            }
            S5bSay(playerid, "[TEST S5B] step 17: MC_Walker hands up");
        }
        case 18:
        {
            if (!npc && walker)
            {
                SetPlayerSpecialAction(w, SPECIAL_ACTION_DRINK_BEER);
            }
            S5bSay(playerid, "[TEST S5B] step 18: MC_Walker holds a beer and drinks");
        }
        case 19:
        {
            if (!npc && walker)
            {
                SetPlayerSpecialAction(w, SPECIAL_ACTION_CUFFED);
            }
            S5bSay(playerid, "[TEST S5B] step 19: MC_Walker cuffed, hands behind his back");
        }
        case 20:
        {
            if (!npc && walker)
            {
                SetPlayerSpecialAction(w, SPECIAL_ACTION_CARRY);
            }
            S5bSay(playerid, "[TEST S5B] step 20: MC_Walker carry pose");
        }
        case 21:
        {
            if (!npc && walker)
            {
                SetPlayerSpecialAction(w, SPECIAL_ACTION_PISSING);
            }
            S5bSay(playerid, "[TEST S5B] step 21: MC_Walker pissing");
        }
        case 22:
        {
            if (!npc && walker)
            {
                SetPlayerSpecialAction(w, SPECIAL_ACTION_DANCE1);
            }
            S5bSay(playerid, "[TEST S5B] step 22: MC_Walker dances");
        }
        case 23:
        {
            if (!npc && walker)
            {
                SetPlayerSpecialAction(w, SPECIAL_ACTION_USEJETPACK);
            }
            S5bSay(playerid, "[TEST S5B] step 23: MC_Walker flies up with a jetpack");
        }
        case 24:
        {
            if (!npc && walker)
            {
                SetPlayerSpecialAction(w, SPECIAL_ACTION_NONE);
            }
            S5bSay(playerid, "[TEST S5B] step 24: MC_Walker back to normal, walks again");
            delay = 3000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S5B] done");
            printf("[TEST S5B] done: id %d, all S5B steps sent by the server", playerid);
            SetPVarInt(playerid, "s5b", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s5b", step + 1);
    SetTimerEx("TestS5bStep", delay, false, "i", playerid);
    return 1;
}

// panel kekunci telefon (ALT F 2 + Y N H): kekunci dari sync on-foot
public OnPlayerKeyStateChange(playerid, newkeys, oldkeys)
{
    // S9f: KEY_FIRE MC_Walker (bot CI / NPC / telefon kedua) dengan senjata projektil / kawasan sampai server
    if (S9fWatch && playerid == WalkerId && (newkeys & KEY_FIRE) && !(oldkeys & KEY_FIRE))
    {
        printf("[TEST S9F] OnPlayerKeyStateChange: MC_Walker KEY_FIRE down with weapon %d", GetPlayerWeapon(playerid));
    }
    // S9j: kekunci hidraulik pemandu Savanna (sync 200): hon KEY_CROUCH, KEY_ANALOG_UP / DOWN / LEFT / RIGHT baru
    if (S9jWatch && GetPlayerState(playerid) == PLAYER_STATE_DRIVER &&
        GetVehicleModel(GetPlayerVehicleID(playerid)) == 567)
    {
        new name[MAX_PLAYER_NAME];
        GetPlayerName(playerid, name, sizeof name);
        if ((newkeys & KEY_CROUCH) && !(oldkeys & KEY_CROUCH))
        {
            printf("[TEST S9J] keys: %s driver of model 567 pressed KEY_CROUCH", name);
        }
        if ((newkeys & KEY_ANALOG_UP) && !(oldkeys & KEY_ANALOG_UP))
        {
            printf("[TEST S9J] keys: %s driver of model 567 pressed KEY_ANALOG_UP", name);
        }
        if ((newkeys & KEY_ANALOG_DOWN) && !(oldkeys & KEY_ANALOG_DOWN))
        {
            printf("[TEST S9J] keys: %s driver of model 567 pressed KEY_ANALOG_DOWN", name);
        }
        if ((newkeys & KEY_ANALOG_LEFT) && !(oldkeys & KEY_ANALOG_LEFT))
        {
            printf("[TEST S9J] keys: %s driver of model 567 pressed KEY_ANALOG_LEFT", name);
        }
        if ((newkeys & KEY_ANALOG_RIGHT) && !(oldkeys & KEY_ANALOG_RIGHT))
        {
            printf("[TEST S9J] keys: %s driver of model 567 pressed KEY_ANALOG_RIGHT", name);
        }
    }
    // S9i: nitro MC_Walker (KEY_FIRE pemandu dalam sync 200)
    if (S9iWatch && playerid == WalkerId && (newkeys & KEY_FIRE) && !(oldkeys & KEY_FIRE) && IsPlayerInAnyVehicle(playerid))
    {
        printf("[TEST S9I] OnPlayerKeyStateChange: MC_Walker KEY_FIRE down in vehicle model %d",
               GetVehicleModel(GetPlayerVehicleID(playerid)));
    }
    if (IsPlayerNPC(playerid))
    {
        return 1;
    }
    // S9g: senjata kenderaan udara pemandu (sync 200): KEY_ACTION (L1) / KEY_FIRE (Circle) / KEY_HANDBRAKE (R1) baru
    new s9g = GetPVarInt(playerid, "s9g");
    if (s9g > 1 && s9g < 99 && GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
    {
        new model = GetVehicleModel(GetPlayerVehicleID(playerid));
        if (model == 425 || model == 520)
        {
            new name[MAX_PLAYER_NAME];
            GetPlayerName(playerid, name, sizeof name);
            if ((newkeys & KEY_ACTION) && !(oldkeys & KEY_ACTION))
            {
                printf("[TEST S9G] keys: %s driver of model %d pressed KEY_ACTION", name, model);
            }
            if ((newkeys & KEY_FIRE) && !(oldkeys & KEY_FIRE))
            {
                printf("[TEST S9G] keys: %s driver of model %d pressed KEY_FIRE", name, model);
            }
            if ((newkeys & KEY_HANDBRAKE) && !(oldkeys & KEY_HANDBRAKE))
            {
                printf("[TEST S9G] keys: %s driver of model %d pressed KEY_HANDBRAKE", name, model);
            }
        }
    }
    // S9h: kekunci turret pemandu (sync 200): KEY_FIRE (Circle) / KEY_ACTION (L1) baru, Rhino / bomba / SWAT / RC Tiger
    new s9h = GetPVarInt(playerid, "s9h");
    if (s9h > 1 && s9h < 99 && GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
    {
        new model = GetVehicleModel(GetPlayerVehicleID(playerid));
        if (model == 432 || model == 407 || model == 601 || model == 564)
        {
            new name[MAX_PLAYER_NAME];
            GetPlayerName(playerid, name, sizeof name);
            if ((newkeys & KEY_FIRE) && !(oldkeys & KEY_FIRE))
            {
                printf("[TEST S9H] keys: %s driver of model %d pressed KEY_FIRE", name, model);
            }
            if ((newkeys & KEY_ACTION) && !(oldkeys & KEY_ACTION))
            {
                printf("[TEST S9H] keys: %s driver of model %d pressed KEY_ACTION", name, model);
            }
        }
    }
    // S16: butang semasa menonton (sync 212)
    if (S16Watch && GetPlayerState(playerid) == PLAYER_STATE_SPECTATING)
    {
        new const keys[5] = {KEY_FIRE, KEY_HANDBRAKE, KEY_SPRINT, KEY_JUMP, KEY_SECONDARY_ATTACK};
        new const labels[5][24] = {"KEY_FIRE shoot", "KEY_HANDBRAKE aim", "KEY_SPRINT", "KEY_JUMP", "KEY_SECONDARY_ATTACK F"};
        for (new i = 0; i < sizeof keys; i++)
        {
            if ((newkeys & keys[i]) && !(oldkeys & keys[i]))
            {
                printf("[TEST S16] spectator pressed %s", labels[i]);
            }
        }
    }
    // S8d: tembak drive-by penumpang (sync 211 kekunci FIRE) semasa langkah 2-3 /s8d
    new s8d = GetPVarInt(playerid, "s8d");
    if (s8d >= 3 && s8d <= 4 && (newkeys & KEY_FIRE) && !(oldkeys & KEY_FIRE) &&
        GetPlayerState(playerid) == PLAYER_STATE_PASSENGER)
    {
        S8dFire[playerid]++;
    }
    // S9d: drive-by pemandu (sync 200: KEY_LOOK_LEFT + KEY_FIRE) lepas langkah 5 /s9d, sekali
    new s9d = GetPVarInt(playerid, "s9d");
    if (s9d >= 5 && s9d <= 7 && (newkeys & KEY_LOOK_LEFT) && (newkeys & KEY_FIRE) &&
        GetPlayerState(playerid) == PLAYER_STATE_DRIVER && !GetPVarInt(playerid, "s9dkeys"))
    {
        new name[MAX_PLAYER_NAME];
        GetPlayerName(playerid, name, sizeof name);
        SetPVarInt(playerid, "s9dkeys", 1);
        printf("[TEST S9D] OnPlayerKeyStateChange: %s drive-by keys LOOK_LEFT + FIRE as the driver, weapon %d", name,
               GetPlayerWeapon(playerid));
    }
    new const watch[6] = {KEY_SECONDARY_ATTACK, KEY_WALK, KEY_SUBMISSION, KEY_YES, KEY_NO, KEY_CTRL_BACK};
    new const names[6][24] = {"KEY_SECONDARY_ATTACK F", "KEY_WALK ALT", "KEY_SUBMISSION 2", "KEY_YES Y", "KEY_NO N",
                              "KEY_CTRL_BACK H"};
    for (new i = 0; i < sizeof watch; i++)
    {
        if ((newkeys & watch[i]) && !(oldkeys & watch[i]))
        {
            printf("[TEST S5B] key down id %d: %s (keys %d)", playerid, names[i], newkeys);
        }
    }
    return 1;
}

// ---- S5c aim + senjata ----

#define S5C_NPC_AIM "MC_S5C_AIM"   // NPC MC_Walker tukar ke rakaman mc_aim (npc/mc_walk.pwn)

forward TestS5cStep(playerid);

new bool:S5cWatch;              // urutan /s5c sedang jalan: OnPlayerUpdate catat aim + sasaran
new S5cAimMode[MAX_PLAYERS];    // mod kamera bidik terakhir yang server nampak (0 = belum)
new S5cTarget[MAX_PLAYERS];     // id sasaran kunci + 1 (0 = belum)

stock S5cIsAimMode(mode)
{
    // 7 sniper, 8 roket, 34 senapang orang pertama, 46 kamera, 51 roket pencari haba, 53 bidik senjata lain
    return mode == 7 || mode == 8 || mode == 34 || mode == 46 || mode == 51 || mode == 53;
}

public OnPlayerUpdate(playerid)
{
    if (S5cWatch)
    {
        new mode = GetPlayerCameraMode(playerid);
        if (S5cIsAimMode(mode))
        {
            S5cAimMode[playerid] = mode;
        }
        new target = GetPlayerTargetPlayer(playerid);
        if (target != INVALID_PLAYER_ID)
        {
            S5cTarget[playerid] = target + 1;
        }
    }
    return 1;
}

// senjata + peluru satu slot yang server nampak (GivePlayerWeapon server + paket 204 telefon), senjata di tangan
// (sync 207), aim + sasaran sejak laporan lepas (203 + 204)
stock S5cReport(playerid, step, slot)
{
    new weapon, ammo, message[192], tname[MAX_PLAYER_NAME] = "none";
    GetPlayerWeaponData(playerid, slot, weapon, ammo);
    new target = S5cTarget[playerid] - 1;
    if (target >= 0 && IsPlayerConnected(target))
    {
        GetPlayerName(target, tname, sizeof tname);
    }
    format(message, sizeof message,
           "[TEST S5C] step %d: server sees weapon %d ammo %d in slot %d, armed %d, aimed: camera mode %d, target %d (%s), weapon state %d",
           step, weapon, ammo, slot, GetPlayerWeapon(playerid), S5cAimMode[playerid], target, tname,
           GetPlayerWeaponState(playerid));
    print(message);
    S5cAimMode[playerid] = 0;
    S5cTarget[playerid] = 0;
}

public TestS5cStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        S5cWatch = false;
        return 0;
    }
    new step = GetPVarInt(playerid, "s5c"), delay = 4000, w = WalkerId, message[144];
    new bool:walker = (w != INVALID_PLAYER_ID && IsPlayerConnected(w));
    new bool:npc = walker && IsPlayerNPC(w);
    switch (step)
    {
        case 1:
        {
            GivePlayerWeapon(playerid, WEAPON_DEAGLE, 50);
            S5bSay(playerid, "[TEST S5C] step 1: Desert Eagle, 50 bullets. Aim at MC_Walker (target button) and shoot a few times");
            delay = 9000;
        }
        case 2:
        {
            S5cReport(playerid, step, 2);
            GivePlayerWeapon(playerid, WEAPON_M4, 200);
            S5bSay(playerid, "[TEST S5C] step 2: M4, 200 bullets. Hold aim for a while (free aim or lock on)");
            delay = 8000;
        }
        case 3:
        {
            S5cReport(playerid, step, 5);
            SetPlayerArmedWeapon(playerid, WEAPON_DEAGLE);
            S5bSay(playerid, "[TEST S5C] step 3: SetPlayerArmedWeapon: Desert Eagle back in your hand");
        }
        case 4:
        {
            S5cReport(playerid, step, 2);
            SetPlayerAmmo(playerid, WEAPON_M4, 30);
            S5bSay(playerid, "[TEST S5C] step 4: SetPlayerAmmo: M4 now 30 bullets. Switch to the M4 to see it");
            delay = 6000;
        }
        case 5:
        {
            S5cReport(playerid, step, 5);
            ResetPlayerWeapons(playerid);
            S5bSay(playerid, "[TEST S5C] step 5: ResetPlayerWeapons: all your weapons are gone");
        }
        case 6:
        {
            S5cReport(playerid, step, 5);
            if (npc)
            {
                TellWalker(w, S5C_NPC_AIM);
                S5bSay(playerid, "[TEST S5C] step 6: watch MC_Walker: M4 in his hand");
            }
            else if (walker)
            {
                GivePlayerWeapon(w, WEAPON_M4, 500);
                S5bSay(playerid, "[TEST S5C] step 6: watch MC_Walker: M4 in his hand");
            }
            else
            {
                S5bSay(playerid, "[TEST S5C] step 6: no walker, walker steps skipped");
                SetPVarInt(playerid, "s5c", 11);
                SetTimerEx("TestS5cStep", 1000, false, "i", playerid);
                return 1;
            }
            S5cAimMode[w] = 0;
        }
        case 7:
        {
            if (!npc && walker)
            {
                SendClientMessage(w, COLOR_TEST, "[TEST S5C] walker: aim now");
            }
            S5bSay(playerid, "[TEST S5C] step 7: MC_Walker aims his M4 (arms up, gun pointing forward)");
        }
        case 8:
        {
            if (walker)
            {
                format(message, sizeof message, "[TEST S5C] step 8: walker camera mode %d seen while aiming, weapon %d",
                       S5cAimMode[w], GetPlayerWeapon(w));
                print(message);
            }
            if (!npc && walker)
            {
                SendClientMessage(w, COLOR_TEST, "[TEST S5C] walker: fire now");
            }
            S5bSay(playerid, "[TEST S5C] step 8: MC_Walker shoots: gun flash, smoke, sound, shells. No bullets yet (S9)");
        }
        case 9:
        {
            if (!npc && walker)
            {
                GivePlayerWeapon(w, WEAPON_DEAGLE, 100);
                SendClientMessage(w, COLOR_TEST, "[TEST S5C] walker: deagle now");
            }
            S5bSay(playerid, "[TEST S5C] step 9: MC_Walker shoots a Desert Eagle");
        }
        case 10:
        {
            if (!npc && walker)
            {
                ResetPlayerWeapons(w);
            }
            S5bSay(playerid, "[TEST S5C] step 10: MC_Walker unarmed again, walks normally");
            delay = 3000;
        }
        default:
        {
            S5cWatch = false;
            SendClientMessage(playerid, COLOR_OK, "[TEST S5C] done");
            printf("[TEST S5C] done: id %d, all S5C steps sent by the server", playerid);
            SetPVarInt(playerid, "s5c", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s5c", step + 1);
    SetTimerEx("TestS5cStep", delay, false, "i", playerid);
    return 1;
}

// ---- S6a kenderaan ----

forward TestS6Step(playerid);

new S6Vehicle[MAX_PLAYERS];        // kenderaan yang diuji (dari langkah 2)
new Float:S6Start[MAX_PLAYERS][3];  // kedudukan kenderaan di langkah 2
new S6Entered[MAX_PLAYERS], S6Exited[MAX_PLAYERS];  // OnPlayerEnterVehicle / OnPlayerExitVehicle sejak /s6

stock S6StateName(pstate)
{
    new name[16];
    switch (pstate)
    {
        case PLAYER_STATE_ONFOOT: name = "on foot";
        case PLAYER_STATE_DRIVER: name = "driver";
        case PLAYER_STATE_PASSENGER: name = "passenger";
        case PLAYER_STATE_WASTED: name = "wasted";
        case PLAYER_STATE_SPAWNED: name = "spawned";
        default: name = "other";
    }
    return name;
}

public OnPlayerEnterVehicle(playerid, vehicleid, ispassenger)
{
    printf("[TEST S6] OnPlayerEnterVehicle id %d vehicle %d (model %d) passenger %d", playerid, vehicleid,
           GetVehicleModel(vehicleid), ispassenger);
    S6Entered[playerid]++;
    return 1;
}

public OnPlayerExitVehicle(playerid, vehicleid)
{
    printf("[TEST S6] OnPlayerExitVehicle id %d vehicle %d", playerid, vehicleid);
    S6Exited[playerid]++;
    return 1;
}

public OnPlayerStateChange(playerid, newstate, oldstate)
{
    if (S9kWatch)
    {
        new name[MAX_PLAYER_NAME];
        GetPlayerName(playerid, name, sizeof name);
        printf("[TEST S9K] state %s: %d -> %d", name, oldstate, newstate);
    }
    if (S16Watch && !IsPlayerNPC(playerid) && playerid != WalkerId)
    {
        printf("[TEST S16] state %d -> %d%s", oldstate, newstate, newstate == PLAYER_STATE_SPECTATING ? " (spectating)" : "");
    }
    if (newstate == PLAYER_STATE_DRIVER || newstate == PLAYER_STATE_PASSENGER || oldstate == PLAYER_STATE_DRIVER ||
        oldstate == PLAYER_STATE_PASSENGER)
    {
        new oldname[16], newname[16];
        oldname = S6StateName(oldstate);
        newname = S6StateName(newstate);
        printf("[TEST S6] state id %d: %d (%s) -> %d (%s), vehicle %d", playerid, oldstate, oldname, newstate, newname,
               GetPlayerVehicleID(playerid));
    }
    return 1;
}

// keadaan pemain + kenderaan yang server nampak (sync 200 / 211 / 207)
stock S6Report(playerid, step, const extra[])
{
    new message[192], v = GetPlayerVehicleID(playerid), pstate = GetPlayerState(playerid), Float:x, Float:y, Float:z,
        Float:health;
    if (v)
    {
        GetVehiclePos(v, x, y, z);
        GetVehicleHealth(v, health);
    }
    format(message, sizeof message,
           "[TEST S6] step %d: state %d (%s), vehicle %d, seat %d, pos (%.1f, %.1f, %.1f), health %.0f%s",
           step, pstate, S6StateName(pstate), v, GetPlayerVehicleSeat(playerid), x, y, z, health, extra);
    print(message);
}

stock Float:S6Distance(v, Float:x, Float:y, Float:z)
{
    new Float:px, Float:py, Float:pz;
    GetVehiclePos(v, px, py, pz);
    return floatsqroot((px - x) * (px - x) + (py - y) * (py - y) + (pz - z) * (pz - z));
}

public TestS6Step(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s6"), delay = 4000, v = S6Vehicle[playerid], message[144], extra[96],
        Float:value;
    switch (step)
    {
        case 1:
        {
            S6Entered[playerid] = 0;
            S6Exited[playerid] = 0;
            S5bSay(playerid, "[TEST S6] step 1: walk to the cars on the road north of the spawn, get in the red Infernus (car button)");
            delay = 10000;
        }
        case 2:
        {
            v = GetPlayerVehicleID(playerid);
            if (!v)
            {
                // tak sempat / tak naik: PutPlayerInVehicle supaya langkah seterusnya tetap jalan
                PutPlayerInVehicle(playerid, S6Car, 0);
                v = S6Car;
                format(extra, sizeof extra, ", not in a vehicle: PutPlayerInVehicle %d, OnPlayerEnterVehicle %d", v,
                       S6Entered[playerid]);
            }
            else
            {
                format(extra, sizeof extra, ", OnPlayerEnterVehicle %d", S6Entered[playerid]);
            }
            S6Report(playerid, step, extra);
            S6Vehicle[playerid] = v;
            GetVehiclePos(v, S6Start[playerid][0], S6Start[playerid][1], S6Start[playerid][2]);
            S5bSay(playerid, "[TEST S6] step 2: drive forward a little (accelerate), then stop");
            delay = 7000;
        }
        case 3:
        {
            format(extra, sizeof extra, ", moved %.1f m",
                   S6Distance(v, S6Start[playerid][0], S6Start[playerid][1], S6Start[playerid][2]));
            S6Report(playerid, step, extra);
            SetVehicleHealth(v, 500.0);
            S5bSay(playerid, "[TEST S6] step 3: SetVehicleHealth 500: smoke from the engine");
        }
        case 4:
        {
            GetVehicleHealth(v, value);
            format(message, sizeof message, "[TEST S6] step 4: vehicle health %.0f (500 = the phone applied it)", value);
            print(message);
            SetVehiclePos(v, S6Start[playerid][0], S6Start[playerid][1], S6Start[playerid][2] + 0.5);
            S5bSay(playerid, "[TEST S6] step 4: SetVehiclePos: the car jumps back to where you got in");
        }
        case 5:
        {
            format(extra, sizeof extra, ", %.1f m from the start",
                   S6Distance(v, S6Start[playerid][0], S6Start[playerid][1], S6Start[playerid][2]));
            S6Report(playerid, step, extra);
            SetVehicleZAngle(v, 180.0);
            S5bSay(playerid, "[TEST S6] step 5: SetVehicleZAngle 180: the car turns to face south");
        }
        case 6:
        {
            GetVehicleZAngle(v, value);
            format(message, sizeof message, "[TEST S6] step 6: z angle %.0f", value);
            print(message);
            SetVehicleVelocity(v, 0.0, 0.0, 0.2);
            SetVehicleAngularVelocity(v, 0.0, 0.0, 0.05);
            S5bSay(playerid, "[TEST S6] step 6: SetVehicleVelocity + SetVehicleAngularVelocity: the car hops up about 2 m and turns");
        }
        case 7:
        {
            S6Report(playerid, step, "");
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S6] step 7: RemovePlayerFromVehicle: you get out (exit animation)");
            delay = 5000;
        }
        case 8:
        {
            format(extra, sizeof extra, ", OnPlayerExitVehicle %d (0 = like SA-MP PC)", S6Exited[playerid]);
            S6Report(playerid, step, extra);
            PutPlayerInVehicle(playerid, S6Car2, 0);
            S5bSay(playerid, "[TEST S6] step 8: PutPlayerInVehicle: you are in the white Sultan as the driver");
        }
        case 9:
        {
            S6Report(playerid, step, "");
            PutPlayerInVehicle(playerid, S6Car2, 1);
            S5bSay(playerid, "[TEST S6] step 9: PutPlayerInVehicle seat 1: you move to the passenger seat");
        }
        case 10:
        {
            S6Report(playerid, step, "");
            S5bSay(playerid, "[TEST S6] step 10: get out yourself (car button)");
            delay = 6000;
        }
        case 11:
        {
            format(extra, sizeof extra, ", OnPlayerExitVehicle %d", S6Exited[playerid]);
            S6Report(playerid, step, extra);
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S6] done");
            printf("[TEST S6] done: id %d, all S6 steps sent by the server", playerid);
            SetPVarInt(playerid, "s6", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s6", step + 1);
    SetTimerEx("TestS6Step", delay, false, "i", playerid);
    return 1;
}

// ---- S6b pemain lain dalam kenderaan ----

// Sultan diletak di jalan MC_Walker (y -1674, hujung timur), muka ke barat: tempat mula rakaman NPC mc_drive
// (npc/make_rec.py "drive")
#define S6B_START_X 2507.5
#define S6B_START_Y -1674.0
#define S6B_START_Z 13.4

forward TestS6bStep(playerid);

// keadaan MC_Walker + Sultan yang server nampak (sync 200 / 211 / 207 walker)
stock S6bReport(step, w, const extra[])
{
    new message[200], pstate = GetPlayerState(w), Float:x, Float:y, Float:z, Float:health;
    GetVehiclePos(S6Car2, x, y, z);
    GetVehicleHealth(S6Car2, health);
    format(message, sizeof message,
           "[TEST S6B] step %d: walker state %d (%s), vehicle %d, seat %d, Sultan at (%.1f, %.1f, %.1f) %.1f m from the start, health %.0f%s",
           step, pstate, S6StateName(pstate), GetPlayerVehicleID(w), GetPlayerVehicleSeat(w), x, y, z,
           S6Distance(S6Car2, S6B_START_X, S6B_START_Y, S6B_START_Z), health, extra);
    print(message);
}

public TestS6bStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s6b"), delay = 5000, w = WalkerId, extra[96];
    new bool:walker = (w != INVALID_PLAYER_ID && IsPlayerConnected(w));
    new bool:npc = walker && IsPlayerNPC(w);
    if (step > 1 && step < 99 && !walker)
    {
        S5bSay(playerid, "[TEST S6B] MC_Walker left: sequence stopped");
        SetPVarInt(playerid, "s6b", 99);
        return 1;
    }
    switch (step)
    {
        case 1:
        {
            if (!walker)
            {
                S5bSay(playerid, "[TEST S6B] no walker: S6B needs MC_Walker (NPC or a second client named MC_Walker)");
                SetPVarInt(playerid, "s6b", 99);
                SetTimerEx("TestS6bStep", 1000, false, "i", playerid);
                return 1;
            }
            // kau keluar dulu, Sultan diletak di jalan MC_Walker (hujung timur), muka ke barat, nyawa penuh
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            SetVehiclePos(S6Car2, S6B_START_X, S6B_START_Y, S6B_START_Z);
            SetVehicleZAngle(S6Car2, 90.0);
            SetVehicleHealth(S6Car2, 1000.0);
            S6Entered[w] = 0;
            S6Exited[w] = 0;
            S5bSay(playerid, "[TEST S6B] step 1: the white Sultan moves to MC_Walker's road (east end). Stand on the side and watch");
            delay = 3000;
        }
        case 2:
        {
            SeatWalker(w, S6Car2, 0);
            if (npc)
            {
                S5bSay(playerid, "[TEST S6B] step 2: MC_Walker sits in the Sultan as the driver, drives west, stops, then reverses back");
            }
            else
            {
                SendClientMessage(w, COLOR_TEST, "[TEST S6B] walker: drive now (forward a little, stop, then reverse back)");
                S5bSay(playerid, "[TEST S6B] step 2: MC_Walker sits in the Sultan as the driver and drives forward a little");
            }
            delay = 10000;
        }
        case 3:
        {
            S6bReport(step, w, "");
            if (npc)
            {
                // rakaman NPC tulis nyawa 600 dari saat berhenti (SetVehicleHealth tiada kesan: NPC hantar nyawa rakaman)
                S5bSay(playerid, "[TEST S6B] step 3: MC_Walker stopped: engine smoke (health 600 in his sync). Next he reverses back");
                delay = 9500;
            }
            else
            {
                SetVehicleHealth(S6Car2, 600.0);
                S5bSay(playerid, "[TEST S6B] step 3: SetVehicleHealth 600 on the Sultan: light smoke from the engine");
            }
        }
        case 4:
        {
            S6bReport(step, w, "");
            if (npc)
            {
                S5bSay(playerid, "[TEST S6B] step 4: passenger step skipped (an NPC sends no passenger sync)");
                delay = 1000;
            }
            else
            {
                SeatWalker(w, S6Car2, 1);
                S5bSay(playerid, "[TEST S6B] step 4: PutPlayerInVehicle seat 1: MC_Walker moves to the front passenger seat");
            }
        }
        case 5:
        {
            S6bReport(step, w, "");
            UnseatWalker(w);
            S5bSay(playerid, "[TEST S6B] step 5: RemovePlayerFromVehicle: MC_Walker pops out beside the Sultan and walks again");
        }
        case 6:
        {
            S6bReport(step, w, "");
            if (npc)
            {
                S5bSay(playerid, "[TEST S6B] steps 6-7 skipped: an NPC cannot use the car button (test them with a second client)");
                SetPVarInt(playerid, "s6b", 99);
                SetTimerEx("TestS6bStep", 1000, false, "i", playerid);
                return 1;
            }
            SendClientMessage(w, COLOR_TEST, "[TEST S6B] walker: enter now (walk to the white Sultan, car button)");
            S5bSay(playerid, "[TEST S6B] step 6: MC_Walker gets into the Sultan himself: door opens, he sits (enter animation)");
            delay = 6000;
        }
        case 7:
        {
            format(extra, sizeof extra, ", OnPlayerEnterVehicle %d", S6Entered[w]);
            S6bReport(step, w, extra);
            SendClientMessage(w, COLOR_TEST, "[TEST S6B] walker: exit now (car button)");
            S5bSay(playerid, "[TEST S6B] step 7: MC_Walker gets out himself: door opens, he steps out (exit animation)");
        }
        case 8:
        {
            format(extra, sizeof extra, ", OnPlayerExitVehicle %d", S6Exited[w]);
            S6bReport(step, w, extra);
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S6B] done");
            printf("[TEST S6B] done: id %d, all S6B steps sent by the server", playerid);
            SetPVarInt(playerid, "s6b", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s6b", step + 1);
    SetTimerEx("TestS6bStep", delay, false, "i", playerid);
    return 1;
}

// ---- S6c naik sebagai penumpang (butang kerusi / kekunci G) ----

// Sultan di hujung timur jalan MC_Walker (macam S6B), muka ke barat. Langkah 1: kau 11 m ke timur (lebih 8 m: tiada butang),
// langkah 2: kau 2.5 m di sisi selatan. Kenderaan lain > 10 m dari situ.
#define S6C_CAR_X 2507.5
#define S6C_CAR_Y -1674.0
#define S6C_CAR_Z 13.4

forward TestS6cStep(playerid);

stock S6cReport(playerid, step, const extra[])
{
    new message[160], pstate = GetPlayerState(playerid), name[16];
    name = S6StateName(pstate);
    format(message, sizeof message, "[TEST S6C] step %d: state %d (%s), vehicle %d, seat %d%s", step, pstate, name,
           GetPlayerVehicleID(playerid), GetPlayerVehicleSeat(playerid), extra);
    print(message);
}

public TestS6cStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s6c"), delay = 4000, extra[64];
    switch (step)
    {
        case 1:
        {
            // Sultan kosong + nyawa penuh di hujung jalan, kau 11 m ke timur menghadap ke barat (kereta depan kamera)
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            if (WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId) && GetPlayerVehicleID(WalkerId) == S6Car2)
            {
                RemovePlayerFromVehicle(WalkerId);
            }
            SetVehiclePos(S6Car2, S6C_CAR_X, S6C_CAR_Y, S6C_CAR_Z);
            SetVehicleZAngle(S6Car2, 90.0);
            SetVehicleHealth(S6Car2, 1000.0);
            SetPlayerPos(playerid, S6C_CAR_X + 11.0, S6C_CAR_Y - 2.5, S6C_CAR_Z);
            SetPlayerFacingAngle(playerid, 90.0);
            SetCameraBehindPlayer(playerid);
            S6Entered[playerid] = 0;
            S6Exited[playerid] = 0;
            S5bSay(playerid, "[TEST S6C] step 1: the white Sultan is 11 m west of you: too far, no passenger seat button yet");
        }
        case 2:
        {
            SetPlayerPos(playerid, S6C_CAR_X, S6C_CAR_Y - 2.5, S6C_CAR_Z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetCameraBehindPlayer(playerid);
            S5bSay(playerid, "[TEST S6C] step 2: you stand beside the Sultan: press the seat button left of the car button (PC: G)");
            delay = 10000;
        }
        case 3:
        {
            format(extra, sizeof extra, ", OnPlayerEnterVehicle %d", S6Entered[playerid]);
            S6cReport(playerid, step, extra);
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S6C] step 3: RemovePlayerFromVehicle: you get out, the seat button is back");
            S6Entered[playerid] = 0;
        }
        case 4:
        {
            S6cReport(playerid, step, "");
            S5bSay(playerid, "[TEST S6C] step 4: press the car button of GTA (PC: F or ENTER): you are the driver");
            delay = 10000;
        }
        case 5:
        {
            format(extra, sizeof extra, ", OnPlayerEnterVehicle %d", S6Entered[playerid]);
            S6cReport(playerid, step, extra);
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S6C] step 5: RemovePlayerFromVehicle: you get out");
            delay = 3000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S6C] done");
            printf("[TEST S6C] done: id %d, all S6C steps sent by the server", playerid);
            SetPVarInt(playerid, "s6c", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s6c", step + 1);
    SetTimerEx("TestS6cStep", delay, false, "i", playerid);
    return 1;
}

// ---- S7a keadaan kenderaan ----

// Buffalo ujian di hujung timur jalan MC_Walker (12.5 m ke timur Sultan S6C), muka ke barat. Kau 6 m di selatan
// menghadap ke utara (kereta depan kamera). Langkah 13: kereta dialih 25 m ke timur sebelum meletup (kau selamat).
#define S7_CAR_X 2520.0
#define S7_CAR_Y -1674.0
#define S7_CAR_Z 13.4

forward TestS7Step(playerid);

new S7Car = INVALID_VEHICLE_ID;
new S7DamageUpdates, S7Deaths, S7Killer = INVALID_PLAYER_ID;

stock S7Params(step)
{
    new engine, lights, alarm, doors, bonnet, boot, objective, message[160];
    GetVehicleParamsEx(S7Car, engine, lights, alarm, doors, bonnet, boot, objective);
    format(message, sizeof message,
           "[TEST S7] step %d: server params engine %d, lights %d, alarm %d, locked %d, bonnet %d, boot %d, objective %d",
           step, engine, lights, alarm, doors, bonnet, boot, objective);
    print(message);
}

stock S7Damage(step, const label[])
{
    new panels, doors, lights, tyres, message[160];
    GetVehicleDamageStatus(S7Car, panels, doors, lights, tyres);
    format(message, sizeof message, "[TEST S7] step %d: %s panels %08x, doors %08x, lights %02x, tyres %02x", step,
           label, panels, doors, lights, tyres);
    print(message);
}

// OnVehicleDamageStatusUpdate: pemandu hantar RPC 106 (kerosakan kenderaan dia berubah)
public OnVehicleDamageStatusUpdate(vehicleid, playerid)
{
    new panels, doors, lights, tyres;
    GetVehicleDamageStatus(vehicleid, panels, doors, lights, tyres);
    printf("[TEST S7] OnVehicleDamageStatusUpdate vehicle %d by id %d: panels %08x, doors %08x, lights %02x, tyres %02x",
           vehicleid, playerid, panels, doors, lights, tyres);
    if (vehicleid == S7Car)
    {
        S7DamageUpdates++;
    }
    return 1;
}

// OnVehicleDeath: client pertama yang hantar RPC 136 (open.mp: bila kenderaan tiada orang)
public OnVehicleDeath(vehicleid, killerid)
{
    new name[MAX_PLAYER_NAME] = "?";
    if (IsPlayerConnected(killerid))
    {
        GetPlayerName(killerid, name, sizeof name);
    }
    printf("[TEST S7] OnVehicleDeath vehicle %d killer %d (%s)", vehicleid, killerid, name);
    if (vehicleid == S7Car)
    {
        S7Deaths++;
        S7Killer = killerid;
    }
    return 1;
}

public OnVehicleSpawn(vehicleid)
{
    if (vehicleid == S7Car)
    {
        printf("[TEST S7] OnVehicleSpawn vehicle %d (respawned)", vehicleid);
    }
    return 1;
}

public OnVehicleStreamIn(vehicleid, forplayerid)
{
    if (vehicleid == S7Car)
    {
        printf("[TEST S7] OnVehicleStreamIn vehicle %d for id %d", vehicleid, forplayerid);
    }
    return 1;
}

public OnVehicleStreamOut(vehicleid, forplayerid)
{
    if (vehicleid == S7Car)
    {
        printf("[TEST S7] OnVehicleStreamOut vehicle %d for id %d", vehicleid, forplayerid);
    }
    return 1;
}

public TestS7Step(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s7"), delay = 4000, message[144];
    switch (step)
    {
        case 1:
        {
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            if (S7Car != INVALID_VEHICLE_ID)
            {
                DestroyVehicle(S7Car);
            }
            // Buffalo hitam + jalur putih, respawn 120 s (tak respawn sendiri semasa ujian)
            S7Car = CreateVehicle(402, S7_CAR_X, S7_CAR_Y, S7_CAR_Z, 90.0, 0, 1, 120);
            S7DamageUpdates = 0;
            S7Deaths = 0;
            S7Killer = INVALID_PLAYER_ID;
            SetPlayerPos(playerid, S7_CAR_X, S7_CAR_Y - 6.0, S7_CAR_Z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetCameraBehindPlayer(playerid);
            printf("[TEST S7] step 1: Buffalo %d created at the east end of the street (respawn delay 120 s)", S7Car);
            S5bSay(playerid, "[TEST S7] step 1: a black Buffalo stands 6 m north of you");
        }
        case 2:
        {
            SetVehicleParamsEx(S7Car, 1, 1, 0, 0, 1, 1, 1);
            S7Params(step);
            S5bSay(playerid, "[TEST S7] step 2: engine on (sound), headlights on, bonnet + boot open, arrow + radar blip (objective)");
        }
        case 3:
        {
            SetVehicleParamsCarDoors(S7Car, 1, 1, 0, 0);
            SetVehicleParamsCarWindows(S7Car, 0, 0, 1, 1);
            S5bSay(playerid, "[TEST S7] step 3: both front doors open, both front windows down");
        }
        case 4:
        {
            SetVehicleParamsCarDoors(S7Car, 0, 0, 0, 0);
            SetVehicleParamsCarWindows(S7Car, 1, 1, 1, 1);
            SetVehicleParamsEx(S7Car, 0, 0, 1, 1, 0, 0, 0);
            S7Params(step);
            S5bSay(playerid, "[TEST S7] step 4: doors + windows shut, engine + lights off, arrow gone, ALARM on, doors locked");
            delay = 5000;
        }
        case 5:
        {
            SetVehicleParamsEx(S7Car, 0, 0, 0, 1, 0, 0, 0);
            UpdateVehicleDamageStatus(S7Car, 0x03310000, 0x00020204, 0x05, 0x0A);
            S7Damage(step, "damage set:");
            S5bSay(playerid, "[TEST S7] step 5: alarm off. Damage: bumpers + bonnet gone, windscreen cracked, front lights + front tyres broken");
        }
        case 6:
        {
            SetVehicleVirtualWorld(S7Car, 10);
            S5bSay(playerid, "[TEST S7] step 6: the Buffalo goes to virtual world 10: it disappears");
        }
        case 7:
        {
            SetVehicleVirtualWorld(S7Car, 0);
            S5bSay(playerid, "[TEST S7] step 7: back in world 0: it appears again with the same damage, still locked");
        }
        case 8:
        {
            SetVehicleNumberPlate(S7Car, "{33CCFF}mc S7a");
            S5bSay(playerid, "[TEST S7] step 8: number plate MC S7A (colour code removed, upper case)");
        }
        case 9:
        {
            SetVehicleToRespawn(S7Car);
            S5bSay(playerid, "[TEST S7] step 9: SetVehicleToRespawn: a fresh Buffalo, no damage, unlocked, plate MC S7A");
        }
        case 10:
        {
            LinkVehicleToInterior(S7Car, 5);
            S5bSay(playerid, "[TEST S7] step 10: LinkVehicleToInterior 5: the Buffalo disappears (you are in interior 0)");
        }
        case 11:
        {
            LinkVehicleToInterior(S7Car, 0);
            PutPlayerInVehicle(playerid, S7Car, 0);
            S5bSay(playerid, "[TEST S7] step 11: interior 0 again, you drive it: it can be damaged now. Crash into something");
            delay = 8000;
        }
        case 12:
        {
            format(message, sizeof message, "damage from the driver (OnVehicleDamageStatusUpdate %d):", S7DamageUpdates);
            S7Damage(step, message);
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S7] step 12: RemovePlayerFromVehicle: you get out");
        }
        case 13:
        {
            SetPlayerPos(playerid, S7_CAR_X, S7_CAR_Y - 6.0, S7_CAR_Z);
            SetPlayerFacingAngle(playerid, 270.0);
            SetCameraBehindPlayer(playerid);
            SetVehiclePos(S7Car, S7_CAR_X + 25.0, S7_CAR_Y, S7_CAR_Z);
            SetVehicleHealth(S7Car, 0.0);
            S5bSay(playerid, "[TEST S7] step 13: the Buffalo is 25 m east (in front of you), health 0: it burns and blows up");
            delay = 17000;
        }
        case 14:
        {
            printf("[TEST S7] step 14: OnVehicleDeath %d time(s), killer %d", S7Deaths, S7Killer);
            DestroyVehicle(S7Car);
            S7Car = INVALID_VEHICLE_ID;
            S5bSay(playerid, "[TEST S7] step 14: the wreck went away 15 s after the blast; DestroyVehicle");
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S7] done");
            printf("[TEST S7] done: id %d, all S7 steps sent by the server", playerid);
            SetPVarInt(playerid, "s7", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s7", step + 1);
    SetTimerEx("TestS7Step", delay, false, "i", playerid);
    return 1;
}

// ---- S7b kenderaan tanpa pemandu, treler, perlanggaran ----

// Trak Linerunner di jalan MC_Walker (barat Sultan S6C), muka ke barat; treler di belakangnya (timur). NRG-500 S6 di
// tempat asal (jalan utara). Langkah 8: trak dialih ke x 2490, melintang laluan rakaman pandu MC_Walker (y -1674, dari
// x 2507.5 ke barat).
#define S7B_TRUCK_X 2485.0
#define S7B_TRUCK_Y -1674.0
#define S7B_TRUCK_Z 14.0
#define S7B_TRAILER_X 2497.0
#define S7B_BIKE_X 2500.0
#define S7B_BIKE_Y -1669.5

forward TestS7bStep(playerid);

new S7bTruck = INVALID_VEHICLE_ID, S7bTrailer = INVALID_VEHICLE_ID;
new S7bUnoccupied[3];  // OnUnoccupiedVehicleUpdate: [0] NRG-500 kerusi 0, [1] Sultan penumpang, [2] lain
new S7bTrailerUpdates;
new Float:S7bTrailerStart[3];

// sync 209 diterima server (pemain paling dekat, atau penumpang kenderaan tanpa pemandu). 1 = terima kedudukan baru.
public OnUnoccupiedVehicleUpdate(vehicleid, playerid, passenger_seat, Float:new_x, Float:new_y, Float:new_z,
                                 Float:vel_x, Float:vel_y, Float:vel_z)
{
    new slot = 2;
    if (vehicleid == S6Bike && passenger_seat == 0)
    {
        slot = 0;
    }
    else if (vehicleid == S6Car2 && passenger_seat > 0)
    {
        slot = 1;
    }
    if (++S7bUnoccupied[slot] <= 2)
    {
        printf("[TEST S7B] OnUnoccupiedVehicleUpdate vehicle %d (model %d) by id %d seat %d to (%.1f, %.1f, %.1f) speed %.1f",
               vehicleid, GetVehicleModel(vehicleid), playerid, passenger_seat, new_x, new_y, new_z,
               floatsqroot(vel_x * vel_x + vel_y * vel_y + vel_z * vel_z) * 180.0);
    }
    return 1;
}

// sync 210 treler diterima server (pemandu trak lapor treler dalam sync 200). 1 = terima.
public OnTrailerUpdate(playerid, vehicleid)
{
    if (++S7bTrailerUpdates <= 2)
    {
        printf("[TEST S7B] OnTrailerUpdate id %d trailer %d", playerid, vehicleid);
    }
    return 1;
}

public TestS7bStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s7b"), delay = 4000, w = WalkerId, message[192], Float:x, Float:y, Float:z;
    new bool:walker = (w != INVALID_PLAYER_ID && IsPlayerConnected(w));
    switch (step)
    {
        case 1:
        {
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            if (S7bTruck != INVALID_VEHICLE_ID)
            {
                DestroyVehicle(S7bTruck);
            }
            if (S7bTrailer != INVALID_VEHICLE_ID)
            {
                DestroyVehicle(S7bTrailer);
            }
            // trak putih + treler, respawn 120 s (tak respawn sendiri semasa ujian)
            S7bTruck = CreateVehicle(403, S7B_TRUCK_X, S7B_TRUCK_Y, S7B_TRUCK_Z, 90.0, 1, 1, 120);
            S7bTrailer = CreateVehicle(435, S7B_TRAILER_X, S7B_TRUCK_Y, S7B_TRUCK_Z, 90.0, 1, 1, 120);
            SetVehicleToRespawn(S6Bike);  // NRG-500 balik ke tempat asal (mungkin dipandu semasa S6)
            SetVehiclePos(S6Car2, S6C_CAR_X, S6C_CAR_Y, S6C_CAR_Z);
            SetVehicleZAngle(S6Car2, 90.0);
            S7bUnoccupied[0] = 0;
            S7bUnoccupied[1] = 0;
            S7bUnoccupied[2] = 0;
            S7bTrailerUpdates = 0;
            printf("[TEST S7B] step 1: truck %d (Linerunner) + trailer %d (Article Trailer) created, NRG-500 %d respawned",
                   S7bTruck, S7bTrailer, S6Bike);
            S5bSay(playerid, "[TEST S7B] step 1: a white truck + trailer on the road, the black NRG-500 goes back to its spot");
            delay = 3000;
        }
        case 2:
        {
            // kau 1.7 m di utara NRG-500, menghadap ke selatan (motosikal depan kamera)
            SetPlayerPos(playerid, S7B_BIKE_X, S7B_BIKE_Y + 1.7, 13.5);
            SetPlayerFacingAngle(playerid, 180.0);
            SetCameraBehindPlayer(playerid);
            S5bSay(playerid, "[TEST S7B] step 2: walk into the NRG-500 in front of you: it tips over (unoccupied sync 209)");
            delay = 8000;
        }
        case 3:
        {
            GetVehiclePos(S6Bike, x, y, z);
            format(message, sizeof message,
                   "[TEST S7B] step 3: NRG-500 moved %.1f m on the server, OnUnoccupiedVehicleUpdate %d (seat 0)",
                   floatsqroot((x - S7B_BIKE_X) * (x - S7B_BIKE_X) + (y - S7B_BIKE_Y) * (y - S7B_BIKE_Y)), S7bUnoccupied[0]);
            print(message);
            PutPlayerInVehicle(playerid, S6Car2, 1);
            S5bSay(playerid, "[TEST S7B] step 3: you sit in the Sultan as a passenger, no driver (the CI bot pushes it here)");
            delay = 7000;
        }
        case 4:
        {
            format(message, sizeof message, "[TEST S7B] step 4: OnUnoccupiedVehicleUpdate %d from the Sultan passenger (seat 1)",
                   S7bUnoccupied[1]);
            print(message);
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S7B] step 4: RemovePlayerFromVehicle: you get out");
            delay = 3000;
        }
        case 5:
        {
            AttachTrailerToVehicle(S7bTrailer, S7bTruck);
            format(message, sizeof message, "[TEST S7B] step 5: AttachTrailerToVehicle: attached %d, GetVehicleTrailer %d",
                   IsTrailerAttachedToVehicle(S7bTruck), GetVehicleTrailer(S7bTruck));
            print(message);
            S5bSay(playerid, "[TEST S7B] step 5: AttachTrailerToVehicle: the trailer jumps onto the truck's hitch");
        }
        case 6:
        {
            GetVehiclePos(S7bTrailer, S7bTrailerStart[0], S7bTrailerStart[1], S7bTrailerStart[2]);
            PutPlayerInVehicle(playerid, S7bTruck, 0);
            S5bSay(playerid, "[TEST S7B] step 6: you drive the truck: drive west slowly, the trailer follows (10 s)");
            delay = 10000;
        }
        case 7:
        {
            GetVehiclePos(S7bTrailer, x, y, z);
            format(message, sizeof message,
                   "[TEST S7B] step 7: trailer attached %d (GetVehicleTrailer %d), trailer moved %.1f m on the server, OnTrailerUpdate %d",
                   IsTrailerAttachedToVehicle(S7bTruck), GetVehicleTrailer(S7bTruck),
                   floatsqroot((x - S7bTrailerStart[0]) * (x - S7bTrailerStart[0]) + (y - S7bTrailerStart[1]) * (y - S7bTrailerStart[1])),
                   S7bTrailerUpdates);
            print(message);
            DetachTrailerFromVehicle(S7bTruck);
            S5bSay(playerid, "[TEST S7B] step 7: DetachTrailerFromVehicle: the trailer is unhooked, stay in the truck");
        }
        case 8:
        {
            format(message, sizeof message, "[TEST S7B] step 8: trailer attached %d after detach",
                   IsTrailerAttachedToVehicle(S7bTruck));
            print(message);
            DestroyVehicle(S7bTrailer);  // treler keluar dari laluan Sultan
            S7bTrailer = INVALID_VEHICLE_ID;
            if (!walker)
            {
                S5bSay(playerid, "[TEST S7B] steps 8-9 skipped: no MC_Walker to drive the Sultan");
                SetPVarInt(playerid, "s7b", 10);
                SetTimerEx("TestS7bStep", 1000, false, "i", playerid);
                return 1;
            }
            // trak melintang laluan pandu MC_Walker, Sultan di hujung timur, perlanggaran kenderaan berpemandu dimatikan
            SetVehiclePos(S7bTruck, 2490.0, S7B_TRUCK_Y, S7B_TRUCK_Z);
            SetVehicleZAngle(S7bTruck, 90.0);
            SetVehiclePos(S6Car2, S6C_CAR_X, S6C_CAR_Y, S6C_CAR_Z);
            SetVehicleZAngle(S6Car2, 90.0);
            SetVehicleHealth(S6Car2, 1000.0);
            DisableRemoteVehicleCollisions(playerid, 1);
            S5bSay(playerid, "[TEST S7B] step 8: DisableRemoteVehicleCollisions 1: cars with drivers pass through each other");
            delay = 3000;
        }
        case 9:
        {
            SeatWalker(w, S6Car2, 0);
            if (!IsPlayerNPC(w))
            {
                SendClientMessage(w, COLOR_TEST, "[TEST S7B] walker: drive now (west, through the truck)");
            }
            S5bSay(playerid, "[TEST S7B] step 9: MC_Walker drives the Sultan west straight through your truck (no crash)");
            delay = 10000;
        }
        case 10:
        {
            DisableRemoteVehicleCollisions(playerid, 0);
            if (walker && GetPlayerVehicleID(w) == S6Car2)
            {
                UnseatWalker(w);
            }
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S7B] step 10: DisableRemoteVehicleCollisions 0: cars collide again, everyone gets out");
            delay = 3000;
        }
        case 11:
        {
            DestroyVehicle(S7bTruck);
            S7bTruck = INVALID_VEHICLE_ID;
            S5bSay(playerid, "[TEST S7B] step 11: the truck is removed");
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S7B] done");
            printf("[TEST S7B] done: id %d, all S7B steps sent by the server", playerid);
            SetPVarInt(playerid, "s7b", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s7b", step + 1);
    SetTimerEx("TestS7bStep", delay, false, "i", playerid);
    return 1;
}

// ---- S8a mod kenderaan: komponen, paintjob, warna 0-255, addsiren, bengkel mod ----
// Savanna (lowrider, Loco Low Co) di tempat Buffalo S7. Loco Low Co: bulatan skrip carmod1 SA-MP (kereta berhenti di
// dalam 4 m = bengkel buka sendiri, pemandu sahaja).
#define S8_CAR_X 2520.0
#define S8_CAR_Y -1674.0
#define S8_CAR_Z 13.4
#define S8_SHOP_X 2645.11
#define S8_SHOP_Y -2045.75
#define S8_SHOP_Z 13.2

forward TestS8Step(playerid);

new S8Car = INVALID_VEHICLE_ID;
new S8Mods, S8Paintjobs, S8Resprays, S8ShopEnter, S8ShopExit;

public OnVehicleMod(playerid, vehicleid, componentid)
{
    S8Mods++;
    if (componentid == 1009)
    {
        // ujian: skrip tolak nitro 2x. open.mp hantar RemoveVehicleComponent ke pemain (komponen dibuang dari kereta
        // dia); server 0.3.7 tak hantar (komponen kekal untuk dia, pemain lain tak nampak)
        printf("[TEST S8] OnVehicleMod id %d vehicle %d component %d: rejected (return 0)", playerid, vehicleid, componentid);
        return 0;
    }
    printf("[TEST S8] OnVehicleMod id %d vehicle %d component %d", playerid, vehicleid, componentid);
    return 1;
}

public OnVehiclePaintjob(playerid, vehicleid, paintjobid)
{
    S8Paintjobs++;
    printf("[TEST S8] OnVehiclePaintjob id %d vehicle %d paintjob %d", playerid, vehicleid, paintjobid);
    return 1;
}

public OnVehicleRespray(playerid, vehicleid, color1, color2)
{
    S8Resprays++;
    printf("[TEST S8] OnVehicleRespray id %d vehicle %d colors %d/%d", playerid, vehicleid, color1, color2);
    return 1;
}

public OnEnterExitModShop(playerid, enterexit, interiorid)
{
    if (enterexit)
    {
        S8ShopEnter++;
    }
    else
    {
        S8ShopExit++;
    }
    printf("[TEST S8] OnEnterExitModShop id %d enterexit %d interior %d", playerid, enterexit, interiorid);
    return 1;
}

public TestS8Step(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s8"), delay = 3000, w = WalkerId, message[192];
    new bool:walker = (w != INVALID_PLAYER_ID && IsPlayerConnected(w));
    switch (step)
    {
        case 1:
        {
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            if (S8Car != INVALID_VEHICLE_ID)
            {
                DestroyVehicle(S8Car);
            }
            // warna palet tambahan SA-MP (128 hijau gelap, 200 perang), addsiren 1, respawn 120 s
            S8Car = CreateVehicle(567, S8_CAR_X, S8_CAR_Y, S8_CAR_Z, 90.0, 128, 200, 120, 1);
            S8Mods = 0;
            S8Paintjobs = 0;
            S8Resprays = 0;
            S8ShopEnter = 0;
            S8ShopExit = 0;
            SetPlayerPos(playerid, S8_CAR_X, S8_CAR_Y - 6.0, S8_CAR_Z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetCameraBehindPlayer(playerid);
            printf("[TEST S8] step 1: Savanna %d created, colors 128/200, siren 1", S8Car);
            S5bSay(playerid, "[TEST S8] step 1: a Savanna in SA-MP colors 128 (dark green) / 200 (brown) in front of you");
        }
        case 2:
        {
            AddVehicleComponent(S8Car, 1010);  // nitro 10x
            AddVehicleComponent(S8Car, 1087);  // hidraulik
            AddVehicleComponent(S8Car, 1079);  // roda Cutter
            ChangeVehiclePaintjob(S8Car, 1);
            ChangeVehicleColor(S8Car, 135, 240);
            print("[TEST S8] step 2: components 1010 (nitro) + 1087 (hydraulics) + 1079 (wheels), paintjob 1, colors 135/240");
            S5bSay(playerid, "[TEST S8] step 2: new wheels, paintjob pattern, light blue (135); hydraulics + nitro inside");
            delay = 4000;
        }
        case 3:
        {
            RemoveVehicleComponent(S8Car, 1087);
            format(message, sizeof message, "[TEST S8] step 3: RemoveVehicleComponent 1087: slots nitro %d, hydraulics %d, wheels %d",
                   GetVehicleComponentInSlot(S8Car, CARMODTYPE_NITRO), GetVehicleComponentInSlot(S8Car, CARMODTYPE_HYDRAULICS),
                   GetVehicleComponentInSlot(S8Car, CARMODTYPE_WHEELS));
            print(message);
            S5bSay(playerid, "[TEST S8] step 3: RemoveVehicleComponent: hydraulics removed (wheels + paintjob stay)");
        }
        case 4:
        {
            SetVehicleVirtualWorld(S8Car, 10);
            S5bSay(playerid, "[TEST S8] step 4: virtual world 10: the Savanna disappears");
            delay = 2000;
        }
        case 5:
        {
            SetVehicleVirtualWorld(S8Car, 0);
            S5bSay(playerid, "[TEST S8] step 5: virtual world 0: it comes back with the same wheels, paintjob and colors");
        }
        case 6:
        {
            PutPlayerInVehicle(playerid, S8Car, 0);
            if (walker && !IsPlayerNPC(w))
            {
                // kerusi belakang (2): kerusi depan bebas untuk kau tukar pemandu <-> penumpang di langkah 7-8 (kerusi
                // berpenghuni diabaikan client, dan keluar pemain lain sampai lewat sync)
                SeatWalker(w, S8Car, 2);
            }
            else if (walker)
            {
                print("[TEST S8] step 6: MC_Walker is an NPC: no passenger sync, he keeps walking (passenger part needs a second device)");
            }
            S5bSay(playerid, "[TEST S8] step 6: you drive it: tap the horn = siren on / off (addsiren, sound only)");
            delay = 6000;
        }
        case 7:
        {
            // penumpang tanpa pemandu dalam bulatan bengkel: carmod1 09D3 = bukan pemandu, bengkel tak buka. Tukar
            // kerusi dulu (di Grove Street), baru kereta dialih: kalau dialih dulu, kau masih pemandu sekejap di situ.
            // MC_Walker (bot / peranti kedua) kekal di kerusi belakang: penumpang juga, bengkel tak buka untuk dia.
            PutPlayerInVehicle(playerid, S8Car, 1);
            SetVehiclePos(S8Car, S8_SHOP_X, S8_SHOP_Y, S8_SHOP_Z);
            SetVehicleZAngle(S8Car, 0.0);
            S5bSay(playerid, "[TEST S8] step 7: Loco Low Co, you are a passenger: the mod shop must NOT open (driver only)");
            delay = 8000;
        }
        case 8:
        {
            GivePlayerMoney(playerid, 100000);
            PutPlayerInVehicle(playerid, S8Car, 0);
            if (walker && !IsPlayerNPC(w) && GetPlayerVehicleID(w) != S8Car)
            {
                SeatWalker(w, S8Car, 2);
            }
            SetPVarInt(playerid, "s8wait", 0);
            S5bSay(playerid, "[TEST S8] step 8: you drive: the mod shop opens by itself. Buy something, try a color, exit");
            delay = 1000;
        }
        case 9:
        {
            // tunggu keluar bengkel (OnEnterExitModShop 0), maks 120 s
            new waited = GetPVarInt(playerid, "s8wait");
            if (!S8ShopExit && waited < 120)
            {
                SetPVarInt(playerid, "s8wait", waited + 1);
                SetTimerEx("TestS8Step", 1000, false, "i", playerid);
                return 1;
            }
            format(message, sizeof message,
                   "[TEST S8] step 9: mod shop enter %d / exit %d, OnVehicleMod %d, OnVehiclePaintjob %d, OnVehicleRespray %d, nitro slot %d",
                   S8ShopEnter, S8ShopExit, S8Mods, S8Paintjobs, S8Resprays, GetVehicleComponentInSlot(S8Car, CARMODTYPE_NITRO));
            print(message);
            S5bSay(playerid, S8ShopExit ? ("[TEST S8] step 9: you left the mod shop") : ("[TEST S8] step 9: 120 s, no mod shop exit"));
            delay = 2000;
        }
        case 10:
        {
            if (walker && GetPlayerVehicleID(w) == S8Car)
            {
                UnseatWalker(w);
            }
            RemovePlayerFromVehicle(playerid);
            DestroyVehicle(S8Car);
            S8Car = INVALID_VEHICLE_ID;
            SetPlayerPos(playerid, 2480.0, -1680.0, 13.5);
            S5bSay(playerid, "[TEST S8] step 10: the Savanna is removed, you go back to Grove Street");
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S8] done");
            printf("[TEST S8] done: id %d, all S8 steps sent by the server", playerid);
            SetPVarInt(playerid, "s8", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s8", step + 1);
    SetTimerEx("TestS8Step", delay, false, "i", playerid);
    return 1;
}

// ---- S8b penumpang bergari ----
// Kereta polis di tempat Savanna S8 (kosong lepas /s8), kau penumpang depan, SetPlayerSpecialAction CUFFED sambil duduk
// (telefon hantar sync 211 bit 7, pemain lain nampak pose gari), NONE, keluar. Bit 7 tak dibaca server (open.mp /
// 0.3.7): disemak di log telefon + MC_Walker bot CI.

#define S8B_CAR_X 2520.0
#define S8B_CAR_Y -1674.0
#define S8B_CAR_Z 13.4

forward TestS8bStep(playerid);

new S8bCar = INVALID_VEHICLE_ID;

public TestS8bStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s8b"), delay = 4000, message[160];
    switch (step)
    {
        case 1:
        {
            if (S8bCar != INVALID_VEHICLE_ID)
            {
                DestroyVehicle(S8bCar);
            }
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, 2514.0, -1680.0, 13.5);
            if (WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId))
            {
                // bot CI MC_Walker tertinggal di Loco Low Co lepas /s8 (ikut Savanna): bawa balik supaya dia strim kau
                // dan nampak gari (sync 211 bit 7). NPC laptop main rakaman: kedudukan rakaman menang, tiada kesan.
                SetPlayerVirtualWorld(WalkerId, 0);
                SetPlayerInterior(WalkerId, 0);
                SetPlayerPos(WalkerId, 2504.0, -1682.0, 13.5);
            }
            S8bCar = CreateVehicle(596, S8B_CAR_X, S8B_CAR_Y, S8B_CAR_Z, 90.0, 0, 1, -1);
            printf("[TEST S8B] step 1: police car %d created", S8bCar);
            S5bSay(playerid, "[TEST S8B] step 1: you move east of the spawn, a police car appears in front of you");
            delay = 3000;
        }
        case 2:
        {
            PutPlayerInVehicle(playerid, S8bCar, 1);
            S5bSay(playerid, "[TEST S8B] step 2: PutPlayerInVehicle: you sit in the front passenger seat");
            delay = 3000;
        }
        case 3:
        {
            format(message, sizeof message, "[TEST S8B] step 3: state %d (%s), vehicle %d (police %d), seat %d",
                   GetPlayerState(playerid), S6StateName(GetPlayerState(playerid)), GetPlayerVehicleID(playerid),
                   S8bCar, GetPlayerVehicleSeat(playerid));
            print(message);
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_CUFFED);
            S5bSay(playerid, "[TEST S8B] step 3: SetPlayerSpecialAction CUFFED: your hands are cuffed behind your back");
            delay = 5000;
        }
        case 4:
        {
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
            S5bSay(playerid, "[TEST S8B] step 4: SPECIAL_ACTION_NONE: the cuffs come off, you still sit");
        }
        case 5:
        {
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S8B] step 5: RemovePlayerFromVehicle: you get out");
        }
        default:
        {
            DestroyVehicle(S8bCar);
            S8bCar = INVALID_VEHICLE_ID;
            SendClientMessage(playerid, COLOR_OK, "[TEST S8B] done");
            printf("[TEST S8B] done: id %d, all S8b steps sent by the server", playerid);
            SetPVarInt(playerid, "s8b", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s8b", step + 1);
    SetTimerEx("TestS8bStep", delay, false, "i", playerid);
    return 1;
}

// ---- S8c surfing kenderaan ----
// (A) Kau atas bumbung Sultan (S6Car2) di tempat mula S6b, MC_Walker pandu: NPC main rakaman mc_drive (maju 30 m ke
// barat, brek, undur balik), bot CI "drive" 3 s. Server semak GetPlayerSurfingVehicleID kau setiap saat + jarak kau
// bergerak. (B) Kau pandu Sultan, MC_Walker menumpang atas bumbung: NPC main mc_surf (sync on-foot id surf 2 + offset
// bumbung, Sultan mesti kenderaan 2), bot CI SetPlayerPos atas bumbung. Server semak GetPlayerSurfingVehicleID
// MC_Walker setiap saat + jarak Sultan bergerak.

#define S8C_ROOF_Z 2.2   // ped diletak 2.2 m atas tengah Sultan, jatuh ke bumbung
#define S8C_A_POLLS 22   // rakaman mc_drive satu pusingan ~21 s
#define S8C_B_POLLS 30   // rakaman mc_surf 40 s

forward TestS8cStep(playerid);

new S8cPolls, S8cSurfed, Float:S8cX, Float:S8cY, Float:S8cMoved;

stock S8cStart(Float:x, Float:y)
{
    S8cPolls = 0;
    S8cSurfed = 0;
    S8cX = x;
    S8cY = y;
    S8cMoved = 0.0;
}

stock S8cTrack(Float:x, Float:y)
{
    new Float:d = floatsqroot((x - S8cX) * (x - S8cX) + (y - S8cY) * (y - S8cY));
    if (d > S8cMoved)
    {
        S8cMoved = d;
    }
}

public TestS8cStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s8c"), delay = 4000, w = WalkerId, message[160], Float:x, Float:y, Float:z;
    new bool:walker = (w != INVALID_PLAYER_ID && IsPlayerConnected(w));
    new bool:npc = walker && IsPlayerNPC(w);
    if (step > 1 && step < 99 && !walker)
    {
        S5bSay(playerid, "[TEST S8C] MC_Walker left: sequence stopped");
        SetPVarInt(playerid, "s8c", 99);
        return 1;
    }
    switch (step)
    {
        case 1:
        {
            if (!walker)
            {
                S5bSay(playerid, "[TEST S8C] no walker: S8C needs MC_Walker (NPC or a second client named MC_Walker)");
                SetPVarInt(playerid, "s8c", 99);
                return 1;
            }
            if (S6Car2 != 2)
            {
                printf("[TEST S8C] note: the Sultan is vehicle %d, the NPC recording mc_surf.rec expects 2", S6Car2);
            }
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            if (IsPlayerInAnyVehicle(w))
            {
                UnseatWalker(w);
            }
            if (!npc)
            {
                SetPlayerVirtualWorld(w, 0);
                SetPlayerInterior(w, 0);
                SetPlayerPos(w, 2504.0, -1682.0, 13.5);
            }
            SetVehicleVirtualWorld(S6Car2, 0);
            SetVehiclePos(S6Car2, S6B_START_X, S6B_START_Y, S6B_START_Z);
            SetVehicleZAngle(S6Car2, 90.0);
            SetVehicleHealth(S6Car2, 1000.0);
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, S6B_START_X, S6B_START_Y, S6B_START_Z + S8C_ROOF_Z);
            S5bSay(playerid, "[TEST S8C] step 1: you stand on the roof of the white Sultan. Do not touch the joystick");
            delay = 4000;
        }
        case 2:
        {
            SeatWalker(w, S6Car2, 0);
            if (npc)
            {
                S5bSay(playerid, "[TEST S8C] step 2: MC_Walker drives the Sultan (west, brake, reverse back): you ride on the roof");
            }
            else
            {
                SendClientMessage(w, COLOR_TEST, "[TEST S8C] walker: drive now");
                S5bSay(playerid, "[TEST S8C] step 2: MC_Walker drives the Sultan forward: you ride on the roof");
            }
            GetPlayerPos(playerid, x, y, z);
            S8cStart(x, y);
            delay = 1000;
        }
        case 3:
        {
            // satu semakan setiap saat, kekal di langkah 3 sampai S8C_A_POLLS
            S8cPolls++;
            if (GetPlayerSurfingVehicleID(playerid) == S6Car2)
            {
                S8cSurfed++;
            }
            GetPlayerPos(playerid, x, y, z);
            S8cTrack(x, y);
            if (S8cPolls < S8C_A_POLLS)
            {
                SetTimerEx("TestS8cStep", 1000, false, "i", playerid);
                return 1;
            }
            delay = 500;
        }
        case 4:
        {
            format(message, sizeof message, "[TEST S8C] step 4: you surfed on vehicle %d for %d of %d s, you moved %.1f m with it",
                   S6Car2, S8cSurfed, S8C_A_POLLS, S8cMoved);
            print(message);
            SendClientMessage(playerid, COLOR_TEST, message);
            UnseatWalker(w);
            S5bSay(playerid, "[TEST S8C] step 4: MC_Walker gets out. Next you drive the Sultan");
            delay = 2500;
        }
        case 5:
        {
            PutPlayerInVehicle(playerid, S6Car2, 0);
            S5bSay(playerid, "[TEST S8C] step 5: PutPlayerInVehicle: you sit in the Sultan as the driver");
            delay = 2500;
        }
        case 6:
        {
            GetVehiclePos(S6Car2, x, y, z);
            if (npc)
            {
                TellWalker(w, "MC_S8C_SURF");  // NPC MC_Walker tukar ke rakaman mc_surf (npc/mc_walk.pwn)
                S5bSay(playerid, "[TEST S8C] step 6: MC_Walker rides on the roof (NPC recording). Drive slowly west ~30 m and back: he stays on the roof");
            }
            else
            {
                SetPlayerVirtualWorld(w, 0);
                SetPlayerInterior(w, 0);
                SetPlayerPos(w, x, y, z + S8C_ROOF_Z);
                S5bSay(playerid, "[TEST S8C] step 6: MC_Walker stands on the roof. Drive slowly: he stays on the roof");
            }
            S8cStart(x, y);
            delay = 1000;
        }
        case 7:
        {
            S8cPolls++;
            if (GetPlayerSurfingVehicleID(w) == S6Car2)
            {
                S8cSurfed++;
            }
            GetVehiclePos(S6Car2, x, y, z);
            S8cTrack(x, y);
            if (S8cPolls < S8C_B_POLLS)
            {
                SetTimerEx("TestS8cStep", 1000, false, "i", playerid);
                return 1;
            }
            delay = 500;
        }
        case 8:
        {
            format(message, sizeof message, "[TEST S8C] step 8: MC_Walker surfed on vehicle %d for %d of %d s, the Sultan moved %.1f m",
                   S6Car2, S8cSurfed, S8C_B_POLLS, S8cMoved);
            print(message);
            SendClientMessage(playerid, COLOR_TEST, message);
            if (!npc)
            {
                SetPlayerPos(w, 2504.0, -1682.0, 13.5);  // bot turun dari bumbung, jalan semula
            }
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S8C] done");
            printf("[TEST S8C] done: id %d, all S8c steps sent by the server", playerid);
            SetPVarInt(playerid, "s8c", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s8c", step + 1);
    SetTimerEx("TestS8cStep", delay, false, "i", playerid);
    return 1;
}

// ---- S8d drive-by penumpang ----
// Greenwood di tempat Savanna S8 (kosong lepas /s8), kau penumpang depan dengan Micro Uzi. H = drive-by (bidik dengan
// kamera, butang tembak), H lagi = duduk semula. Bit 6 sync 211 tak dibaca server: disemak di log telefon + MC_Walker
// bot CI; kekunci FIRE penumpang sampai OnPlayerKeyStateChange.

#define S8D_CAR_X 2520.0
#define S8D_CAR_Y -1674.0
#define S8D_CAR_Z 13.4

forward TestS8dStep(playerid);

new S8dCar = INVALID_VEHICLE_ID;

public TestS8dStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s8d"), delay = 4000, message[176];
    switch (step)
    {
        case 1:
        {
            if (S8dCar != INVALID_VEHICLE_ID)
            {
                DestroyVehicle(S8dCar);
            }
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, 2514.0, -1680.0, 13.5);
            if (WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId))
            {
                // bot CI MC_Walker dekat kereta supaya dia strim kau dan nampak drive-by (sync 211 bit 6)
                SetPlayerVirtualWorld(WalkerId, 0);
                SetPlayerInterior(WalkerId, 0);
                SetPlayerPos(WalkerId, 2504.0, -1682.0, 13.5);
            }
            S8dCar = CreateVehicle(492, S8D_CAR_X, S8D_CAR_Y, S8D_CAR_Z, 90.0, 59, 59, -1);
            S8dFire[playerid] = 0;
            printf("[TEST S8D] step 1: Greenwood %d created", S8dCar);
            S5bSay(playerid, "[TEST S8D] step 1: you move east of the spawn, a Greenwood appears in front of you");
            delay = 3000;
        }
        case 2:
        {
            GivePlayerWeapon(playerid, 28, 500);
            SetPlayerArmedWeapon(playerid, 28);
            PutPlayerInVehicle(playerid, S8dCar, 1);
            S5bSay(playerid, "[TEST S8D] step 2: front passenger with a Micro Uzi. Press H (key panel): drive-by");
            delay = 6000;
        }
        case 3:
        {
            format(message, sizeof message,
                   "[TEST S8D] step 3: state %d (%s), vehicle %d (Greenwood %d), seat %d, weapon %d",
                   GetPlayerState(playerid), S6StateName(GetPlayerState(playerid)), GetPlayerVehicleID(playerid),
                   S8dCar, GetPlayerVehicleSeat(playerid), GetPlayerWeapon(playerid));
            print(message);
            S5bSay(playerid, "[TEST S8D] step 3: aim out of the window with the camera and shoot (fire button)");
            delay = 8000;
        }
        case 4:
        {
            format(message, sizeof message, "[TEST S8D] step 4: KEY_FIRE presses as a passenger: %d", S8dFire[playerid]);
            print(message);
            S5bSay(playerid, "[TEST S8D] step 4: press H again: you sit back in the seat");
        }
        case 5:
        {
            RemovePlayerFromVehicle(playerid);
            ResetPlayerWeapons(playerid);
            S5bSay(playerid, "[TEST S8D] step 5: RemovePlayerFromVehicle + ResetPlayerWeapons: you get out");
        }
        default:
        {
            DestroyVehicle(S8dCar);
            S8dCar = INVALID_VEHICLE_ID;
            SendClientMessage(playerid, COLOR_OK, "[TEST S8D] done");
            printf("[TEST S8D] done: id %d, all S8d steps sent by the server", playerid);
            SetPVarInt(playerid, "s8d", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s8d", step + 1);
    SetTimerEx("TestS8dStep", delay, false, "i", playerid);
    return 1;
}

// ---- S8e keretapi ----
// Brown Streak (538) di landasan Unity Station LS dengan AddStaticVehicleEx (keretapi hanya boleh dicipta begini; server
// simpan 4 id: lokomotif + 3 gerabak 570, client cipta gerabak sendiri macam SA-MP 0.3.7). Kau pandu (pecut = keretapi
// jalan atas landasan, kamera belakang keretapi), keluar (lompat 2.5 m, tiada OnPlayerExitVehicle macam SA-MP),
// penumpang gerabak 1 sementara MC_Walker pandu (bot CI; NPC laptop tiada rakaman landasan jadi dia tak naik),
// RemovePlayerFromVehicle, DestroyVehicle lokomotif buang semua gerabak juga.

#define S8E_TRAIN_X 1700.7551
#define S8E_TRAIN_Y -1953.6531
#define S8E_TRAIN_Z 14.8756
#define S8E_TRAIN_ANGLE 90.0

forward TestS8eStep(playerid);

new S8eTrain = INVALID_VEHICLE_ID;
new S8eExitBefore[MAX_PLAYERS];
new Float:S8eStartX, Float:S8eStartY;

stock Float:S8eTrainMoved(Float:fromx, Float:fromy)
{
    new Float:x, Float:y, Float:z;
    GetVehiclePos(S8eTrain, x, y, z);
    return floatsqroot((x - fromx) * (x - fromx) + (y - fromy) * (y - fromy));
}

public TestS8eStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s8e"), delay = 4000, message[176], w = WalkerId, Float:z;
    new bool:walker = (w != INVALID_PLAYER_ID && IsPlayerConnected(w));
    new bool:npc = walker && IsPlayerNPC(w);
    switch (step)
    {
        case 1:
        {
            if (S8eTrain != INVALID_VEHICLE_ID)
            {
                DestroyVehicle(S8eTrain);
            }
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            S8eTrain = AddStaticVehicleEx(538, S8E_TRAIN_X, S8E_TRAIN_Y, S8E_TRAIN_Z, S8E_TRAIN_ANGLE, 1, 1, -1);
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, S8E_TRAIN_X + 2.5, S8E_TRAIN_Y + 2.5, S8E_TRAIN_Z + 0.5);
            if (walker && !npc)
            {
                // bot CI MC_Walker dekat keretapi: strim keretapi + kau, pandu keretapi di langkah 6
                if (IsPlayerInAnyVehicle(w))
                {
                    UnseatWalker(w);
                }
                SetPlayerVirtualWorld(w, 0);
                SetPlayerInterior(w, 0);
                SetPlayerPos(w, S8E_TRAIN_X - 2.5, S8E_TRAIN_Y - 2.5, S8E_TRAIN_Z + 0.5);
            }
            format(message, sizeof message,
                   "[TEST S8E] step 1: Brown Streak %d created, carriages %d %d %d (models %d %d %d)", S8eTrain,
                   S8eTrain + 1, S8eTrain + 2, S8eTrain + 3, GetVehicleModel(S8eTrain + 1),
                   GetVehicleModel(S8eTrain + 2), GetVehicleModel(S8eTrain + 3));
            print(message);
            S5bSay(playerid, "[TEST S8E] step 1: you are at Unity Station beside a Brown Streak train with 3 carriages");
        }
        case 2:
        {
            PutPlayerInVehicle(playerid, S8eTrain, 0);
            S8eStartX = S8E_TRAIN_X;
            S8eStartY = S8E_TRAIN_Y;
            S5bSay(playerid, "[TEST S8E] step 2: you drive the train: hold accelerate, it runs on the track (camera behind the train)");
            delay = 7000;
        }
        case 3:
        {
            format(message, sizeof message,
                   "[TEST S8E] step 3: state %d (%s), vehicle %d (train %d), seat %d, the train is %.1f m from its spawn point",
                   GetPlayerState(playerid), S6StateName(GetPlayerState(playerid)), GetPlayerVehicleID(playerid),
                   S8eTrain, GetPlayerVehicleSeat(playerid), S8eTrainMoved(S8eStartX, S8eStartY));
            print(message);
            S5bSay(playerid, "[TEST S8E] step 3: brake and stop the train");
        }
        case 4:
        {
            S8eExitBefore[playerid] = S6Exited[playerid];
            S5bSay(playerid, "[TEST S8E] step 4: press the exit button: you jump out 2.5 m beside the train");
            delay = 5000;
        }
        case 5:
        {
            format(message, sizeof message,
                   "[TEST S8E] step 5: state %d (%s), OnPlayerExitVehicle calls for the train: %d (SA-MP sends none)",
                   GetPlayerState(playerid), S6StateName(GetPlayerState(playerid)),
                   S6Exited[playerid] - S8eExitBefore[playerid]);
            print(message);
            S5bSay(playerid, "[TEST S8E] step 5: you are on foot, the camera is behind you again");
        }
        case 6:
        {
            PutPlayerInVehicle(playerid, S8eTrain + 1, 1);
            GetVehiclePos(S8eTrain, S8eStartX, S8eStartY, z);
            if (walker && !npc)
            {
                SeatWalker(w, S8eTrain, 0);
                SendClientMessage(w, COLOR_TEST, "[TEST S8E] walker: drive the train now");
                S5bSay(playerid, "[TEST S8E] step 6: you ride in carriage 1 while MC_Walker drives the train");
            }
            else
            {
                S5bSay(playerid, "[TEST S8E] step 6: you ride in carriage 1 (the laptop NPC has no track recording: nobody drives)");
            }
            delay = 8000;
        }
        case 7:
        {
            format(message, sizeof message,
                   "[TEST S8E] step 7: you sit in vehicle %d seat %d (state %d), the train moved %.1f m with MC_Walker driving",
                   GetPlayerVehicleID(playerid), GetPlayerVehicleSeat(playerid), GetPlayerState(playerid),
                   S8eTrainMoved(S8eStartX, S8eStartY));
            print(message);
            S5bSay(playerid, "[TEST S8E] step 7: the carriage moved with the train (CI bot) or stayed (laptop)");
        }
        case 8:
        {
            RemovePlayerFromVehicle(playerid);
            if (walker && !npc && IsPlayerInAnyVehicle(w))
            {
                UnseatWalker(w);
            }
            S5bSay(playerid, "[TEST S8E] step 8: RemovePlayerFromVehicle: you jump out of the carriage");
        }
        default:
        {
            DestroyVehicle(S8eTrain);
            S8eTrain = INVALID_VEHICLE_ID;
            SendClientMessage(playerid, COLOR_OK, "[TEST S8E] done");
            printf("[TEST S8E] done: id %d, all S8e steps sent by the server", playerid);
            SetPVarInt(playerid, "s8e", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s8e", step + 1);
    SetTimerEx("TestS8eStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9a mati + letupan + stunt bonus ----
// SetPlayerHealth 0 (telefon hantar RPC 53 dengan pembunuh kalau pemain lain punca: bot CI "shotby" = MC_Walker),
// pemain lain nampak mati (RPC 166, disemak di MC_Walker bot), CreateExplosion kecil 12 m timur, stunt bonus off / on.

forward TestS9aStep(playerid);

public TestS9aStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s9a"), delay = 4000, Float:x, Float:y, Float:z, message[144];
    switch (step)
    {
        case 1:
        {
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, 2514.0, -1680.0, 13.5);
            if (WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId))
            {
                // bot CI MC_Walker dekat kau: dia "tembak" kau (pencetus shotby) + nampak kau mati (RPC 166)
                SetPlayerVirtualWorld(WalkerId, 0);
                SetPlayerInterior(WalkerId, 0);
                SetPlayerPos(WalkerId, 2504.0, -1682.0, 13.5);
            }
            S5bSay(playerid, "[TEST S9A] step 1: MC_Walker stands near you");
            delay = 3000;
        }
        case 2:
        {
            SetPlayerHealth(playerid, 0.0);
            S5bSay(playerid, "[TEST S9A] step 2: SetPlayerHealth 0: you die, then respawn");
            delay = 9000;
        }
        case 3:
        {
            GetPlayerPos(playerid, x, y, z);
            CreateExplosion(x + 12.0, y, z, 12, 2.0);
            format(message, sizeof message, "[TEST S9A] step 3: CreateExplosion type 12 at (%.1f, %.1f, %.1f)", x + 12.0, y, z);
            print(message);
            S5bSay(playerid, "[TEST S9A] step 3: CreateExplosion: a small explosion 12 m east of you");
        }
        case 4:
        {
            EnableStuntBonusForPlayer(playerid, 0);
            S5bSay(playerid, "[TEST S9A] step 4: EnableStuntBonusForPlayer off (no effect on mobile, like the old client)");
            delay = 2000;
        }
        case 5:
        {
            EnableStuntBonusForPlayer(playerid, 1);
            S5bSay(playerid, "[TEST S9A] step 5: EnableStuntBonusForPlayer on");
            delay = 2000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S9A] done");
            printf("[TEST S9A] done: id %d, all S9a steps sent by the server", playerid);
            SetPVarInt(playerid, "s9a", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9a", step + 1);
    SetTimerEx("TestS9aStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9f projektil + senjata kawasan pemain lain ----
// ---- S9g senjata kenderaan udara (Hunter, Hydra) ----
// Kau pandu, game kau tembak (fungsi GTA); sync 200 bawa kekunci pad PC (dari masa tembakan GTA). Pemain lain (bot CI
// MC_Walker / telefon kedua) nampak senapang, roket, flare, peluru berpandu kau dan kena kalau dalam laluan. NPC laptop
// tak boleh terbang: uji pemain lain tembak kau = peranti kedua / server awam.

// Landasan Verdant Meadows, arah barat. Dulu di jalan Grove (2520, -1674): tembok di situ menolak dan meletupkan Hydra.
#define S9G_X 380.0
#define S9G_Y 2502.0
#define S9G_Z 17.6
#define S9G_WALKER_X 350.0

forward TestS9gStep(playerid);

public TestS9gStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s9g"), delay = 3000, car;
    switch (step)
    {
        case 1:
        {
            if (!GetPVarInt(playerid, "s9gthere"))
            {
                SetPVarInt(playerid, "s9gthere", 1);
                SetPlayerVirtualWorld(playerid, 0);
                SetPlayerInterior(playerid, 0);
                SetPlayerPos(playerid, S9G_X, S9G_Y - 8.0, S9G_Z - 1.0);
                ResetPlayerWeapons(playerid);
                SetPlayerHealth(playerid, 100.0);
                if (WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId) && !IsPlayerNPC(WalkerId))
                {
                    SetPlayerVirtualWorld(WalkerId, 0);
                    SetPlayerInterior(WalkerId, 0);
                    SetPlayerPos(WalkerId, S9G_WALKER_X, S9G_Y, S9G_Z - 1.0);
                    SetPlayerHealth(WalkerId, 100.0);
                }
                SendClientMessage(playerid, COLOR_TEST, "[TEST S9G] to the airfield first");
                SetTimerEx("TestS9gStep", 6000, false, "i", playerid);  // peta di situ dimuat dulu
                return 1;
            }
            DeletePVar(playerid, "s9gthere");
            car = CreateVehicle(425, S9G_X, S9G_Y, S9G_Z, 90.0, -1, -1, -1);
            SetPVarInt(playerid, "s9gcar", car);
            PutPlayerInVehicle(playerid, car, 0);
            S5bSay(playerid, "[TEST S9G] step 1: you fly a Hunter (facing west), MC_Walker stands 30 m in front");
        }
        case 2:
        {
            S5bSay(playerid, "[TEST S9G] step 2: hold the AIR GUN button 1.5 s (Hunter minigun)");
            delay = 3500;
        }
        case 3:
        {
            S5bSay(playerid, "[TEST S9G] step 3: press the ROCKET button once (Hunter rocket)");
        }
        case 4:
        {
            car = GetPVarInt(playerid, "s9gcar");
            if (car > 0)
            {
                DestroyVehicle(car);
            }
            car = CreateVehicle(520, S9G_X, S9G_Y, S9G_Z, 90.0, -1, -1, -1);
            SetPVarInt(playerid, "s9gcar", car);
            PutPlayerInVehicle(playerid, car, 0);
            S5bSay(playerid, "[TEST S9G] step 4: you fly a Hydra now (facing west)");
        }
        case 5:
        {
            S5bSay(playerid, "[TEST S9G] step 5: press the flare button once (Hydra flare)");
        }
        case 6:
        {
            S5bSay(playerid, "[TEST S9G] step 6: lock on MC_Walker (target button 2 s), then fire a missile");
            delay = 4000;
        }
        case 7:
        {
            S5bSay(playerid, "[TEST S9G] step 7: fire a missile without lock (ROCKET button)");
        }
        case 8:
        {
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S9G] step 8: out of the Hydra");
            delay = 2000;
        }
        case 9:
        {
            car = GetPVarInt(playerid, "s9gcar");
            if (car > 0)
            {
                DestroyVehicle(car);
            }
            SetPVarInt(playerid, "s9gcar", 0);
            SetPlayerPos(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
            if (WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId) && !IsPlayerNPC(WalkerId))
            {
                SetPlayerPos(WalkerId, SPAWN_X + 10.0, SPAWN_Y, SPAWN_Z);
            }
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S9G] done");
            printf("[TEST S9G] done: id %d, all S9g steps sent by the server", playerid);
            SetPVarInt(playerid, "s9g", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9g", step + 1);
    SetTimerEx("TestS9gStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9h turret (Rhino, bomba, SWAT) ----
// Arah turret di skrin orang lain = depan kamera kau dalam aim 203 (mod 18), dihantar setiap kitaran sync 200 bila
// pandu kenderaan turret (R5 HasTurret). Meriam / air = KEY_FIRE dalam sync 200 dari keadaan GTA kau.

#define S9H_X 2520.0       // tempat sama dengan S9g (jalan y -1674), arah barat
#define S9H_Y -1674.0
#define S9H_Z 14.0
#define S9H_WALKER_X 2490.0

forward TestS9hStep(playerid);

S9hVehicle(playerid, model)
{
    new car = GetPVarInt(playerid, "s9hcar");
    if (car > 0)
    {
        DestroyVehicle(car);
    }
    car = CreateVehicle(model, S9H_X, S9H_Y, S9H_Z, 90.0, -1, -1, -1);
    SetPVarInt(playerid, "s9hcar", car);
    PutPlayerInVehicle(playerid, car, 0);
}

public TestS9hStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s9h"), delay = 3000, car;
    switch (step)
    {
        case 1:
        {
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            ResetPlayerWeapons(playerid);
            SetPlayerHealth(playerid, 100.0);
            if (WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId) && !IsPlayerNPC(WalkerId))
            {
                SetPlayerVirtualWorld(WalkerId, 0);
                SetPlayerInterior(WalkerId, 0);
                SetPlayerPos(WalkerId, S9H_WALKER_X, S9H_Y, 13.5);
                SetPlayerHealth(WalkerId, 100.0);
            }
            SetPVarInt(playerid, "s9hcar", 0);
            S9hVehicle(playerid, 432);
            S5bSay(playerid, "[TEST S9H] step 1: you drive a Rhino (facing west), MC_Walker stands 30 m in front");
        }
        case 2:
        {
            S5bSay(playerid, "[TEST S9H] step 2: turn the camera to the left (south) slowly: the turret follows");
            delay = 3500;
        }
        case 3:
        {
            new Float:fx, Float:fy, Float:fz, mode = GetPlayerCameraMode(playerid);
            GetPlayerCameraFrontVector(playerid, fx, fy, fz);
            printf("[TEST S9H] step 3: camera front of id %d (%.2f, %.2f, %.2f), camera mode %d", playerid, fx, fy, fz,
                mode);
            if (fy < -0.8 && mode == 18)
            {
                printf("[TEST S9H] turret aim reached the server: id %d looks south (camera mode 18)", playerid);
            }
            S5bSay(playerid, "[TEST S9H] step 3: turn the camera back to MC_Walker (west)");
            delay = 2500;
        }
        case 4:
        {
            S5bSay(playerid, "[TEST S9H] step 4: fire the cannon once (fire button)");
        }
        case 5:
        {
            S9hVehicle(playerid, 407);
            S5bSay(playerid, "[TEST S9H] step 5: you drive a fire truck now (facing west)");
        }
        case 6:
        {
            S5bSay(playerid, "[TEST S9H] step 6: hold the water button 2 s (fire truck water cannon)");
            delay = 3500;
        }
        case 7:
        {
            // GTA mobile GetCarGunFired: air SWAT perlu senjata di tangan ada peluru (bomba dikecualikan)
            GivePlayerWeapon(playerid, 28, 200);
            S9hVehicle(playerid, 601);
            S5bSay(playerid, "[TEST S9H] step 7: you drive a SWAT van now (facing west, Micro Uzi given: mobile GTA needs ammo for it)");
        }
        case 8:
        {
            S5bSay(playerid, "[TEST S9H] step 8: hold the water button 1.5 s (SWAT water cannon)");
        }
        case 9:
        {
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S9H] step 9: out of the SWAT van");
            delay = 2000;
        }
        case 10:
        {
            car = GetPVarInt(playerid, "s9hcar");
            if (car > 0)
            {
                DestroyVehicle(car);
            }
            SetPVarInt(playerid, "s9hcar", 0);
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S9H] done");
            printf("[TEST S9H] done: id %d, all S9h steps sent by the server", playerid);
            SetPVarInt(playerid, "s9h", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9h", step + 1);
    SetTimerEx("TestS9hStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9i payung terjun, muncung Hydra, nitro pemain lain ----
// SA-MP tiada sync objek payung / nitro: setiap game buat sendiri ikut sync dia (R5): animasi PARACHUTE + senjata 46
// dalam 207 = objek payung pada ped dia; medan tujahan Hydra dalam 200 = muncung enjin; KEY_FIRE dalam 200 (kereta
// dengan komponen nitro) = nitro. Bot CI: mesej "walker: ..." = "anim:PARACHUTE:PARA_float" (payung) / "carkeys:4"
// (nitro); muncung Hydra palsu 45 darjah. NPC laptop: rakaman mc_para (MC_S9I_PARA) untuk payung sahaja (NPC tak boleh
// terbang Hydra / tekan nitro tanpa rakaman pemandu). Telefon kedua bernama MC_Walker: ikut mesej sendiri.

#define S9I_X 2493.0       // tempat rakaman NPC mc_para (npc/make_rec.py SHOW_X, jalan y -1674)
#define S9I_WALKER_Y -1674.0
#define S9I_Y -1684.0
#define S9I_Z 13.5
#define S9I_DROP 60.0      // telefon kedua: jatuh dari 60 m, buka payung sendiri

forward TestS9iStep(playerid);

stock S9iVehicle(playerid, model)
{
    new car = GetPVarInt(playerid, "s9icar");
    if (car)
    {
        DestroyVehicle(car);
    }
    car = CreateVehicle(model, S9I_X, S9I_WALKER_Y, S9I_Z, 270.0, -1, -1, -1);
    SetPVarInt(playerid, "s9icar", car);
    return car;
}

public TestS9iStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        S9iWatch = false;
        return 0;
    }
    new step = GetPVarInt(playerid, "s9i"), delay = 3000, car;
    new walker = WalkerId;
    if (walker != INVALID_PLAYER_ID && !IsPlayerConnected(walker))
    {
        walker = INVALID_PLAYER_ID;
    }
    new bool:npc = walker != INVALID_PLAYER_ID && IsPlayerNPC(walker);
    new bool:bot = walker != INVALID_PLAYER_ID && !npc;
    switch (step)
    {
        case 1:
        {
            S9iWatch = true;
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, S9I_X, S9I_Y, S9I_Z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetPlayerHealth(playerid, 100.0);
            ResetPlayerWeapons(playerid);
            SetPVarInt(playerid, "s9icar", 0);
            if (walker != INVALID_PLAYER_ID)
            {
                SetPlayerVirtualWorld(walker, 0);
                SetPlayerInterior(walker, 0);
            }
            if (bot)
            {
                SetPlayerPos(walker, S9I_X, S9I_WALKER_Y, S9I_Z);
                SetPlayerFacingAngle(walker, 270.0);
                SetPlayerHealth(walker, 100.0);
                ResetPlayerWeapons(walker);
            }
            S5bSay(playerid, "[TEST S9I] step 1: MC_Walker stands 10 m north of you (look north)");
        }
        case 2:
        {
            if (npc)
            {
                TellWalker(walker, "MC_S9I_PARA");
                S5bSay(playerid, "[TEST S9I] step 2: MC_Walker (NPC, 17 s) comes down 40 m with a parachute: it opens over him, turns left, he lands, it disappears");
                SetPVarInt(playerid, "s9i", 6);  // NPC: tiada Hydra / nitro (perlu rakaman pemandu), terus tamat
                SetTimerEx("TestS9iStep", 18000, false, "i", playerid);
                return 1;
            }
            if (bot)
            {
                S9fArm(walker, WEAPON_PARACHUTE, 1);
                SetPlayerPos(walker, S9I_X, S9I_WALKER_Y, S9I_Z + S9I_DROP);
                SendClientMessage(walker, COLOR_TEST, "[TEST S9I] walker: open the parachute now");
            }
            S5bSay(playerid, "[TEST S9I] step 2: MC_Walker falls from 60 m above the road and opens a parachute: the parachute shows over him");
        }
        case 3:
        {
            if (walker != INVALID_PLAYER_ID)
            {
                new index = GetPlayerAnimationIndex(walker), lib[32], name[32];
                lib[0] = EOS;
                name[0] = EOS;
                if (index)
                {
                    GetAnimationName(index, lib, sizeof lib, name, sizeof name);
                }
                printf("[TEST S9I] MC_Walker animation index %d (%s:%s), weapon %d", index, lib, name,
                       GetPlayerWeapon(walker));
            }
            S5bSay(playerid, "[TEST S9I] step 3: MC_Walker floats down with the parachute and lands (the parachute goes away)");
            delay = 5000;
        }
        case 4:
        {
            if (bot)
            {
                ResetPlayerWeapons(walker);
                car = S9iVehicle(playerid, 520);
                SeatWalker(walker, car, 0);
                SendClientMessage(walker, COLOR_TEST, "[TEST S9I] walker: turn the Hydra nozzles down and back now");
            }
            S5bSay(playerid, "[TEST S9I] step 4: MC_Walker sits in a Hydra on the road: the engine nozzles turn down (hover) and back");
            delay = 6000;
        }
        case 5:
        {
            if (bot)
            {
                car = S9iVehicle(playerid, 560);
                AddVehicleComponent(car, 1010);  // nitro 10x
                SeatWalker(walker, car, 0);
                SendClientMessage(walker, COLOR_TEST, "[TEST S9I] walker: nitro now");
            }
            S5bSay(playerid, "[TEST S9I] step 5: MC_Walker sits in a Sultan with nitro and fires it: nitro flames from the exhaust");
            delay = 5000;
        }
        case 6:
        {
            if (bot && IsPlayerInAnyVehicle(walker))
            {
                UnseatWalker(walker);
            }
            delay = 2000;
        }
        default:
        {
            S9iWatch = false;
            car = GetPVarInt(playerid, "s9icar");
            if (car)
            {
                DestroyVehicle(car);
            }
            SetPVarInt(playerid, "s9icar", 0);
            if (bot)
            {
                ResetPlayerWeapons(walker);
            }
            SendClientMessage(playerid, COLOR_OK, "[TEST S9I] done");
            printf("[TEST S9I] done: id %d, all S9i steps sent by the server", playerid);
            SetPVarInt(playerid, "s9i", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9i", step + 1);
    SetTimerEx("TestS9iStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9j hidraulik pemain lain ----
// SA-MP tiada sync hidraulik: pad pemandu = kekunci 200 (R5): hon (KEY_CROUCH) baru = kereta naik / turun, kekunci
// analog (KEY_ANALOG_UP / DOWN / LEFT / RIGHT, numpad PC) = roda depan / belakang / kiri / kanan; setiap game jalankan
// HydraulicControl GTA ikut kekunci tu. Bot CI: mesej "walker: ..." = "carkeys:<kekunci>:<saat>". NPC laptop: mesej
// MC_S9J_LOW lalu PutPlayerInVehicle = rakaman pemandu mc_low (14 s). Telefon kedua bernama MC_Walker: ikut mesej.

#define S9J_X 2493.0       // tempat rakaman NPC mc_low (npc/make_rec.py LOW_X, jalan y -1674)
#define S9J_WALKER_Y -1674.0
#define S9J_Y -1684.0
#define S9J_Z 13.5
#define S9J_CAR2_X 2507.0  // Savanna kau (langkah 6), di jalan timur Savanna MC_Walker

forward TestS9jStep(playerid);

stock S9jCar(playerid, const pvar[], Float:x, Float:y)
{
    new car = GetPVarInt(playerid, pvar);
    if (car)
    {
        DestroyVehicle(car);
    }
    car = CreateVehicle(567, x, y, S9J_Z, 90.0, -1, -1, -1);  // Savanna (lowrider), arah barat macam rakaman
    AddVehicleComponent(car, 1087);  // hidraulik
    SetPVarInt(playerid, pvar, car);
    return car;
}

public TestS9jStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        S9jWatch = false;
        return 0;
    }
    new step = GetPVarInt(playerid, "s9j"), delay = 3000, car;
    new walker = WalkerId;
    if (walker != INVALID_PLAYER_ID && !IsPlayerConnected(walker))
    {
        walker = INVALID_PLAYER_ID;
    }
    new bool:npc = walker != INVALID_PLAYER_ID && IsPlayerNPC(walker);
    new bool:bot = walker != INVALID_PLAYER_ID && !npc;
    switch (step)
    {
        case 1:
        {
            S9jWatch = true;
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            SetPlayerPos(playerid, S9J_X, S9J_Y, S9J_Z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetPlayerHealth(playerid, 100.0);
            SetPVarInt(playerid, "s9jcar", 0);
            SetPVarInt(playerid, "s9jcar2", 0);
            if (walker != INVALID_PLAYER_ID)
            {
                SetPlayerVirtualWorld(walker, 0);
                SetPlayerInterior(walker, 0);
            }
            if (npc)
            {
                // kerusi pemandu seterusnya = rakaman mc_low; dihantar satu langkah sebelum PutPlayerInVehicle supaya
                // mesej pasti sampai dulu
                TellWalker(walker, "MC_S9J_LOW");
            }
            if (bot)
            {
                if (IsPlayerInAnyVehicle(walker))
                {
                    UnseatWalker(walker);
                }
                SetPlayerPos(walker, S9J_X + 4.0, S9J_WALKER_Y, S9J_Z);
                ResetPlayerWeapons(walker);
            }
            S5bSay(playerid, "[TEST S9J] step 1: MC_Walker stands 10 m north of you (look north)");
        }
        case 2:
        {
            car = S9jCar(playerid, "s9jcar", S9J_X, S9J_WALKER_Y);
            if (npc)
            {
                SeatWalker(walker, car, 0);  // OnNPCEnterVehicle: rakaman pemandu mc_low (mesej langkah 1)
                S5bSay(playerid, "[TEST S9J] step 2: MC_Walker (NPC, 14 s) in a Savanna with hydraulics: horn = car up, front / left / back right wheels jump, horn = car down");
                SetPVarInt(playerid, "s9j", 6);  // NPC: satu rakaman untuk langkah 2-5
                SetTimerEx("TestS9jStep", 15000, false, "i", playerid);
                return 1;
            }
            if (walker != INVALID_PLAYER_ID)
            {
                SeatWalker(walker, car, 0);
                SendClientMessage(walker, COLOR_TEST, "[TEST S9J] walker: hydraulics up now");
            }
            S5bSay(playerid, "[TEST S9J] step 2: MC_Walker sits in a Savanna with hydraulics and presses the horn: the car rises (hydraulics sound)");
            delay = 4000;
        }
        case 3:
        {
            if (bot)
            {
                SendClientMessage(walker, COLOR_TEST, "[TEST S9J] walker: front wheels now");
            }
            S5bSay(playerid, "[TEST S9J] step 3: MC_Walker moves the front wheels (the front of the Savanna jumps)");
        }
        case 4:
        {
            if (bot)
            {
                SendClientMessage(walker, COLOR_TEST, "[TEST S9J] walker: left wheels now");
            }
            S5bSay(playerid, "[TEST S9J] step 4: MC_Walker moves the left wheels (the Savanna tilts)");
        }
        case 5:
        {
            if (bot)
            {
                SendClientMessage(walker, COLOR_TEST, "[TEST S9J] walker: hydraulics down now");
            }
            S5bSay(playerid, "[TEST S9J] step 5: MC_Walker presses the horn again: the car goes back down");
        }
        case 6:
        {
            if (walker != INVALID_PLAYER_ID && IsPlayerInAnyVehicle(walker))
            {
                UnseatWalker(walker);
            }
            car = S9jCar(playerid, "s9jcar2", S9J_CAR2_X, S9J_WALKER_Y);
            PutPlayerInVehicle(playerid, car, 0);
            S5bSay(playerid, "[TEST S9J] step 6: you drive a Savanna with hydraulics: press the horn (up / down), then swipe the hydraulics button (wheels)");
            delay = 8000;
        }
        case 7:
        {
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            S5bSay(playerid, "[TEST S9J] step 7: out of the Savanna");
            delay = 2000;
        }
        default:
        {
            S9jWatch = false;
            car = GetPVarInt(playerid, "s9jcar");
            if (car)
            {
                DestroyVehicle(car);
            }
            car = GetPVarInt(playerid, "s9jcar2");
            if (car)
            {
                DestroyVehicle(car);
            }
            SetPVarInt(playerid, "s9jcar", 0);
            SetPVarInt(playerid, "s9jcar2", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S9J] done");
            printf("[TEST S9J] done: id %d, all S9j steps sent by the server", playerid);
            SetPVarInt(playerid, "s9j", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9j", step + 1);
    SetTimerEx("TestS9jStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9k tetapan server + carjack ----
// B1 nama kawasan (InitGame EnableZoneNames: SA-MP 0.3.7 sentiasa mati, open.mp config "use_zone_names"), B3 penanda
// masuk / keluar bangunan (DisableInteriorEnterExits dalam OnGameModeInit), B4 bonus stunt (EnableStuntBonusForPlayer =
// global $709 skrip SA-MP), A7 carjack: MC_Walker diletak di kerusi pemandu Sultan yang kau pandu = R5 "Car Jacked"
// (kau keluar 1 m atas). NPC laptop: OnNPCEnterVehicle main rakaman pemandu mc_drive (Sultan kau dibawa ke barat).

#define S9K_BIKE_X 2470.0  // NRG-500 di jalan MC_Walker, arah timur (ruang wheelie)
#define S9K_CAR_X 2507.5   // S6B_START_X: rakaman pemandu NPC mc_drive bermula di sini, arah barat
#define S9K_ROAD_Y -1674.0
#define S9K_Z 13.4

forward TestS9kStep(playerid);

stock S9kVehicle(playerid, model, Float:x, Float:angle)
{
    new v = GetPVarInt(playerid, "s9kcar");
    if (v)
    {
        DestroyVehicle(v);
    }
    v = CreateVehicle(model, x, S9K_ROAD_Y, S9K_Z, angle, -1, -1, -1);
    SetPVarInt(playerid, "s9kcar", v);
    return v;
}

public TestS9kStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        S9kWatch = false;
        return 0;
    }
    new step = GetPVarInt(playerid, "s9k"), delay = 3000, v;
    new walker = WalkerId;
    if (walker != INVALID_PLAYER_ID && !IsPlayerConnected(walker))
    {
        walker = INVALID_PLAYER_ID;
    }
    new bool:bot = walker != INVALID_PLAYER_ID && !IsPlayerNPC(walker);
    switch (step)
    {
        case 1:
        {
            S9kWatch = true;
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            SetPlayerPos(playerid, S9K_BIKE_X, S9K_ROAD_Y - 6.0, S9K_Z + 0.1);
            SetPlayerHealth(playerid, 100.0);
            SetPVarInt(playerid, "s9kcar", 0);
            if (bot && IsPlayerInAnyVehicle(walker))
            {
                UnseatWalker(walker);
            }
            S5bSay(playerid, "[TEST S9K] step 1: no yellow marker at CJ's door (DisableInteriorEnterExits); zone names follow the server");
        }
        case 2:
        {
            v = S9kVehicle(playerid, 522, S9K_BIKE_X, 270.0);  // NRG-500
            PutPlayerInVehicle(playerid, v, 0);
            EnableStuntBonusForPlayer(playerid, 0);
            S5bSay(playerid, "[TEST S9K] step 2: stunt bonus OFF: wheelie on the NRG-500 for 5 s (no bonus money)");
            delay = 10000;
        }
        case 3:
        {
            EnableStuntBonusForPlayer(playerid, 1);
            S5bSay(playerid, "[TEST S9K] step 3: stunt bonus ON: wheelie again (WHEELIE BONUS text + money)");
            delay = 10000;
        }
        case 4:
        {
            v = S9kVehicle(playerid, 560, S9K_CAR_X, 90.0);  // Sultan, arah barat
            PutPlayerInVehicle(playerid, v, 0);
            S5bSay(playerid, "[TEST S9K] step 4: you drive a Sultan: stay in the driver seat");
        }
        case 5:
        {
            v = GetPVarInt(playerid, "s9kcar");
            if (walker != INVALID_PLAYER_ID && v)
            {
                SeatWalker(walker, v, 0);  // NPC: OnNPCEnterVehicle = rakaman pemandu mc_drive
            }
            S5bSay(playerid, "[TEST S9K] step 5: MC_Walker takes the driver seat of your Sultan: you are thrown out (Car jacked!)");
            delay = 4000;
        }
        case 6:
        {
            new name[MAX_PLAYER_NAME];
            GetPlayerName(playerid, name, sizeof name);
            printf("[TEST S9K] after the jack: %s state %d (1 = on foot), MC_Walker state %d (2 = driver)", name,
                   GetPlayerState(playerid), walker != INVALID_PLAYER_ID ? GetPlayerState(walker) : -1);
            if (walker != INVALID_PLAYER_ID && IsPlayerInAnyVehicle(walker))
            {
                UnseatWalker(walker);
            }
            S5bSay(playerid, "[TEST S9K] step 6: MC_Walker gets out");
        }
        default:
        {
            S9kWatch = false;
            v = GetPVarInt(playerid, "s9kcar");
            if (v)
            {
                DestroyVehicle(v);
            }
            SetPVarInt(playerid, "s9kcar", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S9K] done");
            printf("[TEST S9K] done: id %d, all S9k steps sent by the server", playerid);
            SetPVarInt(playerid, "s9k", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9k", step + 1);
    SetTimerEx("TestS9kStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9l ghost mode open.mp ----
// TogglePlayerGhostMode: server menulis aksi khas 3 (masuk kenderaan) dalam setiap sync 207 pemain tu, tiada RPC. Client lain:
// orang dan kenderaan menembusi dia, tapi dia mesti tetap nampak membidik, menembak, naik dan turun kenderaan.
#if defined MC_OPENMP
native bool:TogglePlayerGhostMode(playerid, bool:enable);
native bool:GetPlayerGhostMode(playerid);
#endif

stock bool:S9lGhost(playerid, bool:on)  // false = server ni tiada ghost mode
{
#if defined MC_OPENMP
    return TogglePlayerGhostMode(playerid, on) && GetPlayerGhostMode(playerid) == on;
#else
    #pragma unused playerid, on
    return false;
#endif
}

stock S9lTell(playerid, walker, const text[])  // bot kedua mula ikut mesej ni
{
    S5bSay(playerid, text);
    SendClientMessage(walker, COLOR_TEST, text);
}

forward TestS9lStep(playerid);

public TestS9lStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s9l"), delay = 4000, v = GetPVarInt(playerid, "s9lcar");
    new walker = WalkerId;
    if (walker == INVALID_PLAYER_ID || !IsPlayerConnected(walker))
    {
        SendClientMessage(playerid, COLOR_TEST, "[TEST S9L] needs a second player (MC_Walker): try /ghost with a friend");
        SetPVarInt(playerid, "s9l", 99);
        return 1;
    }
    switch (step)
    {
        case 1:
        {
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerVirtualWorld(walker, 0);
            if (IsPlayerInAnyVehicle(playerid))
            {
                RemovePlayerFromVehicle(playerid);
            }
            if (IsPlayerInAnyVehicle(walker))
            {
                UnseatWalker(walker);
            }
            SetPlayerPos(playerid, S9K_BIKE_X, S9K_ROAD_Y - 6.0, S9K_Z + 0.1);
            SetPlayerPos(walker, S9K_BIKE_X, S9K_ROAD_Y - 2.0, S9K_Z + 0.1);
            SetPlayerHealth(playerid, 100.0);
            GivePlayerWeapon(walker, 24, 200);
            S5bSay(playerid, "[TEST S9L] step 1: MC_Walker stands in front of you: walk into him, he is solid");
        }
        case 2:
        {
            if (!S9lGhost(walker, true))
            {
                SendClientMessage(playerid, COLOR_TEST, "[TEST S9L] this server has no ghost mode (open.mp only)");
                print("[TEST S9L] this server has no ghost mode (open.mp only)");
                SetPVarInt(playerid, "s9l", 99);
                return 1;
            }
            S9lTell(playerid, walker, "[TEST S9L] step 2: ghost mode ON for MC_Walker: walk through him");
            delay = 6000;
        }
        case 3:
        {
            S9lTell(playerid, walker, "[TEST S9L] step 3: walker: aim and shoot now (you see it, your bullets still hit him)");
            delay = 6000;
        }
        case 4:
        {
            v = CreateVehicle(560, S9K_BIKE_X, S9K_ROAD_Y, S9K_Z, 270.0, -1, -1, -1);
            SetPVarInt(playerid, "s9lcar", v);
            SeatWalker(walker, v, 0);
            S9lTell(playerid, walker, "[TEST S9L] step 4: MC_Walker sits in the Sultan");
            delay = 5000;
        }
        case 5:
        {
            UnseatWalker(walker);
            S9lTell(playerid, walker, "[TEST S9L] step 5: the server takes him out: he stands beside the Sultan, not in it");
        }
        case 6:
        {
            printf("[TEST S9L] MC_Walker state %d (1 = on foot), ghost %d", GetPlayerState(walker), S9lGhost(walker, true));
            S9lGhost(walker, false);
            S9lTell(playerid, walker, "[TEST S9L] step 6: ghost mode OFF: MC_Walker is solid again");
        }
        default:
        {
            if (v)
            {
                DestroyVehicle(v);
            }
            SetPVarInt(playerid, "s9lcar", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S9L] done");
            printf("[TEST S9L] done: id %d, all S9l steps sent by the server", playerid);
            SetPVarInt(playerid, "s9l", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9l", step + 1);
    SetTimerEx("TestS9lStep", delay, false, "i", playerid);
    return 1;
}

// ---- S10 dialog + senarai pemain ----
// ShowPlayerDialog 6 gaya (RPC 61) + OnDialogResponse (RPC 62: butang, item, teks macam client SA-MP), dialog disorok
// server (dialogid -1, tiada jawapan), OnPlayerClickPlayer (RPC 23, ketik pemain dalam senarai pemain, sumber 0).
// Langkah seterusnya bila jawapan sampai (bot CI 1 s), atau selepas 30 s tanpa jawapan.

#define S10_DIALOG 1000  // dialog langkah n = 1000 + n
#define S10_WAIT 30000

forward TestS10Step(playerid, step);
forward TestS10Timeout(playerid, step);

stock S10Go(playerid, step, delay)
{
    SetPVarInt(playerid, "s10", step);
    SetTimerEx("TestS10Step", delay, false, "ii", playerid, step);
}

public TestS10Step(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s10") != step)
    {
        return 0;
    }
    switch (step)
    {
        case 1:
        {
            ShowPlayerDialog(playerid, S10_DIALOG + 1, DIALOG_STYLE_MSGBOX, "S10 Message",
                             "{FFFFFF}Line one\n\t{3EE6FF}Line two (tab + colour)", "OK", "");
            S5bSay(playerid, "[TEST S10] step 1: message box: press OK");
        }
        case 2:
        {
            ShowPlayerDialog(playerid, S10_DIALOG + 2, DIALOG_STYLE_INPUT, "S10 Input",
                             "Type {3EE6FF}hello MALAYCITY{FFFFFF} and press Send", "Send", "Cancel");
            S5bSay(playerid, "[TEST S10] step 2: input: type hello MALAYCITY, press Send");
        }
        case 3:
        {
            ShowPlayerDialog(playerid, S10_DIALOG + 3, DIALOG_STYLE_LIST, "S10 List",
                             "Item A\n{FF2E4D}Item B\nItem C\nItem D", "Pick", "Back");
            S5bSay(playerid, "[TEST S10] step 3: list: pick Item B (red), press Pick");
        }
        case 4:
        {
            ShowPlayerDialog(playerid, S10_DIALOG + 4, DIALOG_STYLE_PASSWORD, "S10 Password",
                             "Type secret12 and press Quit (the right button)", "Login", "Quit");
            S5bSay(playerid, "[TEST S10] step 4: password: type secret12, press Quit");
        }
        case 5:
        {
            ShowPlayerDialog(playerid, S10_DIALOG + 5, DIALOG_STYLE_TABLIST, "S10 Tablist",
                             "Deagle\t$5000\t100\n{FF0000}Sawnoff\t$5000\t100\nPistol\t$1000\t50", "Buy", "Close");
            S5bSay(playerid, "[TEST S10] step 5: tablist: pick Sawnoff (red), press Buy");
        }
        case 6:
        {
            ShowPlayerDialog(playerid, S10_DIALOG + 6, DIALOG_STYLE_TABLIST_HEADERS, "S10 Shop",
                             "Vehicle\tPrice\nInfernus\t{4ADE80}$95000\nSultan\t{4ADE80}$35000", "Buy", "Close");
            S5bSay(playerid, "[TEST S10] step 6: tablist with headers: pick Sultan, press Buy");
        }
        case 7:
        {
            ShowPlayerDialog(playerid, S10_DIALOG + 7, DIALOG_STYLE_MSGBOX, "S10 Hide",
                             "The server hides this dialog in 3 s.\nDo not press anything.", "OK", "");
            S5bSay(playerid, "[TEST S10] step 7: the server hides this dialog in 3 s, do not press anything");
            S10Go(playerid, 8, 3000);
            return 1;
        }
        case 8:
        {
            ShowPlayerDialog(playerid, -1, DIALOG_STYLE_MSGBOX, "", "", "", "");  // SA-MP: dialogid -1 = tutup
            S5bSay(playerid, "[TEST S10] step 8: dialog 1007 hidden by the server (ShowPlayerDialog -1)");
            S10Go(playerid, 9, 2500);
            return 1;
        }
        case 9:
        {
            S5bSay(playerid, "[TEST S10] step 9: open the player list (TAB) and tap a player (yourself is fine, NPC bots are not listed)");
        }
        default:
        {
            SetPVarInt(playerid, "s10", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S10] done");
            printf("[TEST S10] done: id %d, all S10 steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS10Timeout", S10_WAIT, false, "ii", playerid, step);
    return 1;
}

public TestS10Timeout(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s10") != step)
    {
        return 0;
    }
    printf("[TEST S10] step %d: no answer in %d s, next step", step, S10_WAIT / 1000);
    S10Go(playerid, step + 1, 100);
    return 1;
}

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    printf("[TEST S10] OnDialogResponse id %d: dialog %d, response %d, listitem %d, inputtext \"%s\" (%d)", playerid,
           dialogid, response, listitem, inputtext, strlen(inputtext));
    new step = GetPVarInt(playerid, "s10");
    if (step >= 1 && step <= 6 && dialogid == S10_DIALOG + step)
    {
        new text[144];
        format(text, sizeof text, "[TEST S10] dialog %d answered: button %d, item %d, text \"%s\"", dialogid,
               response, listitem, inputtext);
        SendClientMessage(playerid, COLOR_OK, text);
        S10Go(playerid, step + 1, 1500);
    }
    return 1;
}

public OnPlayerClickPlayer(playerid, clickedplayerid, source)
{
    new name[MAX_PLAYER_NAME], other[MAX_PLAYER_NAME], text[144];
    GetPlayerName(playerid, name, sizeof name);
    GetPlayerName(clickedplayerid, other, sizeof other);
    printf("[TEST S10] OnPlayerClickPlayer: %s (id %d) clicked %s (id %d), source %d", name, playerid, other,
           clickedplayerid, source);
    format(text, sizeof text, "[TEST S10] you tapped %s (id %d) in the player list (source %d)", other, clickedplayerid,
           source);
    SendClientMessage(playerid, COLOR_OK, text);
    if (GetPVarInt(playerid, "s10") == 9)
    {
        S10Go(playerid, 10, 1000);
    }
    return 1;
}

// ---- S11a dunia + teks skrin ----
// GameText (RPC 73: gaya = baris mesej besar GTA), SetPlayerTime (29), TogglePlayerClock (30), SetPlayerWeather (152),
// TogglePlayerWidescreen (111, native open.mp sahaja: dikompil bila MC_OPENMP ditakrif, CI samp_test). Satu langkah
// setiap 2.5 s; telefon log setiap RPC, server cetak langkah.

#if defined MC_OPENMP
native TogglePlayerWidescreen(playerid, bool:wide);
#endif

forward TestS11aStep(playerid);

public TestS11aStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s11a"), delay = 2500, text[144];
    SetPVarInt(playerid, "s11a", step + 1);
    switch (step)
    {
        case 1, 2, 3, 7:
        {
            new style = step == 7 ? 6 : step - 1;
            format(text, sizeof text, "~g~S11A ~w~style %d", style);
            GameTextForPlayer(playerid, text, 2000, style);
            printf("[TEST S11A] step %d: GameText style %d", step, style);
        }
        case 4:
        {
            GameTextForPlayer(playerid, "Press ~k~~PED_FIREWEAPON~ to shoot", 2000, 3);
            print("[TEST S11A] step 4: GameText style 3 with a key token (phone shows (FIRE))");
        }
        case 5:
        {
            GameTextForPlayer(playerid, "odd tilde ~r~red~ end", 2000, 4);
            print("[TEST S11A] step 5: GameText style 4 with an odd tilde (phone turns it into a space)");
        }
        case 6:
        {
            GameTextForPlayer(playerid, "trailing spaces   ", 2000, 5);
            print("[TEST S11A] step 6: GameText style 5 with trailing spaces (phone removes them)");
        }
        case 8:
        {
            new big[210];
            for (new i = 0; i < 201; i++)
            {
                big[i] = 'x';
            }
            big[201] = 0;
            GameTextForPlayer(playerid, big, 2000, 3);
            GameTextForPlayer(playerid, "style nine", 2000, 9);
            print("[TEST S11A] step 8: GameText 201 chars + style 9 (phone ignores both, like SA-MP)");
            delay = 1500;
        }
        case 9:
        {
            SetPlayerTime(playerid, 22, 30);
            SetPlayerWeather(playerid, 8);
            S5bSay(playerid, "[TEST S11A] step 9: night 22:30 + storm (weather 8 at once, clock off)");
            delay = 4000;
        }
        case 10:
        {
            TogglePlayerClock(playerid, 1);
            SetPlayerWeather(playerid, 1);
            S5bSay(playerid, "[TEST S11A] step 10: HUD clock on (time passes), weather 1 changes slowly");
            delay = 5000;
        }
        case 11:
        {
            TogglePlayerClock(playerid, 0);
            S5bSay(playerid, "[TEST S11A] step 11: HUD clock off, time held where it is");
            delay = 3000;
        }
        case 12:
        {
#if defined MC_OPENMP
            TogglePlayerWidescreen(playerid, true);
            S5bSay(playerid, "[TEST S11A] step 12: widescreen on (black bars, GTA HUD hidden)");
#else
            S5bSay(playerid, "[TEST S11A] step 12: widescreen skipped (SA-MP 0.3.7 server has no native, open.mp only)");
#endif
            delay = 3000;
        }
        case 13:
        {
#if defined MC_OPENMP
            TogglePlayerWidescreen(playerid, false);
#endif
            SetPlayerTime(playerid, 12, 0);
            SetPlayerWeather(playerid, 1);
            S5bSay(playerid, "[TEST S11A] step 13: widescreen off, 12:00 clear again");
            delay = 1500;
        }
        default:
        {
            SetPVarInt(playerid, "s11a", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S11A] done");
            printf("[TEST S11A] done: id %d, all S11a steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS11aStep", delay, false, "i", playerid);
    return 1;
}

// ---- S11b TextDraw ----
// PlayerShowTextDraw (134), PlayerHideTextDraw (135), PlayerTextDrawSetString (105). Id global dari 0, pemain id + 2048
// di telefon. Satu langkah setiap 2.5 s; telefon log setiap RPC (CI: susun atur 1280 x 720 dari game palsu).

new Text:S11bTitle = Text:INVALID_TEXT_DRAW, Text:S11bSprite = Text:INVALID_TEXT_DRAW;
new PlayerText:S11bPlayer[MAX_PLAYERS] = {PlayerText:INVALID_TEXT_DRAW, ...};

forward TestS11bStep(playerid);

public TestS11bStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s11b"), delay = 2500;
    SetPVarInt(playerid, "s11b", step + 1);
    switch (step)
    {
        case 1:
        {
            if (S11bTitle != Text:INVALID_TEXT_DRAW)
            {
                TextDrawDestroy(S11bTitle);
            }
            S11bTitle = TextDrawCreate(320.0, 200.0, "S11B ~r~global~w~ text");
            TextDrawFont(S11bTitle, 1);
            TextDrawLetterSize(S11bTitle, 0.5, 2.0);
            TextDrawTextSize(S11bTitle, 0.0, 200.0);  // tengah: y = lebar kotak
            TextDrawAlignment(S11bTitle, 2);
            TextDrawColor(S11bTitle, 0xFFFFFFFF);
            TextDrawSetShadow(S11bTitle, 0);
            TextDrawSetOutline(S11bTitle, 1);
            TextDrawBackgroundColor(S11bTitle, 0x000000FF);
            TextDrawSetProportional(S11bTitle, 1);
            TextDrawUseBox(S11bTitle, 1);
            TextDrawBoxColor(S11bTitle, 0x000000AA);
            TextDrawShowForPlayer(playerid, S11bTitle);
            printf("[TEST S11B] step 1: global textdraw %d shown (font 1, centre, box, outline)", _:S11bTitle);
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11B] step 1: white S11B global text in a dark box, middle of the screen");
        }
        case 2:
        {
            new PlayerText:td = CreatePlayerTextDraw(playerid, 600.0, 100.0, "player ~g~TD~w~ right");
            S11bPlayer[playerid] = td;
            PlayerTextDrawFont(playerid, td, 3);
            PlayerTextDrawLetterSize(playerid, td, 0.4, 1.6);
            PlayerTextDrawTextSize(playerid, td, 100.0, 50.0);
            PlayerTextDrawAlignment(playerid, td, 3);
            PlayerTextDrawColor(playerid, td, 0x33CCFFFF);
            PlayerTextDrawSetShadow(playerid, td, 2);
            PlayerTextDrawSetOutline(playerid, td, 0);
            PlayerTextDrawBackgroundColor(playerid, td, 0x000000AA);
            PlayerTextDrawSetProportional(playerid, td, 1);
            PlayerTextDrawSetSelectable(playerid, td, 1);
            PlayerTextDrawShow(playerid, td);
            printf("[TEST S11B] step 2: player textdraw %d shown (font 3, right, shadow, selectable)", _:td);
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11B] step 2: blue player TD text at the top right (heading font)");
        }
        case 3:
        {
            TextDrawSetString(S11bTitle, "S11B updated~n~second line");
            print("[TEST S11B] step 3: global textdraw text changed (two lines)");
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11B] step 3: the middle text has two lines now");
        }
        case 4:
        {
            if (S11bSprite != Text:INVALID_TEXT_DRAW)
            {
                TextDrawDestroy(S11bSprite);
            }
            S11bSprite = TextDrawCreate(50.0, 300.0, "LD_SPAC:white");
            TextDrawFont(S11bSprite, 4);
            TextDrawTextSize(S11bSprite, 64.0, 64.0);
            TextDrawColor(S11bSprite, 0xFF3366FF);
            TextDrawShowForPlayer(playerid, S11bSprite);
            printf("[TEST S11B] step 4: sprite textdraw %d shown (font 4, LD_SPAC:white)", _:S11bSprite);
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11B] step 4: pink square at the bottom left (sprite LD_SPAC:white)");
        }
        case 5:
        {
            PlayerTextDrawSetString(playerid, S11bPlayer[playerid], "Press ~k~~PED_FIREWEAPON~ to fire");
            print("[TEST S11B] step 5: player textdraw text with a key token (phone shows (FIRE))");
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11B] step 5: top right text reads Press (FIRE) to fire");
        }
        case 6:
        {
            new big[901];
            for (new i = 0; i < 900; i++)
            {
                big[i] = 'a';
            }
            big[900] = 0;
            TextDrawSetString(S11bTitle, big);
            print("[TEST S11B] step 6: global textdraw text 900 chars (phone shows it empty, like SA-MP)");
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11B] step 6: the middle text is gone (900 chars = empty like SA-MP)");
        }
        case 7:
        {
            PlayerTextDrawHide(playerid, S11bPlayer[playerid]);
            TextDrawHideForPlayer(playerid, S11bTitle);
            print("[TEST S11B] step 7: player + global textdraw hidden");
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11B] step 7: only the pink square is left");
        }
        case 8:
        {
            TextDrawDestroy(S11bSprite);
            S11bSprite = Text:INVALID_TEXT_DRAW;
            TextDrawDestroy(S11bTitle);
            S11bTitle = Text:INVALID_TEXT_DRAW;
            PlayerTextDrawDestroy(playerid, S11bPlayer[playerid]);
            S11bPlayer[playerid] = PlayerText:INVALID_TEXT_DRAW;
            print("[TEST S11B] step 8: all S11b textdraws destroyed");
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11B] step 8: no textdraw left");
            delay = 1500;
        }
        default:
        {
            SetPVarInt(playerid, "s11b", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S11B] done");
            printf("[TEST S11B] done: id %d, all S11b steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS11bStep", delay, false, "i", playerid);
    return 1;
}

// ---- S11c pilih + klik TextDraw ----
// SelectTextDraw / CancelSelectTextDraw (RPC 83 server -> client: hidup + warna hover), OnPlayerClickTextDraw /
// OnPlayerClickPlayerTextDraw (RPC 83 client -> server: id, 65535 = batal = INVALID_TEXT_DRAW). Panel gelap boleh pilih
// (id kecil) di belakang LOGIN + QUIT (id besar: menang bila bertindih, R5), segi empat merah jambu = textdraw pemain,
// RIGHT penjajaran kanan (saiz teks x 640: kotak boleh pilih 560..600 macam R5). Langkah ketik tunggu klik yang betul
// (bot CI 1 s, "tdtap:x:y") atau 30 s.

#define S11C_WAIT 30000

new Text:S11cPanel = Text:INVALID_TEXT_DRAW, Text:S11cLogin = Text:INVALID_TEXT_DRAW,
    Text:S11cQuit = Text:INVALID_TEXT_DRAW, Text:S11cRight = Text:INVALID_TEXT_DRAW;
new PlayerText:S11cIcon[MAX_PLAYERS] = {PlayerText:INVALID_TEXT_DRAW, ...};

forward TestS11cStep(playerid, step);
forward TestS11cTimeout(playerid, step);

stock S11cGo(playerid, step, delay)
{
    SetPVarInt(playerid, "s11c", step);
    SetTimerEx("TestS11cStep", delay, false, "ii", playerid, step);
}

stock S11cDestroy(playerid)
{
    if (S11cPanel != Text:INVALID_TEXT_DRAW)
    {
        TextDrawDestroy(S11cPanel);
        S11cPanel = Text:INVALID_TEXT_DRAW;
    }
    if (S11cLogin != Text:INVALID_TEXT_DRAW)
    {
        TextDrawDestroy(S11cLogin);
        S11cLogin = Text:INVALID_TEXT_DRAW;
    }
    if (S11cQuit != Text:INVALID_TEXT_DRAW)
    {
        TextDrawDestroy(S11cQuit);
        S11cQuit = Text:INVALID_TEXT_DRAW;
    }
    if (S11cRight != Text:INVALID_TEXT_DRAW)
    {
        TextDrawDestroy(S11cRight);
        S11cRight = Text:INVALID_TEXT_DRAW;
    }
    if (S11cIcon[playerid] != PlayerText:INVALID_TEXT_DRAW)
    {
        PlayerTextDrawDestroy(playerid, S11cIcon[playerid]);
        S11cIcon[playerid] = PlayerText:INVALID_TEXT_DRAW;
    }
}

stock Text:S11cButton(Float:x, Float:y, const text[], font, align, Float:size_x, Float:size_y)
{
    new Text:td = TextDrawCreate(x, y, text);
    TextDrawFont(td, font);
    TextDrawLetterSize(td, 0.4, 1.6);
    TextDrawTextSize(td, size_x, size_y);
    TextDrawAlignment(td, align);
    TextDrawColor(td, 0xFFFFFFFF);
    TextDrawSetOutline(td, 1);
    TextDrawBackgroundColor(td, 0x000000FF);
    TextDrawSetProportional(td, 1);
    TextDrawUseBox(td, align == 3 ? 0 : 1);
    TextDrawBoxColor(td, 0x000000CC);
    TextDrawSetSelectable(td, 1);
    return td;
}

public TestS11cStep(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s11c") != step)
    {
        return 0;
    }
    switch (step)
    {
        case 1:
        {
            S11cDestroy(playerid);
            S11cPanel = TextDrawCreate(200.0, 180.0, "_");
            TextDrawFont(S11cPanel, 1);
            TextDrawLetterSize(S11cPanel, 0.0, 13.0);
            TextDrawTextSize(S11cPanel, 440.0, 120.0);  // kiri: x = tepi kanan, y = tinggi kotak boleh pilih
            TextDrawUseBox(S11cPanel, 1);
            TextDrawBoxColor(S11cPanel, 0x000000AA);
            TextDrawSetSelectable(S11cPanel, 1);
            S11cLogin = S11cButton(320.0, 200.0, "LOGIN", 2, 2, 20.0, 120.0);  // tengah: x = tinggi, y = lebar (SA-MP)
            S11cQuit = S11cButton(260.0, 240.0, "QUIT", 1, 1, 380.0, 16.0);
            S11cRight = S11cButton(600.0, 100.0, "RIGHT", 3, 3, 640.0, 20.0);
            new PlayerText:icon = CreatePlayerTextDraw(playerid, 500.0, 300.0, "LD_SPAC:white");
            S11cIcon[playerid] = icon;
            PlayerTextDrawFont(playerid, icon, 4);
            PlayerTextDrawTextSize(playerid, icon, 40.0, 40.0);
            PlayerTextDrawColor(playerid, icon, 0xFF3366FF);
            PlayerTextDrawSetSelectable(playerid, icon, 1);
            TextDrawShowForPlayer(playerid, S11cPanel);
            TextDrawShowForPlayer(playerid, S11cLogin);
            TextDrawShowForPlayer(playerid, S11cQuit);
            TextDrawShowForPlayer(playerid, S11cRight);
            PlayerTextDrawShow(playerid, icon);
            SelectTextDraw(playerid, 0x3EE6FFFF);
            printf("[TEST S11C] step 1: select mode on (hover 3EE6FFFF): panel %d, LOGIN %d, QUIT %d, RIGHT %d, icon player textdraw %d",
                   _:S11cPanel, _:S11cLogin, _:S11cQuit, _:S11cRight, _:icon);
            S5bSay(playerid, "[TEST S11C] step 1: select mode on: tap LOGIN (light blue under your finger)");
        }
        case 2:
        {
            S5bSay(playerid, "[TEST S11C] step 2: tap QUIT");
        }
        case 3:
        {
            S5bSay(playerid, "[TEST S11C] step 3: tap the small pink square (player textdraw)");
        }
        case 4:
        {
            S5bSay(playerid, "[TEST S11C] step 4: tap RIGHT at the top right");
        }
        case 5:
        {
            S5bSay(playerid, "[TEST S11C] step 5: tap the dark panel beside the buttons");
        }
        case 6:
        {
            S5bSay(playerid, "[TEST S11C] step 6: slide from LOGIN to QUIT, lift your finger on empty space (no click)");
            S11cGo(playerid, 7, 6000);
            return 1;
        }
        case 7:
        {
            S5bSay(playerid, "[TEST S11C] step 7: open the key panel and press ESC");
        }
        case 8:
        {
            SelectTextDraw(playerid, 0xFF3355FF);
            S5bSay(playerid, "[TEST S11C] step 8: select mode on again (red hover), the server cancels it in 3 seconds");
            S11cGo(playerid, 9, 3000);
            return 1;
        }
        case 9:
        {
            CancelSelectTextDraw(playerid);
            S5bSay(playerid, "[TEST S11C] step 9: the server cancelled select mode (ESC is gone from the key panel)");
        }
        case 10:
        {
            S5bSay(playerid, "[TEST S11C] step 10: tap LOGIN: nothing happens now (select mode is off)");
            S11cGo(playerid, 11, 4000);
            return 1;
        }
        case 11:
        {
            S11cDestroy(playerid);
            S5bSay(playerid, "[TEST S11C] step 11: all S11c textdraws removed");
            S11cGo(playerid, 12, 1500);
            return 1;
        }
        default:
        {
            SetPVarInt(playerid, "s11c", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S11C] done");
            printf("[TEST S11C] done: id %d, all S11c steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS11cTimeout", S11C_WAIT, false, "ii", playerid, step);
    return 1;
}

public TestS11cTimeout(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s11c") != step)
    {
        return 0;
    }
    printf("[TEST S11C] step %d: no tap in %d s, next step", step, S11C_WAIT / 1000);
    S11cGo(playerid, step + 1, 100);
    return 1;
}

public OnPlayerClickTextDraw(playerid, Text:clickedid)
{
    new step = GetPVarInt(playerid, "s11c");
    if (step < 1 || step > 11)
    {
        return 0;
    }
    if (clickedid == Text:INVALID_TEXT_DRAW)
    {
        // jangan CancelSelectTextDraw di sini: client balas 65535 lagi = gelung (open.mp docs)
        printf("[TEST S11C] OnPlayerClickTextDraw id %d: INVALID_TEXT_DRAW (select cancelled) at step %d", playerid, step);
        if (step == 7 || step == 9)
        {
            S5bSay(playerid, "[TEST S11C] cancel received (INVALID_TEXT_DRAW)");
            S11cGo(playerid, step + 1, 1500);
        }
        return 1;
    }
    new name[8] = "other";
    if (clickedid == S11cPanel)
    {
        name = "PANEL";
    }
    else if (clickedid == S11cLogin)
    {
        name = "LOGIN";
    }
    else if (clickedid == S11cQuit)
    {
        name = "QUIT";
    }
    else if (clickedid == S11cRight)
    {
        name = "RIGHT";
    }
    printf("[TEST S11C] OnPlayerClickTextDraw id %d: %s (textdraw %d) at step %d", playerid, name, _:clickedid, step);
    if ((step == 1 && clickedid == S11cLogin) || (step == 2 && clickedid == S11cQuit) ||
        (step == 4 && clickedid == S11cRight) || (step == 5 && clickedid == S11cPanel))
    {
        new text[64];
        format(text, sizeof text, "[TEST S11C] you tapped %s", name);
        SendClientMessage(playerid, COLOR_OK, text);
        S11cGo(playerid, step + 1, 1500);
    }
    return 1;
}

public OnPlayerClickPlayerTextDraw(playerid, PlayerText:playertextid)
{
    new step = GetPVarInt(playerid, "s11c");
    if (step < 1 || step > 11)
    {
        return 0;
    }
    printf("[TEST S11C] OnPlayerClickPlayerTextDraw id %d: %s (player textdraw %d) at step %d", playerid,
           playertextid == S11cIcon[playerid] ? ("icon") : ("other"), _:playertextid, step);
    if (step == 3 && playertextid == S11cIcon[playerid])
    {
        SendClientMessage(playerid, COLOR_OK, "[TEST S11C] you tapped the pink square");
        S11cGo(playerid, 4, 1500);
    }
    return 1;
}

// ---- S12a objek ----
// CreatePlayerObject / SetPlayerObjectPos / Rot / MovePlayerObject / StopPlayerObject / DestroyPlayerObject (RPC 44,
// 45, 46, 99, 122, 47) + satu objek global (CreateObject / MoveObject / DestroyObject). Kedudukan ikut pemain.

new S12aObj[MAX_PLAYERS][4], S12aGlobal = INVALID_OBJECT_ID, Float:S12aBase[MAX_PLAYERS][3];

forward TestS12aStep(playerid);

public OnPlayerObjectMoved(playerid, objectid)
{
    printf("[TEST S12A] OnPlayerObjectMoved: id %d, player object %d reached its target", playerid, objectid);
    return 1;
}

public OnObjectMoved(objectid)
{
    if (objectid == S16Object)
    {
        print("[TEST S16] OnObjectMoved: the crate reached its target");
        return 1;
    }
    printf("[TEST %s] OnObjectMoved: global object %d reached its target", S12bOwns(objectid) ? ("S12B") : ("S12A"), objectid);
    return 1;
}

S12aDestroy(playerid)
{
    for (new i = 0; i < 4; i++)
    {
        if (S12aObj[playerid][i] != INVALID_OBJECT_ID)
        {
            DestroyPlayerObject(playerid, S12aObj[playerid][i]);
            S12aObj[playerid][i] = INVALID_OBJECT_ID;
        }
    }
    if (S12aGlobal != INVALID_OBJECT_ID)
    {
        DestroyObject(S12aGlobal);
        S12aGlobal = INVALID_OBJECT_ID;
    }
}

public TestS12aStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s12a"), delay = 3000, text[144];
    new Float:x = S12aBase[playerid][0], Float:y = S12aBase[playerid][1], Float:z = S12aBase[playerid][2];
    new a = S12aObj[playerid][0], b = S12aObj[playerid][1];
    SetPVarInt(playerid, "s12a", step + 1);
    switch (step)
    {
        case 1:
        {
            GetPlayerPos(playerid, x, y, z);
            S12aBase[playerid][0] = x;
            S12aBase[playerid][1] = y;
            S12aBase[playerid][2] = z;
            S12aObj[playerid][0] = CreatePlayerObject(playerid, 1337, x + 4.0, y, z, 0.0, 0.0, 0.0);
            S12aObj[playerid][1] = CreatePlayerObject(playerid, 19353, x, y + 5.0, z + 1.0, 0.0, 0.0, 90.0);
            S12aObj[playerid][2] = CreatePlayerObject(playerid, 20001, x - 2.0, y + 3.0, z, 0.0, 0.0, 0.0);
            S12aObj[playerid][3] = CreatePlayerObject(playerid, 411, x + 2.0, y + 3.0, z, 0.0, 0.0, 0.0);
            format(text, sizeof text, "[TEST S12A] step 1: objects %d (bin 1337), %d (SA-MP wall 19353), %d + %d (question marks)",
                S12aObj[playerid][0], S12aObj[playerid][1], S12aObj[playerid][2], S12aObj[playerid][3]);
            S5bSay(playerid, text);
            printf("[TEST S12A] step 1 base %.1f %.1f %.1f", x, y, z);
        }
        case 2:
        {
            SetPlayerObjectPos(playerid, a, x + 4.0, y + 2.0, z);
            SetPlayerObjectRot(playerid, a, 0.0, 0.0, 45.0);
            S5bSay(playerid, "[TEST S12A] step 2: bin moved 2 m north at once, turned to 45");
        }
        case 3:
        {
            MovePlayerObject(playerid, a, x + 4.0, y + 6.0, z, 2.0);
            S5bSay(playerid, "[TEST S12A] step 3: bin slides 4 m north at 2 m/s (2 s)");
        }
        case 4:
        {
            MovePlayerObject(playerid, a, x + 4.0, y + 6.0, z + 2.0, 1.0, 0.0, 0.0, 90.0);
            S5bSay(playerid, "[TEST S12A] step 4: bin rises 2 m at 1 m/s while turning to 90");
        }
        case 5:
        {
            MovePlayerObject(playerid, a, x + 24.0, y + 6.0, z + 2.0, 2.0);
            S5bSay(playerid, "[TEST S12A] step 5: bin starts a 20 m slide east (10 s), the server stops it after 2 s");
            delay = 2000;
        }
        case 6:
        {
            StopPlayerObject(playerid, a);
            S5bSay(playerid, "[TEST S12A] step 6: bin stopped about 4 m east");
            delay = 2500;
        }
        case 7:
        {
            SetPlayerObjectRot(playerid, b, 90.0, 0.0, 0.0);
            S5bSay(playerid, "[TEST S12A] step 7: SA-MP wall lies down (rot x 90)");
            delay = 2500;
        }
        case 8:
        {
            S12aGlobal = CreateObject(1337, x - 4.0, y, z, 0.0, 0.0, 0.0);
            MoveObject(S12aGlobal, x - 4.0, y, z + 3.0, 1.5);
            format(text, sizeof text, "[TEST S12A] step 8: global object %d (bin 1337) rises 3 m in the west (2 s)", S12aGlobal);
            S5bSay(playerid, text);
        }
        case 9:
        {
            S12aDestroy(playerid);
            S5bSay(playerid, "[TEST S12A] step 9: all S12a objects destroyed");
            delay = 1500;
        }
        default:
        {
            SetPVarInt(playerid, "s12a", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S12A] done");
            printf("[TEST S12A] done: id %d, all S12a steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS12aStep", delay, false, "i", playerid);
    return 1;
}

// ---- S12b objek dilekat + surfing objek ----
// AttachObjectToVehicle / AttachObjectToObject (server cipta semula objek dengan data lekat dalam CreateObject 44),
// AttachObjectToPlayer (RPC 75), surfing objek (sync on-foot id 2000 + objek; GetPlayerSurfingObjectID).

new S12bObj[5] = {INVALID_OBJECT_ID, ...}, S12bCar = INVALID_VEHICLE_ID, S12bSurfSeen;

stock S12bOwns(objectid)
{
    for (new i = 0; i < sizeof S12bObj; i++)
    {
        if (S12bObj[i] == objectid)
        {
            return 1;
        }
    }
    return 0;
}

forward TestS12bStep(playerid);

S12bCheckSurf(playerid, step)
{
    new surf = GetPlayerSurfingObjectID(playerid);
    if (surf != INVALID_OBJECT_ID && surf == S12bObj[4] && !S12bSurfSeen)
    {
        S12bSurfSeen = 1;
        printf("[TEST S12B] surfing object %d reported by the server at step %d (GetPlayerSurfingObjectID)", surf, step);
        S5bSay(playerid, "[TEST S12B] the server sees you surfing on the moving board");
    }
}

public TestS12bStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s12b"), delay = 1000, text[144];
    new Float:x = S12aBase[playerid][0], Float:y = S12aBase[playerid][1], Float:z = S12aBase[playerid][2];
    SetPVarInt(playerid, "s12b", step + 1);
    switch (step)
    {
        case 1:
        {
            GetPlayerPos(playerid, x, y, z);
            S12aBase[playerid][0] = x;
            S12aBase[playerid][1] = y;
            S12aBase[playerid][2] = z;
            S12bCar = CreateVehicle(560, x + 8.0, y, z, 90.0, 1, 1, -1);
            S12bObj[0] = CreateObject(1337, x + 8.0, y, z + 3.0, 0.0, 0.0, 0.0);
            AttachObjectToVehicle(S12bObj[0], S12bCar, 0.0, 0.0, 1.2, 0.0, 0.0, 90.0);
            format(text, sizeof text, "[TEST S12B] step 1: bin %d on the roof of the new Sultan %d (8 m east)", S12bObj[0], S12bCar);
            S5bSay(playerid, text);
            delay = 3000;
        }
        case 2:
        {
            S12bObj[1] = CreateObject(19353, x - 6.0, y, z + 1.0, 0.0, 0.0, 0.0);
            S12bObj[2] = CreateObject(1337, x - 6.0, y, z + 3.0, 0.0, 0.0, 0.0);
            AttachObjectToObject(S12bObj[2], S12bObj[1], 0.0, 0.0, 2.0, 0.0, 0.0, 0.0, 1);
            MoveObject(S12bObj[1], x - 6.0, y + 4.0, z + 1.0, 1.0);
            format(text, sizeof text, "[TEST S12B] step 2: SA-MP wall %d in the west moves 4 m north with bin %d on top", S12bObj[1], S12bObj[2]);
            S5bSay(playerid, text);
            delay = 5000;
        }
        case 3:
        {
            S12bObj[3] = CreateObject(1337, x, y, z + 2.0, 0.0, 0.0, 0.0);
            AttachObjectToPlayer(S12bObj[3], playerid, 0.0, 0.0, 1.5, 0.0, 0.0, 0.0);
            format(text, sizeof text, "[TEST S12B] step 3: bin %d on your head (AttachObjectToPlayer)", S12bObj[3]);
            S5bSay(playerid, text);
            delay = 3000;
        }
        case 4:
        {
            S12bObj[4] = CreateObject(19353, x, y + 10.0, z - 1.0, 90.0, 0.0, 0.0);
            SetPlayerPos(playerid, x, y + 10.0, z + 0.2);
            format(text, sizeof text, "[TEST S12B] step 4: you stand on board %d, 10 m north; do not touch the stick", S12bObj[4]);
            S5bSay(playerid, text);
            delay = 2000;
        }
        case 5:
        {
            MoveObject(S12bObj[4], x + 6.0, y + 10.0, z - 1.0, 1.5);
            S5bSay(playerid, "[TEST S12B] step 5: the board moves 6 m east (4 s), you ride on it");
        }
        case 6, 7, 8, 9:
        {
            S12bCheckSurf(playerid, step);
        }
        case 10:
        {
            S12bCheckSurf(playerid, step);
            if (!S12bSurfSeen)
            {
                print("[TEST S12B] step 10: the server never saw surfing on the board");
            }
            S5bSay(playerid, "[TEST S12B] step 10: the board stopped");
            delay = 1500;
        }
        case 11:
        {
            for (new i = 0; i < sizeof S12bObj; i++)
            {
                if (S12bObj[i] != INVALID_OBJECT_ID)
                {
                    DestroyObject(S12bObj[i]);
                    S12bObj[i] = INVALID_OBJECT_ID;
                }
            }
            if (S12bCar != INVALID_VEHICLE_ID)
            {
                DestroyVehicle(S12bCar);
                S12bCar = INVALID_VEHICLE_ID;
            }
            S5bSay(playerid, "[TEST S12B] step 11: all S12b objects + the Sultan destroyed");
            delay = 1500;
        }
        default:
        {
            SetPVarInt(playerid, "s12b", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S12B] done");
            printf("[TEST S12B] done: id %d, all S12b steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS12bStep", delay, false, "i", playerid);
    return 1;
}

// ---- S12c objek pada tulang pemain ----
// SetPlayerAttachedObject / RemovePlayerAttachedObject (RPC 113, pemain sendiri + pemain dalam strim).

forward TestS12cStep(playerid);

public TestS12cStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s12c"), delay = 2000, text[144];
    SetPVarInt(playerid, "s12c", step + 1);
    switch (step)
    {
        case 1:
        {
            SetPlayerAttachedObject(playerid, 0, 18645, 2, 0.07, 0.0, 0.0, 88.0, 75.0, 0.0);
            S5bSay(playerid, "[TEST S12C] step 1: helmet 18645 on your head (slot 0, bone 2)");
        }
        case 2:
        {
            SetPlayerAttachedObject(playerid, 1, 1210, 6, 0.3, 0.1, 0.0, 0.0, -90.0, 0.0);
            S5bSay(playerid, "[TEST S12C] step 2: briefcase 1210 in your right hand (slot 1, bone 6)");
        }
        case 3:
        {
            SetPlayerAttachedObject(playerid, 2, 371, 1, 0.1, -0.15, 0.0, 0.0, 90.0, 0.0, 1.5, 1.5, 1.5);
            S5bSay(playerid, "[TEST S12C] step 3: big parachute bag 371 on your back (slot 2, bone 1, scale 1.5)");
        }
        case 4:
        {
            SetPlayerAttachedObject(playerid, 3, 18645, 14, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 0xFFFF0000, 0xFF00FF00);
            S5bSay(playerid, "[TEST S12C] step 4: helmet on your right forearm with red / green material colours (slot 3)");
        }
        case 5:
        {
            SetPlayerAttachedObject(playerid, 4, 18645, 19, 0.0, 0.0, 0.0);
            SetPlayerAttachedObject(playerid, 5, 411, 5, 0.0, 0.0, 0.0);
            S5bSay(playerid, "[TEST S12C] step 5: slot 4 bone 19 (phone ignores), slot 5 car model 411 (question mark in your left hand)");
        }
        case 6:
        {
            format(text, sizeof text, "[TEST S12C] step 6: slots used:%s%s%s%s%s%s",
                IsPlayerAttachedObjectSlotUsed(playerid, 0) ? " 0" : "", IsPlayerAttachedObjectSlotUsed(playerid, 1) ? " 1" : "",
                IsPlayerAttachedObjectSlotUsed(playerid, 2) ? " 2" : "", IsPlayerAttachedObjectSlotUsed(playerid, 3) ? " 3" : "",
                IsPlayerAttachedObjectSlotUsed(playerid, 4) ? " 4" : "", IsPlayerAttachedObjectSlotUsed(playerid, 5) ? " 5" : "");
            S5bSay(playerid, text);
        }
        case 7:
        {
            SetPlayerAttachedObject(playerid, 0, 19006, 2, 0.09, 0.03, 0.0, 90.0, 90.0, 0.0);
            S5bSay(playerid, "[TEST S12C] step 7: slot 0 replaced: glasses 19006 on your head");
        }
        case 8:
        {
            RemovePlayerAttachedObject(playerid, 1);
            S5bSay(playerid, "[TEST S12C] step 8: briefcase removed (slot 1)");
        }
        case 9:
        {
            for (new i = 0; i < 10; i++)
            {
                if (IsPlayerAttachedObjectSlotUsed(playerid, i))
                {
                    RemovePlayerAttachedObject(playerid, i);
                }
            }
            S5bSay(playerid, "[TEST S12C] step 9: all attached objects removed");
            delay = 1500;
        }
        default:
        {
            SetPVarInt(playerid, "s12c", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S12C] done");
            printf("[TEST S12C] done: id %d, all S12c steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS12cStep", delay, false, "i", playerid);
    return 1;
}

// ---- S12d bahan objek ----
// SetObjectMaterial / SetObjectMaterialText / SetPlayerObjectMaterial (RPC 84) + bahan dalam CreateObject (cipta semula).

new S12dObj[3] = {INVALID_OBJECT_ID, ...}, S12dCar = INVALID_VEHICLE_ID;

forward TestS12dStep(playerid);

public TestS12dStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s12d"), delay = 2500;
    new Float:x = S12aBase[playerid][0], Float:y = S12aBase[playerid][1], Float:z = S12aBase[playerid][2];
    SetPVarInt(playerid, "s12d", step + 1);
    switch (step)
    {
        case 1:
        {
            GetPlayerPos(playerid, x, y, z);
            S12aBase[playerid][0] = x;
            S12aBase[playerid][1] = y;
            S12aBase[playerid][2] = z;
            S12dObj[0] = CreateObject(19353, x + 3.0, y, z + 1.0, 0.0, 0.0, 90.0);
            S12dObj[1] = CreateObject(19353, x - 3.0, y, z + 1.0, 0.0, 0.0, 90.0);
            S12dObj[2] = CreatePlayerObject(playerid, 1337, x, y + 3.0, z, 0.0, 0.0, 0.0);
            S5bSay(playerid, "[TEST S12D] step 1: two SA-MP walls (east, west) and a bin (north)");
        }
        case 2:
        {
            SetObjectMaterial(S12dObj[0], 0, -1, "none", "none", 0xFFFF0000);
            S5bSay(playerid, "[TEST S12D] step 2: east wall red (colour only, texture kept)");
        }
        case 3:
        {
            SetObjectMaterial(S12dObj[1], 0, 19341, "egg_texts", "easter_egg01", 0xFFFFFFFF);
            S5bSay(playerid, "[TEST S12D] step 3: west wall with the SA-MP Easter egg texture");
        }
        case 4:
        {
            SetObjectMaterialText(S12dObj[0], "MALAYCITY", 1, OBJECT_MATERIAL_SIZE_256x128, "Arial", 28, 1, 0xFFFF8200, 0xFF000000, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
            S5bSay(playerid, "[TEST S12D] step 4: material text MALAYCITY on the red wall (index 1)");
        }
        case 5:
        {
            SetPlayerObjectMaterial(playerid, S12dObj[2], 0, -1, "none", "none", 0xFF00FF00);
            SetPlayerObjectMaterialText(playerid, S12dObj[2], "MC", 1, OBJECT_MATERIAL_SIZE_256x128, "Arial", 24, 1, 0xFFFFFFFF, 0, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
            S5bSay(playerid, "[TEST S12D] step 5: the bin turns green (player object material) + text MC (index 1)");
        }
        case 6:
        {
            S12dCar = CreateVehicle(560, x + 8.0, y + 4.0, z, 90.0, 1, 1, -1);
            AttachObjectToVehicle(S12dObj[0], S12dCar, 0.0, 0.0, 1.5, 0.0, 0.0, 0.0);
            // model 0 = telus (wiki SetObjectMaterial "Use 0 for alpha"): banyak peta guna untuk buang bahagian objek
            SetPlayerObjectMaterial(playerid, S12dObj[2], 0, 0, "none", "none", 0);
            S5bSay(playerid, "[TEST S12D] step 6: red wall attached to a new Sultan, the bin body is invisible (material model 0)");
            delay = 3000;
        }
        case 7:
        {
            DestroyObject(S12dObj[0]);
            DestroyObject(S12dObj[1]);
            DestroyPlayerObject(playerid, S12dObj[2]);
            DestroyVehicle(S12dCar);
            S12dObj[0] = S12dObj[1] = S12dObj[2] = INVALID_OBJECT_ID;
            S12dCar = INVALID_VEHICLE_ID;
            S5bSay(playerid, "[TEST S12D] step 7: all S12d objects + the Sultan destroyed");
            delay = 1500;
        }
        default:
        {
            SetPVarInt(playerid, "s12d", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S12D] done");
            printf("[TEST S12D] done: id %d, all S12d steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS12dStep", delay, false, "i", playerid);
    return 1;
}

// ---- S12e teks bahan ----
// SetObjectMaterialText (objek global: open.mp cipta semula objek dengan bahan) + SetPlayerObjectMaterialText (RPC 84).

new S12eObj[4] = {INVALID_OBJECT_ID, ...}, S12ePObj[2] = {INVALID_OBJECT_ID, ...};

forward TestS12eStep(playerid);

public TestS12eStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s12e"), delay = 2500;
    new Float:x = S12aBase[playerid][0], Float:y = S12aBase[playerid][1], Float:z = S12aBase[playerid][2];
    SetPVarInt(playerid, "s12e", step + 1);
    switch (step)
    {
        case 1:
        {
            GetPlayerPos(playerid, x, y, z);
            S12aBase[playerid][0] = x;
            S12aBase[playerid][1] = y;
            S12aBase[playerid][2] = z;
            S12eObj[0] = CreateObject(19353, x + 3.0, y, z + 1.0, 0.0, 0.0, 90.0);
            S12eObj[1] = CreateObject(19353, x - 3.0, y, z + 1.0, 0.0, 0.0, 90.0);
            S12eObj[2] = CreateObject(19353, x, y + 3.0, z + 1.0, 0.0, 0.0, 0.0);
            S12eObj[3] = CreateObject(19353, x, y - 3.0, z + 1.0, 0.0, 0.0, 0.0);
            SetObjectMaterialText(S12eObj[0], "SA-MP {FFFFFF}0.3{008500}e {FF8200}RC7", 0, OBJECT_MATERIAL_SIZE_256x128, "Arial", 28, 0, 0xFFFF8200, 0xFF000000, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
            SetObjectMaterialText(S12eObj[1], "LEFT\nsecond line", 0, OBJECT_MATERIAL_SIZE_256x128, "Arial", 24, 1, 0xFFFFFFFF, 0, OBJECT_MATERIAL_TEXT_ALIGN_LEFT);
            SetObjectMaterialText(S12eObj[2], "RIGHT\nmono", 0, OBJECT_MATERIAL_SIZE_512x128, "Courier New", 40, 0, 0xFF00FF00, 0x80000000, OBJECT_MATERIAL_TEXT_ALIGN_RIGHT);
            SetObjectMaterialText(S12eObj[3], "Times\nNew Roman", 0, OBJECT_MATERIAL_SIZE_256x256, "Times New Roman", 36, 1, 0xFFFFFFFF, 0xFF0000FF, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
            S5bSay(playerid, "[TEST S12E] step 1: four walls with text (east centre, west left, north right, south Times)");
            delay = 3000;
        }
        case 2:
        {
            SetObjectMaterialText(S12eObj[1], "g", 0, OBJECT_MATERIAL_SIZE_256x128, "Webdings", 100, 0, 0xFFFFFFFF, 0xFFFF0000, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
            S5bSay(playerid, "[TEST S12E] step 2: west wall Webdings g (symbol font not on the phone: red background only)");
        }
        case 3:
        {
            SetObjectMaterial(S12eObj[2], 0, -1, "none", "none", 0xFF00FFFF);
            S5bSay(playerid, "[TEST S12E] step 3: north wall text replaced by a normal material (light blue)");
        }
        case 4:
        {
            S12ePObj[0] = CreatePlayerObject(playerid, 19353, x + 6.0, y, z + 1.0, 0.0, 0.0, 90.0);
            S12ePObj[1] = CreatePlayerObject(playerid, 19353, x - 6.0, y, z + 1.0, 0.0, 0.0, 90.0);
            SetPlayerObjectMaterialText(playerid, S12ePObj[0], "SHARED", 0, OBJECT_MATERIAL_SIZE_256x128, "Arial", 30, 1, 0xFFFFFFFF, 0xFF8000C0, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
            SetPlayerObjectMaterialText(playerid, S12ePObj[1], "SHARED", 0, OBJECT_MATERIAL_SIZE_256x128, "Arial", 30, 1, 0xFFFFFFFF, 0xFF8000C0, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
            S5bSay(playerid, "[TEST S12E] step 4: two player object walls with the same text (one shared texture)");
            delay = 3000;
        }
        case 5:
        {
            SetObjectMaterialText(S12eObj[0], "XL", 0, OBJECT_MATERIAL_SIZE_512x512, "Arial", 200, 1, 0xFFFFFF00, 0xFF000080, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
            S5bSay(playerid, "[TEST S12E] step 5: east wall XL (512x512, font size 200)");
        }
        case 6:
        {
            SetPlayerObjectMaterialText(playerid, S12ePObj[0], "Caf\xE9; {00FF00}A\xE7;\xE3;o\t\x80;5", 0, OBJECT_MATERIAL_SIZE_256x128, "MC Unknown Font", 24, 1, 0xFFFFFFFF, 0xFF333333, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
            S5bSay(playerid, "[TEST S12E] step 6: east player wall with accents, a colour code and a tab (unknown font)");
        }
        case 7:
        {
            for (new i = 0; i < sizeof S12eObj; i++)
            {
                DestroyObject(S12eObj[i]);
                S12eObj[i] = INVALID_OBJECT_ID;
            }
            for (new i = 0; i < sizeof S12ePObj; i++)
            {
                DestroyPlayerObject(playerid, S12ePObj[i]);
                S12ePObj[i] = INVALID_OBJECT_ID;
            }
            S5bSay(playerid, "[TEST S12E] step 7: all S12e objects destroyed");
            delay = 1500;
        }
        default:
        {
            SetPVarInt(playerid, "s12e", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S12E] done");
            printf("[TEST S12E] done: id %d, all S12e steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS12eStep", delay, false, "i", playerid);
    return 1;
}

// ---- S12f RemoveBuildingForPlayer + jarak lukis + kamera tembus ----

new S12fObj = INVALID_OBJECT_ID, S12fPObj = INVALID_OBJECT_ID;

forward TestS12fStep(playerid);

public TestS12fStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s12f"), delay = 2500;
    new Float:x = S12aBase[playerid][0], Float:y = S12aBase[playerid][1], Float:z = S12aBase[playerid][2];
    SetPVarInt(playerid, "s12f", step + 1);
    switch (step)
    {
        case 1:
        {
            GetPlayerPos(playerid, x, y, z);
            S12aBase[playerid][0] = x;
            S12aBase[playerid][1] = y;
            S12aBase[playerid][2] = z;
            RemoveBuildingForPlayer(playerid, 615, 0.0, 0.0, 0.0, 200000.0);
            RemoveBuildingForPlayer(playerid, 1226, x, y, z, 300.0);
            RemoveBuildingForPlayer(playerid, 1297, x, y, z, 300.0);
            RemoveBuildingForPlayer(playerid, 1283, x, y, z, 300.0);
            RemoveBuildingForPlayer(playerid, 1315, x, y, z, 300.0);
            S5bSay(playerid, "[TEST S12F] step 1: trees 615 everywhere + lamp posts / traffic lights within 300 m removed");
            delay = 3000;
        }
        case 2:
        {
            RemoveBuildingForPlayer(playerid, 615, 0.0, 0.0, 0.0, 200000.0);
            RemoveBuildingForPlayer(playerid, 1226, x, y, z, -1.0);
            RemoveBuildingForPlayer(playerid, -1, 0.0, 0.0, -500.0, 5.0);
            S5bSay(playerid, "[TEST S12F] step 2: same removal again + bad radius (both ignored), all models under the map");
        }
        case 3:
        {
            S12fObj = CreateObject(19353, x + 4.0, y, z + 1.0, 0.0, 0.0, 90.0, 500.0);
            S12fPObj = CreatePlayerObject(playerid, 19353, x - 4.0, y, z + 1.0, 0.0, 0.0, 90.0, 50.0);
            S5bSay(playerid, "[TEST S12F] step 3: east wall draw distance 500, west wall (player object) draw distance 50");
        }
        case 4:
        {
            SetObjectNoCameraCol(S12fObj);
            SetPlayerObjectNoCameraCol(playerid, S12fPObj);
            S5bSay(playerid, "[TEST S12F] step 4: the camera passes through both walls");
            delay = 3000;
        }
        case 5:
        {
            DestroyObject(S12fObj);
            DestroyPlayerObject(playerid, S12fPObj);
            S12fObj = INVALID_OBJECT_ID;
            S12fPObj = INVALID_OBJECT_ID;
            S5bSay(playerid, "[TEST S12F] step 5: walls destroyed (removed buildings stay removed until you leave)");
            delay = 1500;
        }
        default:
        {
            SetPVarInt(playerid, "s12f", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S12F] done");
            printf("[TEST S12F] done: id %d, all S12f steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS12fStep", delay, false, "i", playerid);
    return 1;
}

// ---- S13 pilih + edit objek ----
// SelectObject (RPC 27) -> OnPlayerSelectObject, EditObject / EditPlayerObject (RPC 117) -> OnPlayerEditObject,
// EditAttachedObject (RPC 116) -> OnPlayerEditAttachedObject, CancelEdit (RPC 28). Aliran sama macam skrip peta biasa:
// pilih -> terus edit; kemas kini (EDIT_RESPONSE_UPDATE) disegerakkan supaya pemain lain nampak (contoh wiki SA-MP);
// batal = skrip pulangkan kedudukan asal (client biarkan objek di tempat akhir). "moved" = beza dari kedudukan asal.

#define S13_WAIT 90000

new S13Obj = INVALID_OBJECT_ID, S13PObj[MAX_PLAYERS] = {INVALID_OBJECT_ID, ...};
new Float:S13Old[MAX_PLAYERS][6], S13Updates[MAX_PLAYERS];

forward TestS13Step(playerid, step);
forward TestS13Timeout(playerid, step);

stock S13Go(playerid, step, delay)
{
    SetPVarInt(playerid, "s13", step);
    SetTimerEx("TestS13Step", delay, false, "ii", playerid, step);
}

stock S13Destroy(playerid)
{
    if (S13Obj != INVALID_OBJECT_ID)
    {
        DestroyObject(S13Obj);
        S13Obj = INVALID_OBJECT_ID;
    }
    if (S13PObj[playerid] != INVALID_OBJECT_ID)
    {
        DestroyPlayerObject(playerid, S13PObj[playerid]);
        S13PObj[playerid] = INVALID_OBJECT_ID;
    }
    RemovePlayerAttachedObject(playerid, 0);
}

public TestS13Step(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s13") != step)
    {
        return 0;
    }
    switch (step)
    {
        case 1:
        {
            new Float:x, Float:y, Float:z;
            S13Destroy(playerid);
            GetPlayerPos(playerid, x, y, z);
            S13Obj = CreateObject(1337, x + 1.0, y + 4.0, z - 0.3, 0.0, 0.0, 30.0);
            S13PObj[playerid] = CreatePlayerObject(playerid, 19353, x - 3.0, y + 5.0, z + 0.75, 0.0, 0.0, 90.0);
            SelectObject(playerid);
            printf("[TEST S13] step 1: objects %d (bin 1337, global) + %d (wall 19353, player object), select mode on",
                   S13Obj, S13PObj[playerid]);
            S5bSay(playerid, "[TEST S13] step 1: select mode on: tap the wheelie bin north of you");
        }
        case 2:
        {
            GetObjectPos(S13Obj, S13Old[playerid][0], S13Old[playerid][1], S13Old[playerid][2]);
            GetObjectRot(S13Obj, S13Old[playerid][3], S13Old[playerid][4], S13Old[playerid][5]);
            S13Updates[playerid] = 0;
            EditObject(playerid, S13Obj);
            S5bSay(playerid, "[TEST S13] step 2: drag the X / Y / Z boxes, press ROTATE and drag again, then SAVE");
        }
        case 3:
        {
            SelectObject(playerid);
            S5bSay(playerid, "[TEST S13] step 3: select mode on again: tap the wall in the north west (player object)");
        }
        case 4:
        {
            GetPlayerObjectPos(playerid, S13PObj[playerid], S13Old[playerid][0], S13Old[playerid][1], S13Old[playerid][2]);
            GetPlayerObjectRot(playerid, S13PObj[playerid], S13Old[playerid][3], S13Old[playerid][4], S13Old[playerid][5]);
            S13Updates[playerid] = 0;
            EditPlayerObject(playerid, S13PObj[playerid]);
            S5bSay(playerid, "[TEST S13] step 4: move the wall, then CANCEL (the server puts it back)");
        }
        case 5:
        {
            SetPlayerAttachedObject(playerid, 0, 18645, 2, 0.07, 0.0, 0.0, 88.0, 75.0, 0.0);
            EditAttachedObject(playerid, 0);
            S5bSay(playerid, "[TEST S13] step 5: the helmet on your head: press SCALE and drag, then SAVE");
        }
        case 6:
        {
            SelectObject(playerid);
            S5bSay(playerid, "[TEST S13] step 6: select mode on, the server closes it in 3 seconds");
            S13Go(playerid, 7, 3000);
            return 1;
        }
        case 7:
        {
            CancelEdit(playerid);
            S5bSay(playerid, "[TEST S13] step 7: the server closed select mode (ESC is gone from the key panel)");
            S13Go(playerid, 8, 1500);
            return 1;
        }
        case 8:
        {
            SelectObject(playerid);
            S5bSay(playerid, "[TEST S13] step 8: tap the sky (nothing happens), then open the key panel and press ESC");
            S13Go(playerid, 9, 8000);  // ESC tiada RPC dalam SA-MP: server tak tahu
            return 1;
        }
        case 9:
        {
            EditObject(playerid, S13Obj);
            S5bSay(playerid, "[TEST S13] step 9: the bin is in the editor again, the server destroys it in 3 seconds");
            S13Go(playerid, 10, 3000);
            return 1;
        }
        case 10:
        {
            DestroyObject(S13Obj);
            S13Obj = INVALID_OBJECT_ID;
            S5bSay(playerid, "[TEST S13] step 10: the bin is destroyed, the editor closes by itself");
            S13Go(playerid, 11, 2000);
            return 1;
        }
        default:
        {
            S13Destroy(playerid);
            SetPVarInt(playerid, "s13", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S13] done");
            printf("[TEST S13] done: id %d, all S13 steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS13Timeout", S13_WAIT, false, "ii", playerid, step);
    return 1;
}

public TestS13Timeout(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s13") != step)
    {
        return 0;
    }
    printf("[TEST S13] step %d: no answer in %d s, next step", step, S13_WAIT / 1000);
    // pilih tak dijawab = langkau edit objek tu juga; editor / mod pilih yang masih dibuka ditutup
    CancelEdit(playerid);
    S13Go(playerid, step == 1 || step == 3 ? step + 2 : step + 1, 500);
    return 1;
}

public OnPlayerSelectObject(playerid, type, objectid, modelid, Float:fX, Float:fY, Float:fZ)
{
    new step = GetPVarInt(playerid, "s13");
    if (step < 1 || step > 11)
    {
        return 0;
    }
    printf("[TEST S13] OnPlayerSelectObject id %d: %s object %d, model %d at %.2f, %.2f, %.2f, step %d", playerid,
           type == SELECT_OBJECT_PLAYER_OBJECT ? ("player") : ("global"), objectid, modelid, fX, fY, fZ, step);
    if ((step == 1 && type == SELECT_OBJECT_GLOBAL_OBJECT && objectid == S13Obj) ||
        (step == 3 && type == SELECT_OBJECT_PLAYER_OBJECT && objectid == S13PObj[playerid]))
    {
        S13Go(playerid, step + 1, 500);
    }
    return 1;
}

public OnPlayerEditObject(playerid, playerobject, objectid, response, Float:fX, Float:fY, Float:fZ, Float:fRotX,
                          Float:fRotY, Float:fRotZ)
{
    new step = GetPVarInt(playerid, "s13");
    if (step < 1 || step > 11)
    {
        return 0;
    }
    if (response == EDIT_RESPONSE_UPDATE)
    {
        S13Updates[playerid]++;
    }
    else
    {
        printf("[TEST S13] OnPlayerEditObject id %d: %s object %d %s after %d updates, moved %.2f, %.2f, %.2f, rot %.1f, %.1f, %.1f, step %d",
               playerid, playerobject ? ("player") : ("global"), objectid,
               response == EDIT_RESPONSE_FINAL ? ("SAVED") : ("CANCELLED"), S13Updates[playerid],
               fX - S13Old[playerid][0], fY - S13Old[playerid][1], fZ - S13Old[playerid][2], fRotX, fRotY, fRotZ, step);
    }
    if (response == EDIT_RESPONSE_CANCEL)
    {
        fX = S13Old[playerid][0];
        fY = S13Old[playerid][1];
        fZ = S13Old[playerid][2];
        fRotX = S13Old[playerid][3];
        fRotY = S13Old[playerid][4];
        fRotZ = S13Old[playerid][5];
    }
    if (playerobject)
    {
        SetPlayerObjectPos(playerid, objectid, fX, fY, fZ);
        SetPlayerObjectRot(playerid, objectid, fRotX, fRotY, fRotZ);
    }
    else
    {
        SetObjectPos(objectid, fX, fY, fZ);
        SetObjectRot(objectid, fRotX, fRotY, fRotZ);
    }
    if (response != EDIT_RESPONSE_UPDATE && (step == 2 || step == 4))
    {
        S13Go(playerid, step + 1, 1500);
    }
    return 1;
}

public OnPlayerEditAttachedObject(playerid, response, index, modelid, boneid, Float:fOffsetX, Float:fOffsetY,
                                  Float:fOffsetZ, Float:fRotX, Float:fRotY, Float:fRotZ, Float:fScaleX, Float:fScaleY,
                                  Float:fScaleZ)
{
    new step = GetPVarInt(playerid, "s13");
    if (step < 1 || step > 11)
    {
        return 0;
    }
    printf("[TEST S13] OnPlayerEditAttachedObject id %d: slot %d %s, model %d, bone %d, offset %.2f, %.2f, %.2f, rot %.1f, %.1f, %.1f, scale %.2f, %.2f, %.2f, step %d",
           playerid, index, response ? ("SAVED") : ("CANCELLED"), modelid, boneid, fOffsetX, fOffsetY, fOffsetZ, fRotX,
           fRotY, fRotZ, fScaleX, fScaleY, fScaleZ, step);
    if (response)
    {
        SetPlayerAttachedObject(playerid, index, modelid, boneid, fOffsetX, fOffsetY, fOffsetZ, fRotX, fRotY, fRotZ,
                                fScaleX, fScaleY, fScaleZ);
    }
    else
    {
        SetPlayerAttachedObject(playerid, 0, 18645, 2, 0.07, 0.0, 0.0, 88.0, 75.0, 0.0);
    }
    if (step == 5)
    {
        S13Go(playerid, 6, 2000);
    }
    return 1;
}

// ---- S14 pickup + checkpoint + peta ----
// CreatePickup / DestroyPickup (RPC 95 / 63) -> OnPlayerPickUpPickup (131), SetPlayerCheckpoint + SetPlayerRaceCheckpoint
// (107 / 37 / 38 / 39), SetPlayerMapIcon / RemovePlayerMapIcon (56 / 144), OnPlayerClickMap (119). Skrip pindahkan pemain
// ke atas pickup dan ke dalam checkpoint, jadi urutan jalan sendiri; langkah 24 sahaja tunggu pemain tekan peta.

#define S14_WAIT 60000

#define S14_HOUSE 0  // jenis 1: kekal, dilapor lagi setiap ~2 s selagi berdiri di atasnya (macam SA-MP PC)
#define S14_HEART 1  // jenis 2: GTA beri nyawa penuh, hilang 30 s
#define S14_GUN 2    // jenis 2: GTA beri Desert Eagle
#define S14_BAG 3    // jenis 3: sekali sahaja
#define S14_MARK 4   // model 20001 tiada = tanda soal 18631
#define S14_ARROW 5  // jenis 14: kenderaan sahaja

new S14Pick[6] = {-1, ...}, S14Taken[6], S14Car = INVALID_VEHICLE_ID;
new Float:S14Base[MAX_PLAYERS][3], Float:S14Click[MAX_PLAYERS][3];

forward TestS14Step(playerid, step);
forward TestS14Timeout(playerid, step);

stock S14Go(playerid, step, delay)
{
    SetPVarInt(playerid, "s14", step);
    SetTimerEx("TestS14Step", delay, false, "ii", playerid, step);
}

stock S14Destroy(playerid)
{
    for (new i = 0; i < sizeof S14Pick; i++)
    {
        if (S14Pick[i] != -1)
        {
            DestroyPickup(S14Pick[i]);
            S14Pick[i] = -1;
        }
    }
    if (S14Car != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(S14Car);
        S14Car = INVALID_VEHICLE_ID;
    }
    DisablePlayerCheckpoint(playerid);
    DisablePlayerRaceCheckpoint(playerid);
    for (new i = 0; i < 5; i++)
    {
        RemovePlayerMapIcon(playerid, i);
    }
    RemovePlayerMapIcon(playerid, 99);
}

public TestS14Step(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s14") != step)
    {
        return 0;
    }
    new delay = 1500, text[144];
    new Float:x = S14Base[playerid][0], Float:y = S14Base[playerid][1], Float:z = S14Base[playerid][2];
    switch (step)
    {
        case 1:
        {
            S14Destroy(playerid);
            for (new i = 0; i < sizeof S14Taken; i++)
            {
                S14Taken[i] = 0;
            }
            GetPlayerPos(playerid, x, y, z);
            S14Base[playerid][0] = x;
            S14Base[playerid][1] = y;
            S14Base[playerid][2] = z;
            ResetPlayerWeapons(playerid);
            SetPlayerHealth(playerid, 40.0);
            S14Pick[S14_HOUSE] = CreatePickup(1273, 1, x + 4.0, y + 4.0, z, -1);
            S14Pick[S14_HEART] = CreatePickup(1240, 2, x, y + 5.0, z, -1);
            S14Pick[S14_GUN] = CreatePickup(348, 2, x - 4.0, y + 4.0, z, -1);
            S14Pick[S14_BAG] = CreatePickup(1550, 3, x - 7.0, y + 2.0, z, -1);
            S14Pick[S14_MARK] = CreatePickup(20001, 1, x + 7.0, y + 2.0, z, -1);
            S14Pick[S14_ARROW] = CreatePickup(1318, 14, x + 11.0, y + 14.0, z, -1);
            S14Car = CreateVehicle(560, x + 11.0, y + 6.0, z, 0.0, 1, 1, -1);
            S5bSay(playerid, "[TEST S14] step 1: pickups north of you: house, heart, gun, money bag, question mark, arrow. Health 40");
            delay = 4000;
        }
        case 2:
        {
            SetPlayerPos(playerid, x + 4.0, y + 4.0, z);
            S5bSay(playerid, "[TEST S14] step 2: on the house for 5 seconds (reported again every 2 seconds, like SA-MP)");
            delay = 5000;
        }
        case 3:
        {
            SetPlayerPos(playerid, x, y + 5.0, z);
            S5bSay(playerid, "[TEST S14] step 3: on the heart: full health, the heart is gone for 30 seconds");
            delay = 2000;
        }
        case 4:
        {
            new Float:health;
            GetPlayerHealth(playerid, health);
            printf("[TEST S14] health %.0f after the heart", health);
            SetPlayerPos(playerid, x - 4.0, y + 4.0, z);
            S5bSay(playerid, "[TEST S14] step 4: on the gun: you get a Desert Eagle");
            delay = 3000;
        }
        case 5:
        {
            new weapon, ammo;
            GetPlayerWeaponData(playerid, 2, weapon, ammo);
            printf("[TEST S14] weapon %d with %d bullets after the gun", weapon, ammo);
            SetPlayerPos(playerid, x - 7.0, y + 2.0, z);
            S5bSay(playerid, "[TEST S14] step 5: on the money bag: it disappears for good");
        }
        case 6:
        {
            SetPlayerPos(playerid, x, y, z);
            delay = 2500;
        }
        case 7:
        {
            SetPlayerPos(playerid, x - 7.0, y + 2.0, z);
            S5bSay(playerid, "[TEST S14] step 7: back where the money bag was: nothing happens");
        }
        case 8:
        {
            SetPlayerPos(playerid, x + 7.0, y + 2.0, z);
            S5bSay(playerid, "[TEST S14] step 8: on the question mark (a pickup model that does not exist)");
        }
        case 9:
        {
            PutPlayerInVehicle(playerid, S14Car, 0);
            S5bSay(playerid, "[TEST S14] step 9: in the Sultan: the arrow ahead can only be taken by a vehicle");
        }
        case 10:
        {
            SetVehiclePos(S14Car, x + 11.0, y + 14.0, z);
            S5bSay(playerid, "[TEST S14] step 10: the Sultan is on the arrow: it disappears");
            delay = 2500;
        }
        case 11:
        {
            format(text, sizeof text, "[TEST S14] pickups taken: house %d, heart %d, gun %d, money bag %d, question mark %d, arrow %d",
                   S14Taken[S14_HOUSE], S14Taken[S14_HEART], S14Taken[S14_GUN], S14Taken[S14_BAG], S14Taken[S14_MARK],
                   S14Taken[S14_ARROW]);
            S5bSay(playerid, text);
            SetPlayerPos(playerid, x, y, z);
            DestroyVehicle(S14Car);
            S14Car = INVALID_VEHICLE_ID;
            DestroyPickup(S14Pick[S14_HOUSE]);
            S14Pick[S14_HOUSE] = -1;
        }
        case 12:
        {
            SetPlayerPos(playerid, x + 4.0, y + 4.0, z);
            S5bSay(playerid, "[TEST S14] step 12: the house pickup is destroyed: nothing happens here");
        }
        case 13:
        {
            SetPlayerPos(playerid, x, y, z);
            SetPlayerCheckpoint(playerid, x, y + 12.0, z, 3.0);
            S5bSay(playerid, "[TEST S14] step 13: checkpoint: red cylinder 12 m north, red square on the radar");
            delay = 3000;
        }
        case 14:
        {
            SetPlayerPos(playerid, x, y + 12.0, z);
            delay = 2000;
        }
        case 15:
        {
            SetPlayerPos(playerid, x, y, z);
            delay = 2000;
        }
        case 16:
        {
            SetPlayerCheckpoint(playerid, x + 5.0, y + 8.0, z, 1.5);
            S5bSay(playerid, "[TEST S14] step 16: a smaller checkpoint in the north east replaces it");
            delay = 2000;
        }
        case 17:
        {
            DisablePlayerCheckpoint(playerid);
            S5bSay(playerid, "[TEST S14] step 17: checkpoint off");
        }
        case 18:
        {
            SetPlayerRaceCheckpoint(playerid, 0, x, y + 12.0, z, x + 12.0, y + 12.0, z, 4.0);
            S5bSay(playerid, "[TEST S14] step 18: race checkpoint 12 m north, its arrow points east");
            delay = 3000;
        }
        case 19:
        {
            SetPlayerPos(playerid, x, y + 12.0, z);
            S5bSay(playerid, "[TEST S14] step 19: in the race checkpoint: the finish flag appears 12 m east");
            delay = 3000;
        }
        case 20:
        {
            DisablePlayerRaceCheckpoint(playerid);
            SetPlayerRaceCheckpoint(playerid, 3, x, y + 24.0, z + 5.0, x, y + 40.0, z + 10.0, 5.0);
            S5bSay(playerid, "[TEST S14] step 20: air race ring 5 m up in the north");
            delay = 3000;
        }
        case 21:
        {
            DisablePlayerRaceCheckpoint(playerid);
            SetPlayerPos(playerid, x, y, z);
            S5bSay(playerid, "[TEST S14] step 21: race checkpoint off");
        }
        case 22:
        {
            SetPlayerMapIcon(playerid, 0, x + 300.0, y, z, 0, 0xFF3355FF, MAPICON_GLOBAL);
            SetPlayerMapIcon(playerid, 1, x + 40.0, y + 40.0, z, 31, 0, MAPICON_LOCAL);
            SetPlayerMapIcon(playerid, 2, x - 10.0, y + 10.0, z, 52, 0, MAPICON_LOCAL_CHECKPOINT);
            SetPlayerMapIcon(playerid, 3, x - 300.0, y + 300.0, z, 22, 0, MAPICON_GLOBAL);
            SetPlayerMapIcon(playerid, 4, x, y - 40.0, z, 56, 0, MAPICON_LOCAL);
            SetPlayerMapIcon(playerid, 99, x - 40.0, y - 40.0, z, 63, 0, MAPICON_LOCAL);
            S5bSay(playerid, "[TEST S14] step 22: radar: pink square east, hospital north west, house, 2 x money, spray can; 1 red cylinder");
            delay = 4000;
        }
        case 23:
        {
            SetPlayerMapIcon(playerid, 1, x + 40.0, y + 40.0, z, 30, 0, MAPICON_LOCAL);
            RemovePlayerMapIcon(playerid, 0);
            S5bSay(playerid, "[TEST S14] step 23: the house icon is a police badge now, the pink square is gone");
            delay = 3000;
        }
        case 24:
        {
            S5bSay(playerid, "[TEST S14] step 24: open the pause menu, open the map and tap a place: the red marker appears");
            SetTimerEx("TestS14Timeout", S14_WAIT, false, "ii", playerid, step);
            return 1;
        }
        case 25:
        {
            SetPlayerPosFindZ(playerid, S14Click[playerid][0], S14Click[playerid][1], S14Click[playerid][2]);
            S5bSay(playerid, "[TEST S14] step 25: you are at the place you tapped on the map");
            delay = 4000;
        }
        default:
        {
            S14Destroy(playerid);
            SetPlayerPos(playerid, x, y, z);
            SetPVarInt(playerid, "s14", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S14] done");
            printf("[TEST S14] done: id %d, all S14 steps sent by the server", playerid);
            return 1;
        }
    }
    S14Go(playerid, step + 1, delay);
    return 1;
}

public TestS14Timeout(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s14") != step)
    {
        return 0;
    }
    printf("[TEST S14] step %d: no answer in %d s, next step", step, S14_WAIT / 1000);
    S14Go(playerid, step + 2, 500);
    return 1;
}

public OnPlayerPickUpPickup(playerid, pickupid)
{
    static const names[][] = {"house", "heart", "gun", "money bag", "question mark", "arrow"};
    new step = GetPVarInt(playerid, "s14");
    for (new i = 0; i < sizeof S14Pick; i++)
    {
        if (S14Pick[i] == pickupid && step > 0)
        {
            S14Taken[i]++;
            printf("[TEST S14] OnPlayerPickUpPickup id %d: %s (pickup %d), time %d, step %d", playerid, names[i], pickupid,
                   S14Taken[i], step - 1);
            return 1;
        }
    }
    printf("[TEST S14] pickup %d taken by player %d, not counted", pickupid, playerid);
    return 1;
}

public OnPlayerEnterCheckpoint(playerid)
{
    printf("[TEST S14] OnPlayerEnterCheckpoint id %d, step %d", playerid, GetPVarInt(playerid, "s14") - 1);
    SendClientMessage(playerid, COLOR_TEST, "[TEST S14] the server sees you in the checkpoint");
    return 1;
}

public OnPlayerLeaveCheckpoint(playerid)
{
    printf("[TEST S14] OnPlayerLeaveCheckpoint id %d, step %d", playerid, GetPVarInt(playerid, "s14") - 1);
    return 1;
}

public OnPlayerEnterRaceCheckpoint(playerid)
{
    printf("[TEST S14] OnPlayerEnterRaceCheckpoint id %d, step %d", playerid, GetPVarInt(playerid, "s14") - 1);
    if (GetPVarInt(playerid, "s14") == 20)
    {
        // garisan tamat (jenis 1), macam skrip lumba biasa: checkpoint seterusnya dipasang dalam callback ni
        SetPlayerRaceCheckpoint(playerid, 1, S14Base[playerid][0] + 12.0, S14Base[playerid][1] + 12.0,
                                S14Base[playerid][2], 0.0, 0.0, 0.0, 4.0);
    }
    return 1;
}

public OnPlayerClickMap(playerid, Float:fX, Float:fY, Float:fZ)
{
    printf("[TEST S14] OnPlayerClickMap id %d: %.2f, %.2f, %.2f", playerid, fX, fY, fZ);
    if (GetPVarInt(playerid, "s14") == 24)
    {
        S14Click[playerid][0] = fX;
        S14Click[playerid][1] = fY;
        S14Click[playerid][2] = fZ;
        SendClientMessage(playerid, COLOR_TEST, "[TEST S14] close the menu: in 5 seconds you are moved to that place");
        S14Go(playerid, 25, 5000);
    }
    return 1;
}

// ---- S15 zon geng + label 3D + sempadan dunia ----
// GangZoneShowForPlayer / Flash / StopFlash / Hide (RPC 108, 121, 85, 120), Create3DTextLabel + label pemain + lekatan
// (36), Delete (58), SetPlayerWorldBounds (17). Urutan jalan sendiri; pada langkah 13 + 15 pemain boleh cuba keluar sendiri.

#define S15_RED 0xFF335580
#define S15_GREEN 0x33FF6680
#define S15_BLUE 0x33CCFF80

new S15Zone[3] = {-1, ...}, S15Car = INVALID_VEHICLE_ID, S15Wall = INVALID_OBJECT_ID;
new Text3D:S15Label[9] = {Text3D:INVALID_3DTEXT_ID, ...}, PlayerText3D:S15Mine[MAX_PLAYERS] = {PlayerText3D:INVALID_3DTEXT_ID, ...};
new Float:S15Base[MAX_PLAYERS][3];

forward TestS15Step(playerid, step);

stock S15Go(playerid, step, delay)
{
    SetPVarInt(playerid, "s15", step);
    SetTimerEx("TestS15Step", delay, false, "ii", playerid, step);
}

stock S15DestroyZones()
{
    for (new i = 0; i < sizeof S15Zone; i++)
    {
        if (S15Zone[i] != -1)
        {
            GangZoneDestroy(S15Zone[i]);
            S15Zone[i] = -1;
        }
    }
}

stock S15DestroyLabels(playerid)
{
    for (new i = 0; i < sizeof S15Label; i++)
    {
        if (S15Label[i] != Text3D:INVALID_3DTEXT_ID)
        {
            Delete3DTextLabel(S15Label[i]);
            S15Label[i] = Text3D:INVALID_3DTEXT_ID;
        }
    }
    if (S15Mine[playerid] != PlayerText3D:INVALID_3DTEXT_ID)
    {
        DeletePlayer3DTextLabel(playerid, S15Mine[playerid]);
        S15Mine[playerid] = PlayerText3D:INVALID_3DTEXT_ID;
    }
    if (S15Wall != INVALID_OBJECT_ID)
    {
        DestroyObject(S15Wall);
        S15Wall = INVALID_OBJECT_ID;
    }
}

stock S15Destroy(playerid)
{
    S15DestroyZones();
    S15DestroyLabels(playerid);
    if (S15Car != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(S15Car);
        S15Car = INVALID_VEHICLE_ID;
    }
    SetPlayerWorldBounds(playerid, 20000.0, -20000.0, 20000.0, -20000.0);
}

public TestS15Step(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s15") != step)
    {
        return 0;
    }
    new delay = 3000;
    new Float:x = S15Base[playerid][0], Float:y = S15Base[playerid][1], Float:z = S15Base[playerid][2];
    switch (step)
    {
        case 1:
        {
            S15Destroy(playerid);
            GetPlayerPos(playerid, x, y, z);
            S15Base[playerid][0] = x;
            S15Base[playerid][1] = y;
            S15Base[playerid][2] = z;
            S15Zone[0] = GangZoneCreate(x - 100.0, y - 100.0, x + 100.0, y + 100.0);
            S15Zone[1] = GangZoneCreate(x - 400.0, y - 100.0, x - 150.0, y + 100.0);
            S15Zone[2] = GangZoneCreate(x + 110.0, y + 110.0, x + 170.0, y + 170.0);
            GangZoneShowForPlayer(playerid, S15Zone[0], S15_GREEN);
            GangZoneShowForPlayer(playerid, S15Zone[1], S15_BLUE);
            GangZoneShowForPlayer(playerid, S15Zone[2], S15_RED);
            S5bSay(playerid, "[TEST S15] step 1: radar + map: green square around you, light blue in the west, red in the north east");
            delay = 6000;
        }
        case 2:
        {
            GangZoneFlashForPlayer(playerid, S15Zone[0], S15_RED);
            S5bSay(playerid, "[TEST S15] step 2: the green square flashes red, twice a second");
            delay = 4000;
        }
        case 3:
        {
            GangZoneStopFlashForPlayer(playerid, S15Zone[0]);
            GangZoneHideForPlayer(playerid, S15Zone[1]);
            GangZoneShowForPlayer(playerid, S15Zone[2], 0xFFFFFFAA);
            S5bSay(playerid, "[TEST S15] step 3: the green square stops flashing, the blue one is gone, the red one is white");
        }
        case 4:
        {
            S15DestroyZones();
            S5bSay(playerid, "[TEST S15] step 4: no more squares");
            delay = 1500;
        }
        case 5:
        {
            S15Label[0] = Create3DTextLabel("{33CCFF}MALAYCITY\n{FFFFFF}3D text label\n{33FF66}three lines", 0xFFFFFFFF, x, y + 6.0,
                                            z + 1.0, 40.0, 0, 0);
            S15Label[1] = Create3DTextLabel("Press ~k~~CONVERSATION_YES~ here", 0xFFFFFFFF, x - 4.0, y + 7.0, z + 0.5, 40.0, 0, 0);
            S15Label[2] = Create3DTextLabel("half transparent\nno outline", 0xFFFFFF80, x + 4.0, y + 7.0, z + 0.5, 40.0, 0, 0);
            S15Label[3] = Create3DTextLabel("only within 5 m", 0xFF3355FF, x, y + 14.0, z + 1.0, 5.0, 0, 0);
            S5bSay(playerid, "[TEST S15] step 5: 3D labels in the north: three coloured lines, a button name (left), half transparent (right)");
            delay = 6000;
        }
        case 6:
        {
            Update3DTextLabelText(S15Label[0], 0xFF3355FF, "updated text: red\n{FFFFFF}then white");
            S5bSay(playerid, "[TEST S15] step 6: the label in the middle has a new text");
        }
        case 7:
        {
            S15Wall = CreateObject(19353, x, y + 4.0, z + 0.8, 0.0, 0.0, 90.0);
            S15Label[4] = Create3DTextLabel("behind the wall", 0x33CCFFFF, x, y + 9.0, z + 0.5, 40.0, 0, 1);
            S15Label[5] = Create3DTextLabel("seen through the wall", 0x33FF66FF, x, y + 9.0, z + 1.2, 40.0, 0, 0);
            S5bSay(playerid, "[TEST S15] step 7: a wall in the north: 'behind the wall' is hidden, 'seen through the wall' is not");
            delay = 5000;
        }
        case 8:
        {
            DestroyObject(S15Wall);
            S15Wall = INVALID_OBJECT_ID;
            S5bSay(playerid, "[TEST S15] step 8: the wall is gone: both labels");
        }
        case 9:
        {
            S15Car = CreateVehicle(560, x + 6.0, y + 9.0, z, 90.0, 1, 1, -1);
            S15Label[6] = Create3DTextLabel("label on the Sultan", 0x33CCFFFF, 0.0, 0.0, 0.0, 40.0, 0, 0);
            Attach3DTextLabelToVehicle(S15Label[6], S15Car, 0.0, 0.0, 1.2);
            S15Label[7] = Create3DTextLabel("label on you", 0xFF3355FF, 0.0, 0.0, 0.0, 40.0, 0, 0);
            Attach3DTextLabelToPlayer(S15Label[7], playerid, 0.0, 0.0, 0.5);
            S15Mine[playerid] = CreatePlayer3DTextLabel(playerid, "player label", 0x33FF66FF, x - 6.0, y + 9.0, z + 1.0, 40.0);
            if (WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId))
            {
                if (!IsPlayerNPC(WalkerId))  // bot ujian: di utara, dalam pandangan kamera (sebelum ni di belakang kamera)
                {
                    SetPlayerVirtualWorld(WalkerId, 0);
                    SetPlayerInterior(WalkerId, 0);
                    SetPlayerPos(WalkerId, x - 2.0, y + 11.0, z);
                }
                S15Label[8] = Create3DTextLabel("label on MC_Walker", 0xFFFFFFFF, 0.0, 0.0, 0.0, 40.0, 0, 0);
                Attach3DTextLabelToPlayer(S15Label[8], WalkerId, 0.0, 0.0, 0.5);
            }
            S5bSay(playerid, "[TEST S15] step 9: labels on the Sultan (right), on MC_Walker, one only for you (left); the one on you is not seen");
            delay = 5000;
        }
        case 10:
        {
            SetVehiclePos(S15Car, x + 2.0, y + 11.0, z);
            if (WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId) && !IsPlayerNPC(WalkerId))
            {
                SetPlayerPos(WalkerId, x - 2.0, y - 12.0, z);  // di selatan: bot itu pula nampak label pada awak
            }
            S5bSay(playerid, "[TEST S15] step 10: the Sultan moved, its label too");
        }
        case 11:
        {
            S15DestroyLabels(playerid);
            S5bSay(playerid, "[TEST S15] step 11: no more labels");
            delay = 2000;
        }
        case 12:
        {
            SetPlayerPos(playerid, x, y, z);
            SetPlayerWorldBounds(playerid, x + 4.0, x - 4.0, y + 4.0, y - 4.0);
            S5bSay(playerid, "[TEST S15] step 12: world bounds 4 m around you: try to run out, you jump back in");
            delay = 8000;
        }
        case 13:
        {
            SetPlayerPos(playerid, x + 7.0, y, z);
            S5bSay(playerid, "[TEST S15] step 13: 3 m outside: thrown back to the west with a message");
            delay = 4000;
        }
        case 14:
        {
            GetPlayerPos(playerid, x, y, z);
            x -= S15Base[playerid][0];
            printf("[TEST S15] player %.1f m east of the start, inside the bounds: %s", x, x < 4.3 ? "yes" : "NO");
            x = S15Base[playerid][0];
            y = S15Base[playerid][1];
            z = S15Base[playerid][2];
            SetVehiclePos(S15Car, x, y + 3.0, z);
            SetVehicleZAngle(S15Car, 270.0);
            SetPlayerWorldBounds(playerid, x + 10.0, x - 10.0, y + 30.0, y - 30.0);
            PutPlayerInVehicle(playerid, S15Car, 0);
            delay = 1000;
        }
        case 15:
        {
            S5bSay(playerid, "[TEST S15] step 15: in the Sultan: drive east, the car is pushed back after 10 m");
            delay = 8000;
        }
        case 16:
        {
            GetVehiclePos(S15Car, x, y, z);
            x -= S15Base[playerid][0];
            printf("[TEST S15] Sultan %.1f m east of the start, inside the bounds: %s", x, x < 11.0 ? "yes" : "NO");
            x = S15Base[playerid][0];
            y = S15Base[playerid][1];
            z = S15Base[playerid][2];
            SetPlayerWorldBounds(playerid, 20000.0, -20000.0, 20000.0, -20000.0);
            SetPlayerPos(playerid, x + 15.0, y, z);
            S5bSay(playerid, "[TEST S15] step 16: no bounds: you stay 15 m in the east");
        }
        case 17:
        {
            GetPlayerPos(playerid, x, y, z);
            printf("[TEST S15] player %.1f m east of the start without bounds", x - S15Base[playerid][0]);
            delay = 500;
        }
        default:
        {
            S15Destroy(playerid);
            SetPlayerPos(playerid, x, y, z);
            SetPVarInt(playerid, "s15", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S15] done");
            printf("[TEST S15] done: id %d, all S15 steps sent by the server", playerid);
            return 1;
        }
    }
    S15Go(playerid, step + 1, delay);
    return 1;
}

// ---- S16 kamera + spectate ----
// InterpolateCameraPos / LookAt (RPC 82), AttachCameraToObject + AttachCameraToPlayerObject (81), EnablePlayerCameraTarget
// (170 / 168), TogglePlayerSpectating (124), PlayerSpectatePlayer (126), PlayerSpectateVehicle (127), sync 212.

new S16Fly[MAX_PLAYERS] = {INVALID_OBJECT_ID, ...}, S16Timer[MAX_PLAYERS];
new Float:S16Base[MAX_PLAYERS][3];

forward TestS16Step(playerid, step);
forward S16FlyTick(playerid);

stock S16Go(playerid, step, delay)
{
    SetPVarInt(playerid, "s16", step);
    SetTimerEx("TestS16Step", delay, false, "ii", playerid, step);
}

stock S16Destroy(playerid)
{
    if (S16Car != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(S16Car);
        S16Car = INVALID_VEHICLE_ID;
    }
    if (S16Object != INVALID_OBJECT_ID)
    {
        DestroyObject(S16Object);
        S16Object = INVALID_OBJECT_ID;
    }
    if (S16Fly[playerid] != INVALID_OBJECT_ID)
    {
        KillTimer(S16Timer[playerid]);
        DestroyPlayerObject(playerid, S16Fly[playerid]);
        S16Fly[playerid] = INVALID_OBJECT_ID;
    }
}

// kedudukan kamera (sync 203) dari tempat mula: timur, selatan
stock S16Camera(playerid, const text[])
{
    new Float:x, Float:y, Float:z;
    GetPlayerCameraPos(playerid, x, y, z);
    printf("[TEST S16] %s: camera %.0f m east, %.0f m south of the start", text, x - S16Base[playerid][0], S16Base[playerid][1] - y);
}

// kamera terbang: kayu bedik (212) gerakkan objek yang kamera ikut, arah = depan kamera (203)
public S16FlyTick(playerid)
{
    if (!IsPlayerConnected(playerid) || S16Fly[playerid] == INVALID_OBJECT_ID)
    {
        KillTimer(S16Timer[playerid]);
        return 0;
    }
    new keys, ud, lr, Float:fx, Float:fy, Float:fz, Float:x, Float:y, Float:z;
    GetPlayerKeys(playerid, keys, ud, lr);
    if (!ud && !lr)
    {
        if (IsPlayerObjectMoving(playerid, S16Fly[playerid]))
        {
            StopPlayerObject(playerid, S16Fly[playerid]);
        }
        return 1;
    }
    GetPlayerCameraFrontVector(playerid, fx, fy, fz);
    GetPlayerObjectPos(playerid, S16Fly[playerid], x, y, z);
    new Float:ahead = ud < 0 ? 40.0 : ud > 0 ? -40.0 : 0.0, Float:side = lr > 0 ? 40.0 : lr < 0 ? -40.0 : 0.0;
    MovePlayerObject(playerid, S16Fly[playerid], x + fx * ahead + fy * side, y + fy * ahead - fx * side, z + fz * ahead, 12.0);
    return 1;
}

public TestS16Step(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s16") != step)
    {
        return 0;
    }
    new delay = 3000, w = WalkerId;
    new Float:x = S16Base[playerid][0], Float:y = S16Base[playerid][1], Float:z = S16Base[playerid][2];
    new bool:walker = w != INVALID_PLAYER_ID && IsPlayerConnected(w), bool:bot = walker && !IsPlayerNPC(w);
    switch (step)
    {
        case 1:
        {
            S16Destroy(playerid);
            S16Watch = true;
            GetPlayerPos(playerid, x, y, z);
            S16Base[playerid][0] = x;
            S16Base[playerid][1] = y;
            S16Base[playerid][2] = z;
            InterpolateCameraPos(playerid, x - 25.0, y - 25.0, z + 12.0, x + 25.0, y - 25.0, z + 12.0, 4000, CAMERA_MOVE);
            InterpolateCameraLookAt(playerid, x - 5.0, y, z, x + 5.0, y, z, 4000, CAMERA_MOVE);
            S5bSay(playerid, "[TEST S16] step 1: the camera glides from west to east, looking at you, and stays there");
            delay = 6000;
        }
        case 2:
        {
            S16Camera(playerid, "after the glide");
            SetCameraBehindPlayer(playerid);
            S5bSay(playerid, "[TEST S16] step 2: the camera is behind you again");
        }
        case 3:
        {
            S16Object = CreateObject(1271, x - 10.0, y - 12.0, z + 6.0, 0.0, 0.0, 0.0);
            AttachCameraToObject(playerid, S16Object);
            MoveObject(S16Object, x + 10.0, y - 12.0, z + 6.0, 4.0);
            S5bSay(playerid, "[TEST S16] step 3: the camera rides on a crate, 20 m to the east");
            delay = 7000;
        }
        case 4:
        {
            S16Camera(playerid, "on the crate");
            SetCameraBehindPlayer(playerid);
            DestroyObject(S16Object);
            S16Object = INVALID_OBJECT_ID;
            delay = 2000;
        }
        case 5:
        {
            SetPlayerFacingAngle(playerid, 0.0);
            SetCameraBehindPlayer(playerid);
            S16Car = CreateVehicle(560, x, y + 8.0, z, 90.0, 1, 1, -1);
            S16Object = CreateObject(1271, x, y + 4.0, z - 0.4, 0.0, 0.0, 0.0);
            if (bot)  // bot ujian berjalan dalam bulatan 3 m: melintas di antara peti dan Sultan
            {
                SetPlayerVirtualWorld(w, 0);
                SetPlayerInterior(w, 0);
                SetPlayerPos(w, x - 3.0, y + 5.5, z);
            }
            EnablePlayerCameraTarget(playerid, 1);
            S5bSay(playerid, "[TEST S16] step 5: point the camera at the crate and the Sultan in the north");
            delay = 10000;
        }
        case 6:
        {
            new car[8] = "none", crate[8] = "none";
            if (GetPlayerCameraTargetVehicle(playerid) == S16Car)
            {
                car = "Sultan";
            }
            if (GetPlayerCameraTargetObject(playerid) == S16Object)
            {
                crate = "crate";
            }
            printf("[TEST S16] camera target: vehicle %s, object %s", car, crate);
            EnablePlayerCameraTarget(playerid, 0);
            DestroyObject(S16Object);
            S16Object = INVALID_OBJECT_ID;
            if (bot)
            {
                SetPlayerPos(w, x, y + 20.0, z);
            }
            delay = 1000;
        }
        case 7:
        {
            TogglePlayerSpectating(playerid, 1);
            if (walker)
            {
                PlayerSpectatePlayer(playerid, w);
                S5bSay(playerid, "[TEST S16] step 7: you watch MC_Walker. Drag = look around, the buttons go to the server");
                delay = 9000;
            }
            else
            {
                S5bSay(playerid, "[TEST S16] step 7: MC_Walker is not here, only the Sultan is watched");
                S16Go(playerid, 10, 1000);
                return 1;
            }
        }
        case 8:
        {
            new Float:cx, Float:cy, Float:cz;
            GetPlayerCameraPos(playerid, cx, cy, cz);
            printf("[TEST S16] watching MC_Walker: player state %d, camera %s him", GetPlayerState(playerid),
                   IsPlayerInRangeOfPoint(w, 15.0, cx, cy, cz) ? "near" : "far from");
            SetPlayerCameraPos(playerid, x + 8.0, y + 10.0, z + 6.0);
            PlayerSpectatePlayer(playerid, w, SPECTATE_MODE_FIXED);
            S5bSay(playerid, "[TEST S16] step 8: the camera stands still and turns after MC_Walker");
            delay = 5000;
        }
        case 9:
        {
            S16Camera(playerid, "fixed view");
            PlayerSpectatePlayer(playerid, w, SPECTATE_MODE_SIDE);
            S5bSay(playerid, "[TEST S16] step 9: the camera is at his side");
        }
        case 10:
        {
            if (bot)
            {
                SeatWalker(w, S16Car, 0);
            }
            PlayerSpectateVehicle(playerid, S16Car);
            S5bSay(playerid, "[TEST S16] step 10: the camera is behind the Sultan");
            delay = 6000;
        }
        case 11:
        {
            S16Camera(playerid, "behind the Sultan");
            if (bot)
            {
                SetPlayerPos(w, x, y + 20.0, z);  // keluar dari Sultan dulu
            }
            // dunia lain, bukan DestroyVehicle: open.mp hentikan mod tonton sendiri bila kenderaan dimusnahkan
            SetVehicleVirtualWorld(S16Car, 7);
            S5bSay(playerid, "[TEST S16] step 11: the Sultan is gone: the camera looks at an empty place, like SA-MP");
            delay = 2500;
        }
        case 12:
        {
            TogglePlayerSpectating(playerid, 0);
            S16Destroy(playerid);
            S5bSay(playerid, "[TEST S16] step 12: you spawn again and can walk");
        }
        case 13:
        {
            printf("[TEST S16] player state %d after spectating", GetPlayerState(playerid));
            TogglePlayerSpectating(playerid, 1);
            S16Fly[playerid] = CreatePlayerObject(playerid, 19300, x, y, z + 3.0, 0.0, 0.0, 0.0);
            AttachCameraToPlayerObject(playerid, S16Fly[playerid]);
            S16Timer[playerid] = SetTimerEx("S16FlyTick", 100, true, "i", playerid);
            S5bSay(playerid, "[TEST S16] step 13: free camera: the stick flies, drag to look around");
            delay = 14000;
        }
        case 14:
        {
            new Float:cx, Float:cy, Float:cz;
            GetPlayerCameraPos(playerid, cx, cy, cz);
            printf("[TEST S16] free camera flew more than 5 m: %s",
                   floatsqroot((cx - x) * (cx - x) + (cy - y) * (cy - y)) > 5.0 ? "yes" : "NO");
            S16Destroy(playerid);
            TogglePlayerSpectating(playerid, 0);
            S5bSay(playerid, "[TEST S16] step 14: you spawn again");
        }
        case 15:
        {
            S16Deaths = 0;
            S16Spawns = 0;
            SetPlayerHealth(playerid, 0.0);
            S5bSay(playerid, "[TEST S16] step 15: kill cam: you die, watch MC_Walker for 1.5 seconds, then spawn once");
            delay = 1000;
        }
        case 16:
        {
            TogglePlayerSpectating(playerid, 1);
            if (walker)
            {
                PlayerSpectatePlayer(playerid, w);
            }
            delay = 1500;
        }
        case 17:
        {
            TogglePlayerSpectating(playerid, 0);
            delay = 9000;  // aliran mati GTA (~7 s lepas mati) tak boleh spawn atau matikan dia sekali lagi
        }
        case 18:
        {
            new Float:health;
            GetPlayerHealth(playerid, health);
            printf("[TEST S16] kill cam: %d death, %d spawn, health %.0f", S16Deaths, S16Spawns, health);
            delay = 500;
        }
        default:
        {
            S16Destroy(playerid);
            SetPlayerPos(playerid, x, y, z);
            SetCameraBehindPlayer(playerid);
            S16Watch = false;
            SetPVarInt(playerid, "s16", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S16] done");
            printf("[TEST S16] done: id %d, all S16 steps sent by the server", playerid);
            return 1;
        }
    }
    S16Go(playerid, step + 1, delay);
    return 1;
}

// ---- S17 bunyi server + audio stream ----
// PlayerPlaySound (RPC 16), PlayCrimeReportForPlayer (112), SetPlayerShopName (33), PlayAudioStreamForPlayer (41),
// StopAudioStreamForPlayer (42). Server CI (MC_OPENMP): radio kecil tools/net_test/radio_server.py di mesin yang sama.
// Laptop: radio internet awam untuk semua langkah stream. https = S19.

#define S17_PUBLIC_1 "http://ice1.somafm.com/groovesalad-128-mp3"
#define S17_PUBLIC_2 "http://stream.radioparadise.com/mp3-128"
#if defined MC_OPENMP && !defined MC_PUBLIC_RADIO
    #define S17_RADIO "http://127.0.0.1:8017/radio"
    #define S17_SONG "http://127.0.0.1:8017/song.mp3"
    #define S17_LIST "http://127.0.0.1:8017/list.pls"
    #define S17_MISSING "http://127.0.0.1:8017/missing.mp3"
    #define S17_DROP "http://127.0.0.1:8017/drop"
#else
    #define S17_RADIO S17_PUBLIC_1
    #define S17_SONG S17_PUBLIC_1
    #define S17_LIST S17_PUBLIC_2
    #define S17_MISSING "http://ice1.somafm.com/no-such-radio"
    #define S17_DROP S17_PUBLIC_1
#endif
#define S17_CLUB 147    // trek ambien GTA AUDIO_TRACK_AMBIENCE_CLUB (AudioTracks.h)
#define S17_HORN 3200   // 2000 + (bank SCRIPT_AIR_HORN - SCRIPT_SCANNER_AREAS) * 200

new S17Car[MAX_PLAYERS] = {INVALID_VEHICLE_ID, ...};

forward TestS17Step(playerid, step);
forward TestS17Radio(playerid, step);

stock S17Go(playerid, step, delay)
{
    SetPVarInt(playerid, "s17", step);
    SetTimerEx("TestS17Step", delay, false, "ii", playerid, step);
}

stock S17Destroy(playerid)
{
    if (S17Car[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(S17Car[playerid]);
        S17Car[playerid] = INVALID_VEHICLE_ID;
    }
}

// /s17radio: dua radio internet sebenar, 15 s setiap satu
public TestS17Radio(playerid, step)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    if (step > 2)
    {
        StopAudioStreamForPlayer(playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S17] radio test done");
        printf("[TEST S17] radio test done: id %d", playerid);
        return 1;
    }
    PlayAudioStreamForPlayer(playerid, step == 1 ? S17_PUBLIC_1 : S17_PUBLIC_2);
    S5bSay(playerid, step == 1 ? "[TEST S17] radio 1: SomaFM Groove Salad" : "[TEST S17] radio 2: Radio Paradise");
    SetTimerEx("TestS17Radio", 15000, false, "ii", playerid, step + 1);
    return 1;
}

public TestS17Step(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s17") != step)
    {
        return 0;
    }
    new delay = 2000;
    new Float:x = SPAWN_X, Float:y = SPAWN_Y, Float:z = SPAWN_Z;
    switch (step)
    {
        case 1:
        {
            S17Destroy(playerid);
            SetPlayerInterior(playerid, 0);
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerPos(playerid, x, y, z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetCameraBehindPlayer(playerid);
            PlayerPlaySound(playerid, 1056, 0.0, 0.0, 0.0);
            S5bSay(playerid, "[TEST S17] step 1: a beep in both ears");
        }
        case 2:
        {
            PlayerPlaySound(playerid, 1132, x + 5.0, y, z);
            S5bSay(playerid, "[TEST S17] step 2: a camera click 5 m to the east (your right)");
        }
        case 3:
        {
            PlayerPlaySound(playerid, S17_CLUB, 0.0, 0.0, 0.0);
            S5bSay(playerid, "[TEST S17] step 3: GTA club music");
            delay = 6000;
        }
        case 4:
        {
            PlayerPlaySound(playerid, 0, 0.0, 0.0, 0.0);
            PlayerPlaySound(playerid, S17_HORN, x, y + 5.0, z);
            S5bSay(playerid, "[TEST S17] step 4: the music stops, an air horn (silent without audio/SFX/SCRIPT.osw)");
            delay = 4000;
        }
        case 5:
        {
            PlayerPlaySound(playerid, 1, 0.0, 0.0, 0.0);
            S5bSay(playerid, "[TEST S17] step 5: wind and city noise fade out");
            delay = 5000;
        }
        case 6:
        {
            PlayerPlaySound(playerid, 0, 0.0, 0.0, 0.0);
            S17Car[playerid] = CreateVehicle(560, x, y + 4.0, z, 0.0, 3, 3, -1);
            PutPlayerInVehicle(playerid, S17Car[playerid], 0);
            S5bSay(playerid, "[TEST S17] step 6: wind and city noise are back, you sit in a red Sultan");
            delay = 2500;
        }
        case 7:
        {
            printf("[TEST S17] crime report in the vehicle: %s", PlayCrimeReportForPlayer(playerid, playerid, 16) ? "sent" : "NOT SENT");
            S5bSay(playerid, "[TEST S17] step 7: police radio: a red Sultan (silent without audio/SFX/SCRIPT.osw)");
            delay = 5000;
        }
        case 8:
        {
            S17Destroy(playerid);
            SetPlayerPos(playerid, x, y, z);
            S5bSay(playerid, "[TEST S17] step 8: on foot again");
            delay = 1500;
        }
        case 9:
        {
            printf("[TEST S17] crime report on foot: %s", PlayCrimeReportForPlayer(playerid, playerid, 3) ? "sent" : "NOT SENT");
            S5bSay(playerid, "[TEST S17] step 9: police radio without a vehicle");
            delay = 4000;
        }
        case 10:
        {
            SetPlayerInterior(playerid, 5);
            SetPlayerPos(playerid, 372.35, -131.65, 1001.49);
            SetPlayerShopName(playerid, "FDPIZA");
            S5bSay(playerid, "[TEST S17] step 10: pizza shop: walk to the counter, the shop script of SA-MP can sell");
            delay = 6000;
        }
        case 11:
        {
            SetPlayerShopName(playerid, "");
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, x, y, z);
            PlayAudioStreamForPlayer(playerid, S17_RADIO);
            S5bSay(playerid, "[TEST S17] step 11: internet radio: the song title shows at the top, silent in the GTA menu");
            delay = 13000;
        }
        case 12:
        {
            PlayAudioStreamForPlayer(playerid, S17_SONG, x + 10.0, y, z, 40.0, 1);
            S5bSay(playerid, "[TEST S17] step 12: the sound is at a place 10 m to the east, heard within 40 m");
            delay = 4000;
        }
        case 13:
        {
            SetPlayerPos(playerid, x - 10.0, y, z);
            S5bSay(playerid, "[TEST S17] step 13: you are 20 m away: softer");
            delay = 3000;
        }
        case 14:
        {
            SetPlayerPos(playerid, x - 35.0, y, z);
            S5bSay(playerid, "[TEST S17] step 14: 45 m away: silent");
            delay = 2500;
        }
        case 15:
        {
            SetPlayerPos(playerid, x, y, z);
            PlayAudioStreamForPlayer(playerid, S17_LIST);
            S5bSay(playerid, "[TEST S17] step 15: a playlist: a dead link, then a song that moved to another address");
            delay = 9000;
        }
        case 16:
        {
            PlayAudioStreamForPlayer(playerid, S17_MISSING);
            S5bSay(playerid, "[TEST S17] step 16: an address that does not exist: nothing breaks");
        }
        case 17:
        {
            PlayAudioStreamForPlayer(playerid, S17_DROP);
            S5bSay(playerid, "[TEST S17] step 17: a radio that drops the connection once: the music goes on");
            delay = 11000;
        }
        case 18:
        {
            StopAudioStreamForPlayer(playerid);
            S5bSay(playerid, "[TEST S17] step 18: the stream is stopped");
        }
        default:
        {
            S17Destroy(playerid);
            PlayAudioStreamForPlayer(playerid, S17_RADIO);  // masih berbunyi: putus / keluar server mesti hentikan
            SetPVarInt(playerid, "s17", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S17] done. The radio plays on: /s17 stop, or /s17 <address>");
            printf("[TEST S17] done: id %d, all S17 steps sent by the server", playerid);
            return 1;
        }
    }
    S17Go(playerid, step + 1, delay);
    return 1;
}

// ---- S18 aktor + menu server ----
// CreateActor (RPC 171 / 172), ApplyActorAnimation (173), ClearActorAnimations (174), SetActorFacingAngle (175), SetActorPos
// (176), SetActorHealth (178), OnPlayerGiveDamageActor (177), GetPlayerTargetActor (sync 204), GetPlayerCameraTargetActor
// (168); CreateMenu + ShowMenuForPlayer (76 + 77), HideMenuForPlayer (78), OnPlayerSelectedMenuRow (132),
// OnPlayerExitedMenu (140).

#define S18_ACTORS 5
#define S18_MENUS 3
#define S18_SHOP 0
#define S18_PLACES 1
#define S18_NOTICE 2
enum
{
    S18_GUARD,
    S18_TARGET,
    S18_DANCER,
    S18_SEATED,
    S18_BODY
}
new S18Actor[S18_ACTORS] = {INVALID_ACTOR_ID, ...};
new Menu:S18Menu[S18_MENUS] = {INVALID_MENU, ...};
new S18Name[S18_ACTORS][8] = {"guard", "target", "dancer", "seated", "body"};
new S18Shown = -1;                 // menu yang sedang dipapar
new S18Look[MAX_PLAYERS];          // bit 1 = sasaran dikunci, bit 2 = kamera pandang penari (dicetak sekali)
new S18Timer[MAX_PLAYERS];

forward TestS18Step(playerid, step);
forward S18Watch(playerid);

stock S18Go(playerid, step, delay)
{
    SetPVarInt(playerid, "s18", step);
    SetTimerEx("TestS18Step", delay, false, "ii", playerid, step);
}

stock S18Find(actorid)
{
    for (new i = 0; i < S18_ACTORS; i++)
    {
        if (S18Actor[i] == actorid)
        {
            return i;
        }
    }
    return -1;
}

stock S18Destroy(playerid)
{
    KillTimer(S18Timer[playerid]);
    EnablePlayerCameraTarget(playerid, 0);
    for (new i = 0; i < S18_ACTORS; i++)
    {
        if (S18Actor[i] != INVALID_ACTOR_ID)
        {
            DestroyActor(S18Actor[i]);
            S18Actor[i] = INVALID_ACTOR_ID;
        }
    }
    for (new i = 0; i < S18_MENUS; i++)
    {
        if (S18Menu[i] != INVALID_MENU)
        {
            DestroyMenu(S18Menu[i]);
            S18Menu[i] = INVALID_MENU;
        }
    }
    S18Shown = -1;
}

stock S18People(Float:x, Float:y, Float:z)
{
    // aktor baru = kebal (lalai SA-MP); sasaran sahaja boleh ditembak
    S18Actor[S18_GUARD] = CreateActor(164, x - 4.0, y + 5.0, z, 180.0);
    S18Actor[S18_TARGET] = CreateActor(106, x - 2.0, y + 5.0, z, 0.0);
    S18Actor[S18_DANCER] = CreateActor(63, x, y + 5.0, z, 180.0);
    S18Actor[S18_SEATED] = CreateActor(230, x + 2.0, y + 5.0, z, 180.0);
    S18Actor[S18_BODY] = CreateActor(7, x + 4.0, y + 5.0, z, 180.0);
    SetActorInvulnerable(S18Actor[S18_TARGET], false);
    ApplyActorAnimation(S18Actor[S18_GUARD], "COP_AMBIENT", "Coplook_loop", 4.1, 1, 0, 0, 0, 0);
    ApplyActorAnimation(S18Actor[S18_DANCER], "DANCING", "DAN_Loop_A", 4.1, 1, 0, 0, 0, 0);
    ApplyActorAnimation(S18Actor[S18_SEATED], "BEACH", "ParkSit_M_loop", 4.1, 1, 0, 0, 0, 0);
    SetActorHealth(S18Actor[S18_BODY], 0.0);
}

stock S18Menus()
{
    static const cars[][] = {"Infernus", "Turismo", "Sultan", "NRG-500", "Sanchez", "Rhino"};
    static const prices[][] = {"$95,000", "$85,000", "$35,000", "$20,000", "~g~$5,000", "Not for sale"};
    static const places[][] = {
        "Los Santos Airport", "Grove Street", "Unity Station", "Santa Maria Beach", "Mount Chiliad", "San Fierro Airport",
        "Area 51", "Las Venturas Strip", "Bayside", "Palomino Creek", "Montgomery", "Blueberry"
    };
    new Menu:m = CreateMenu("Vehicle Shop", 2, 200.0, 120.0, 150.0, 90.0);
    SetMenuColumnHeader(m, 0, "Vehicle");
    SetMenuColumnHeader(m, 1, "Price");
    for (new i = 0; i < sizeof cars; i++)
    {
        AddMenuItem(m, 0, cars[i]);
        AddMenuItem(m, 1, prices[i]);
    }
    DisableMenuRow(m, 5);
    S18Menu[S18_SHOP] = m;
    m = CreateMenu("Teleport", 1, 200.0, 120.0, 220.0);
    SetMenuColumnHeader(m, 0, "Choose a place");
    for (new i = 0; i < sizeof places; i++)
    {
        AddMenuItem(m, 0, places[i]);
    }
    S18Menu[S18_PLACES] = m;
    m = CreateMenu("Notice", 1, 200.0, 120.0, 220.0);
    AddMenuItem(m, 0, "The server closes");
    AddMenuItem(m, 0, "this menu by itself");
    DisableMenu(m);
    S18Menu[S18_NOTICE] = m;
}

stock S18Show(playerid, which)
{
    S18Shown = which;
    ShowMenuForPlayer(S18Menu[which], playerid);
}

// 2 kali sesaat: siapa yang dikunci sasaran (204) dan apa yang kamera pandang (168)
public S18Watch(playerid)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s18") >= 99)
    {
        KillTimer(S18Timer[playerid]);
        return 0;
    }
    if (!(S18Look[playerid] & 1) && S18Actor[S18_TARGET] != INVALID_ACTOR_ID && GetPlayerTargetActor(playerid) == S18Actor[S18_TARGET])
    {
        S18Look[playerid] |= 1;
        print("[TEST S18] locked on the target (GetPlayerTargetActor)");
    }
    if (!(S18Look[playerid] & 2) && S18Actor[S18_DANCER] != INVALID_ACTOR_ID && GetPlayerCameraTargetActor(playerid) == S18Actor[S18_DANCER])
    {
        S18Look[playerid] |= 2;
        print("[TEST S18] the camera looks at the dancer (GetPlayerCameraTargetActor)");
    }
    return 1;
}

public OnActorStreamIn(actorid, forplayerid)
{
    new i = S18Find(actorid);
    if (i >= 0)
    {
        printf("[TEST S18] OnActorStreamIn: %s for id %d", S18Name[i], forplayerid);
    }
    return 1;
}

public OnActorStreamOut(actorid, forplayerid)
{
    new i = S18Find(actorid);
    if (i >= 0)
    {
        printf("[TEST S18] OnActorStreamOut: %s for id %d", S18Name[i], forplayerid);
    }
    return 1;
}

public OnPlayerGiveDamageActor(playerid, damaged_actorid, Float:amount, weaponid, bodypart)
{
    new i = S18Find(damaged_actorid), Float:health, text[96];
    if (i < 0)
    {
        return 1;
    }
    GetActorHealth(damaged_actorid, health);
    health = health > amount ? health - amount : 0.0;
    SetActorHealth(damaged_actorid, health);
    printf("[TEST S18] OnPlayerGiveDamageActor: %s -%.1f, weapon %d, body part %d, health now %.1f", S18Name[i], amount, weaponid, bodypart,
           health);
    format(text, sizeof text, "[TEST S18] hit: -%.0f, he has %.0f health left", amount, health);
    SendClientMessage(playerid, COLOR_TEST, text);
    return 1;
}

public OnPlayerSelectedMenuRow(playerid, row)
{
    new now = GetPVarInt(playerid, "s18"), text[64];
    printf("[TEST S18] OnPlayerSelectedMenuRow: menu %d row %d", S18Shown, row);
    if (now > 0 && now < 99 && S18Shown >= 0)
    {
        S18Shown = -1;
        format(text, sizeof text, "[TEST S18] you picked row %d", row + 1);
        SendClientMessage(playerid, COLOR_OK, text);
        S18Go(playerid, now, 1000);
    }
    return 1;
}

public OnPlayerExitedMenu(playerid)
{
    new now = GetPVarInt(playerid, "s18");
    printf("[TEST S18] OnPlayerExitedMenu: menu %d", S18Shown);
    if (now > 0 && now < 99 && S18Shown >= 0)
    {
        S18Shown = -1;
        SendClientMessage(playerid, COLOR_OK, "[TEST S18] you left the menu");
        S18Go(playerid, now, 1000);
    }
    return 1;
}

public TestS18Step(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s18") != step)
    {
        return 0;
    }
    new delay = 3000;
    new Float:x = SPAWN_X, Float:y = SPAWN_Y, Float:z = SPAWN_Z;
    switch (step)
    {
        case 1:
        {
            S18Destroy(playerid);
            SetPlayerInterior(playerid, 0);
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerPos(playerid, x, y, z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetCameraBehindPlayer(playerid);
            S18Look[playerid] = 0;
            S18People(x, y, z);
            EnablePlayerCameraTarget(playerid, 1);
            S18Timer[playerid] = SetTimerEx("S18Watch", 500, true, "i", playerid);
            S5bSay(playerid, "[TEST S18] step 1: five people in the north: a guard, a man, a dancer, a seated man, a dead body");
            delay = 5000;
        }
        case 2:
        {
            SetActorFacingAngle(S18Actor[S18_TARGET], 180.0);
            SetActorPos(S18Actor[S18_GUARD], x - 4.0, y + 2.5, z);
            S5bSay(playerid, "[TEST S18] step 2: the man turns to you, the guard stands closer");
        }
        case 3:
        {
            ResetPlayerWeapons(playerid);
            GivePlayerWeapon(playerid, 22, 50);  // Colt 45: rosak mentah 25 (Desert Eagle 140 = mati sekali tembak)
            S5bSay(playerid, "[TEST S18] step 3: shoot the man in green (3 hits). The others cannot be hurt or pushed");
            delay = 12000;
        }
        case 4:
        {
            new Float:health;
            GetActorHealth(S18Actor[S18_TARGET], health);
            printf("[TEST S18] the target has %.1f health after the shooting", health);
            SetActorHealth(S18Actor[S18_TARGET], 0.0);
            S5bSay(playerid, "[TEST S18] step 4: his health is 0: he lies on the ground, his head is still on");
        }
        case 5:
        {
            ResetPlayerWeapons(playerid);
            ClearActorAnimations(S18Actor[S18_DANCER]);
            S5bSay(playerid, "[TEST S18] step 5: the dancer stands still");
        }
        case 6:
        {
            for (new i = 0; i < S18_ACTORS; i++)
            {
                SetActorVirtualWorld(S18Actor[i], 7);
            }
            S5bSay(playerid, "[TEST S18] step 6: all five are gone (another virtual world)");
        }
        case 7:
        {
            for (new i = 0; i < S18_ACTORS; i++)
            {
                SetActorVirtualWorld(S18Actor[i], 0);
            }
            S5bSay(playerid, "[TEST S18] step 7: they are back, the two dead ones lie there");
            delay = 4000;
        }
        case 8:
        {
            S18Menus();
            TogglePlayerControllable(playerid, 0);
            S18Show(playerid, S18_SHOP);
            S5bSay(playerid, "[TEST S18] step 8: a shop: tap a car, then tap it again or press SELECT. Rhino is switched off");
            delay = 60000;
        }
        case 9:
        {
            TogglePlayerControllable(playerid, 1);
            S18Show(playerid, S18_PLACES);
            S5bSay(playerid, "[TEST S18] step 9: 12 rows: scroll to the end, you can walk and look around. Then press EXIT");
            delay = 60000;
        }
        case 10:
        {
            S18Show(playerid, S18_NOTICE);
            S5bSay(playerid, "[TEST S18] step 10: a menu to read only (no SELECT), the server closes it in 4 seconds");
            delay = 4000;
        }
        case 11:
        {
            HideMenuForPlayer(S18Menu[S18_NOTICE], playerid);
            S18Shown = -1;
            S5bSay(playerid, "[TEST S18] step 11: the menu is gone");
            delay = 2000;
        }
        default:
        {
            S18Destroy(playerid);
            SetPVarInt(playerid, "s18", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S18] done");
            printf("[TEST S18] done: id %d, all S18 steps sent by the server", playerid);
            return 1;
        }
    }
    S18Go(playerid, step + 1, delay);
    return 1;
}

// ---- S19 peluru kena objek, RPC serentak, ikon AFK, arahan client, lagu https ----
// OnPlayerWeaponShot BULLET_HIT_TYPE_OBJECT / _PLAYER_OBJECT (sync 206 jenis 3; server tukar jadi 4 untuk objek pemain), semua
// RPC satu langkah dalam satu paket, pemain yang berhenti hantar sync, /dl + /ctd, PlayAudioStreamForPlayer dengan https.
// Server CI (MC_OPENMP): pintu TLS tools/stream_check/tls_server.py di depan radio_server.py.

#define S19_PUBLIC_1 "https://ice1.somafm.com/groovesalad-128-mp3"
#define S19_PUBLIC_2 "https://stream.radioparadise.com/mp3-128"
#if defined MC_OPENMP && !defined MC_PUBLIC_RADIO
    #define S19_RADIO "https://127.0.0.1:8018/radio"
    #define S19_EXPIRED "https://127.0.0.1:8019/expired.mp3"
#else
    #define S19_RADIO S19_PUBLIC_1
    #define S19_EXPIRED "https://expired.badssl.com/"
#endif
#define S19_LINES 40

new S19Crate = INVALID_OBJECT_ID, S19Bin[MAX_PLAYERS] = {INVALID_OBJECT_ID, ...}, S19Car = INVALID_VEHICLE_ID;
new PlayerText3D:S19Label[MAX_PLAYERS] = {PlayerText3D:INVALID_3DTEXT_ID, ...};

forward TestS19Step(playerid, step);
forward TestS19Radio(playerid, step);

stock S19Go(playerid, step, delay)
{
    SetPVarInt(playerid, "s19", step);
    SetTimerEx("TestS19Step", delay, false, "ii", playerid, step);
}

stock S19Destroy(playerid)
{
    if (S19Crate != INVALID_OBJECT_ID)
    {
        DestroyObject(S19Crate);
        S19Crate = INVALID_OBJECT_ID;
    }
    if (S19Bin[playerid] != INVALID_OBJECT_ID)
    {
        DestroyPlayerObject(playerid, S19Bin[playerid]);
        S19Bin[playerid] = INVALID_OBJECT_ID;
    }
    if (S19Car != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(S19Car);
        S19Car = INVALID_VEHICLE_ID;
    }
    if (S19Label[playerid] != PlayerText3D:INVALID_3DTEXT_ID)
    {
        DeletePlayer3DTextLabel(playerid, S19Label[playerid]);
        S19Label[playerid] = PlayerText3D:INVALID_3DTEXT_ID;
    }
}

// OnPlayerWeaponShot: hanya semasa /s19
stock S19Shot(playerid, hittype, hitid)
{
    new now = GetPVarInt(playerid, "s19");
    if (now == 0 || now >= 99)
    {
        return;
    }
    if (hittype == BULLET_HIT_TYPE_OBJECT && hitid == S19Crate)
    {
        SendClientMessage(playerid, COLOR_OK, "[TEST S19] you hit the crate (server object)");
        print("[TEST S19] bullet hit the crate: type 3, server object");
    }
    else if (hittype == BULLET_HIT_TYPE_PLAYER_OBJECT && hitid == S19Bin[playerid])
    {
        SendClientMessage(playerid, COLOR_OK, "[TEST S19] you hit the bin (player object)");
        print("[TEST S19] bullet hit the bin: type 4, player object");
    }
}

// /s19radio: dua radio internet awam lewat https, 15 s setiap satu
public TestS19Radio(playerid, step)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    if (step > 2)
    {
        StopAudioStreamForPlayer(playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S19] https radio test done");
        printf("[TEST S19] https radio test done: id %d", playerid);
        return 1;
    }
    PlayAudioStreamForPlayer(playerid, step == 1 ? S19_PUBLIC_1 : S19_PUBLIC_2);
    S5bSay(playerid, step == 1 ? "[TEST S19] https radio 1: SomaFM Groove Salad" : "[TEST S19] https radio 2: Radio Paradise");
    SetTimerEx("TestS19Radio", 15000, false, "ii", playerid, step + 1);
    return 1;
}

public TestS19Step(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s19") != step)
    {
        return 0;
    }
    new delay = 3000;
    new Float:x = SPAWN_X, Float:y = SPAWN_Y, Float:z = SPAWN_Z;
    switch (step)
    {
        case 1:
        {
            S19Destroy(playerid);
            SetPlayerInterior(playerid, 0);
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerPos(playerid, x, y, z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetCameraBehindPlayer(playerid);
            S19Crate = CreateObject(1271, x - 2.0, y + 6.0, z - 0.2, 0.0, 0.0, 0.0);
            S19Bin[playerid] = CreatePlayerObject(playerid, 1344, x + 2.0, y + 6.0, z + 0.1, 0.0, 0.0, 180.0);
            ResetPlayerWeapons(playerid);
            GivePlayerWeapon(playerid, 24, 50);
            S5bSay(playerid, "[TEST S19] step 1: shoot the crate (left) and the green bin (right): each hit answers in the chat");
            delay = 10000;
        }
        case 2:
        {
            ResetPlayerWeapons(playerid);
            new text[64];
            for (new i = 1; i <= S19_LINES; i++)
            {
                format(text, sizeof text, "[TEST S19] line %02d of %d sent together", i, S19_LINES);
                SendClientMessage(playerid, 0xFFFFFFFF, text);
            }
            ResetPlayerMoney(playerid);
            GivePlayerMoney(playerid, 1919);
            GameTextForPlayer(playerid, "~g~all at once", 2000, 3);
            S19Label[playerid] = CreatePlayer3DTextLabel(playerid, "sent together", 0x33CCFFFF, x, y + 4.0, z, 30.0);
            S5bSay(playerid, "[TEST S19] step 2: 40 lines, $1919, a text and a label came at the same moment");
            delay = 4000;
        }
        case 3:
        {
            if (WalkerId != INVALID_PLAYER_ID && !IsPlayerNPC(WalkerId))
            {
                SendClientMessage(WalkerId, COLOR_TEST, "[TEST S19] walker: pause now");
            }
            S5bSay(playerid, "[TEST S19] step 3: MC_Walker pauses his game: a red pause icon left of his name, then it goes away");
            delay = 9000;
        }
        case 4:
        {
            S19Car = CreateVehicle(560, x + 2.0, y + 9.0, z, 90.0, 6, 6, -1);
            EnablePlayerCameraTarget(playerid, 1);
            S5bSay(playerid, "[TEST S19] step 4: type /dl (data of the car) and /ctd (what the camera looks at), again = off");
            delay = 12000;
        }
        case 5:
        {
            EnablePlayerCameraTarget(playerid, 0);
            PlayAudioStreamForPlayer(playerid, S19_EXPIRED);
            S5bSay(playerid, "[TEST S19] step 5: an https address with an expired certificate: silent, nothing breaks");
            delay = 4000;
        }
        case 6:
        {
            PlayAudioStreamForPlayer(playerid, S19_RADIO);
            S5bSay(playerid, "[TEST S19] step 6: internet radio with an https address");
            delay = 10000;
        }
        default:
        {
            S19Destroy(playerid);
            SetPVarInt(playerid, "s19", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S19] done. Now try: /timestamp  /fontsize 3  /fontsize 0  /nametagstatus");
            SendClientMessage(playerid, COLOR_OK, "[TEST S19] and: /audiomsg  /mem  /testdw. The radio plays on: /s17 stop");
            printf("[TEST S19] done: id %d, all S19 steps sent by the server", playerid);
            return 1;
        }
    }
    S19Go(playerid, step + 1, delay);
    return 1;
}

// ---- S20 tetapan sa-mp.cfg + kekunci F4 ----
// Arahan client (/pagesize, /fontsize, /timestamp, /fpslimit, /f4) tak sampai ke server. Yang server nampak: lepas /f4, mati =
// OnPlayerRequestClass (RPC 128) dan pemain pilih kelas; tanpa /f4, mati = OnPlayerSpawn terus (RPC 52).

forward TestS20Step(playerid, step);

stock S20Go(playerid, step, delay)
{
    SetPVarInt(playerid, "s20", step);
    SetTimerEx("TestS20Step", delay, false, "ii", playerid, step);
}

// OnPlayerRequestClass: langkah 3 (mati lepas /f4) menunggu ini, langkah 4 (mati tanpa /f4) tak patut dapat
stock S20Class(playerid)
{
    new next = GetPVarInt(playerid, "s20");
    if (next == 4)
    {
        SetPVarInt(playerid, "s20class", 1);
        SendClientMessage(playerid, COLOR_OK, "[TEST S20] the class list is open: choose and press SPAWN");
        printf("[TEST S20] class selection after /f4: id %d", playerid);
    }
    else if (next == 5)
    {
        SendClientMessage(playerid, COLOR_TEST, "[TEST S20] WRONG: class list without /f4");
        printf("[TEST S20] WRONG: class selection without /f4: id %d", playerid);
    }
}

// OnPlayerSpawn: 1 = spawn ini milik /s20
stock S20Spawn(playerid)
{
    new next = GetPVarInt(playerid, "s20");
    if (next != 4 && next != 5)
    {
        return 0;
    }
    if (next == 4)
    {
        printf("[TEST S20] first death: spawned %s: id %d", GetPVarInt(playerid, "s20class") ? ("from the class list") : ("WITHOUT the class list"),
               playerid);
    }
    else
    {
        printf("[TEST S20] second death: respawned by itself: id %d", playerid);
    }
    S20Go(playerid, next, 3000);
    return 1;
}

public TestS20Step(playerid, step)
{
    if (!IsPlayerConnected(playerid) || GetPVarInt(playerid, "s20") != step)
    {
        return 0;
    }
    switch (step)
    {
        case 1:
        {
            new text[64];
            for (new i = 1; i <= 20; i++)
            {
                format(text, sizeof text, "[TEST S20] chat line %02d of 20", i);
                SendClientMessage(playerid, 0xFFFFFFFF, text);
            }
            S5bSay(playerid, "[TEST S20] step 1: type /pagesize 15, /fontsize 1 and /timestamp: the chat changes at once");
            S20Go(playerid, 2, 15000);
        }
        case 2:
        {
            S5bSay(playerid, "[TEST S20] step 2: type /f4 (the F4 key of the PC client)");
            S20Go(playerid, 3, 8000);
        }
        case 3:
        {
            DeletePVar(playerid, "s20class");
            S5bSay(playerid, "[TEST S20] step 3: you die now: the class list opens");
            SetPlayerHealth(playerid, 0.0);
            S20Go(playerid, 4, 60000);  // OnPlayerSpawn teruskan lebih awal
        }
        case 4:
        {
            S5bSay(playerid, "[TEST S20] step 4: you die again, without /f4: you come back by yourself");
            SetPlayerHealth(playerid, 0.0);
            S20Go(playerid, 5, 60000);
        }
        default:
        {
            SetPVarInt(playerid, "s20", 99);
            SendClientMessage(playerid, COLOR_OK, "[TEST S20] done. Also: /fpslimit 20-120, /headmove. Close the app: the settings stay");
            printf("[TEST S20] done: id %d, all S20 steps sent by the server", playerid);
        }
    }
    return 1;
}

// ---- S11d gambar model (fon 5) ----
// TextDrawSetPreviewModel / Rot / VehCol: medan RPC papar (134), jadi ubah = papar semula (macam SA-MP + open.mp).
// Telefon lukis model ke tekstur 256 x 256 (pintu #1, awal frame) lalu lukis macam sprite. Kiri = ped (global), tengah =
// kenderaan (global), kanan = objek (textdraw pemain). Satu langkah setiap 3 s; telefon log setiap gambar (CI: pelan R5
// dari game palsu).

new Text:S11dPed = Text:INVALID_TEXT_DRAW, Text:S11dCar = Text:INVALID_TEXT_DRAW;
new PlayerText:S11dObject[MAX_PLAYERS] = {PlayerText:INVALID_TEXT_DRAW, ...};

forward TestS11dStep(playerid);

stock S11dDestroy(playerid)
{
    if (S11dPed != Text:INVALID_TEXT_DRAW)
    {
        TextDrawDestroy(S11dPed);
        S11dPed = Text:INVALID_TEXT_DRAW;
    }
    if (S11dCar != Text:INVALID_TEXT_DRAW)
    {
        TextDrawDestroy(S11dCar);
        S11dCar = Text:INVALID_TEXT_DRAW;
    }
    if (S11dObject[playerid] != PlayerText:INVALID_TEXT_DRAW)
    {
        PlayerTextDrawDestroy(playerid, S11dObject[playerid]);
        S11dObject[playerid] = PlayerText:INVALID_TEXT_DRAW;
    }
}

stock Text:S11dPreview(Float:x, Float:y, Float:w, Float:h, model, background)
{
    new Text:td = TextDrawCreate(x, y, "_");
    TextDrawFont(td, TEXT_DRAW_FONT_MODEL_PREVIEW);
    TextDrawTextSize(td, w, h);  // fon 5: saiz kotak gambar
    TextDrawColor(td, 0xFFFFFFFF);
    TextDrawBackgroundColor(td, background);  // fon 5: warna latar gambar (alfa 0 = telus)
    TextDrawSetPreviewModel(td, model);
    return td;
}

public TestS11dStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s11d"), delay = 3000;
    SetPVarInt(playerid, "s11d", step + 1);
    switch (step)
    {
        case 1:
        {
            S11dDestroy(playerid);
            S11dPed = S11dPreview(40.0, 140.0, 120.0, 150.0, 105, 0x222222FF);
            TextDrawSetPreviewRot(S11dPed, -16.0, 0.0, -55.0, 1.0);
            TextDrawShowForPlayer(playerid, S11dPed);
            printf("[TEST S11D] step 1: global textdraw %d: ped model 105 (rotation -16, 0, -55, zoom 1.0, background 222222FF)",
                   _:S11dPed);
            S5bSay(playerid, "[TEST S11D] step 1: Grove Street man (skin 105) on a dark grey square at the left");
        }
        case 2:
        {
            S11dCar = S11dPreview(200.0, 140.0, 160.0, 150.0, 411, 0x22334AFF);
            TextDrawSetPreviewRot(S11dCar, -20.0, 0.0, -45.0, 1.0);
            TextDrawSetPreviewVehCol(S11dCar, 3, 1);
            TextDrawShowForPlayer(playerid, S11dCar);
            printf("[TEST S11D] step 2: global textdraw %d: vehicle model 411 (rotation -20, 0, -45, zoom 1.0, colours 3 / 1, background 22334AFF)",
                   _:S11dCar);
            S5bSay(playerid, "[TEST S11D] step 2: red and white Infernus on a dark blue square in the middle");
        }
        case 3:
        {
            new PlayerText:td = CreatePlayerTextDraw(playerid, 400.0, 140.0, "_");
            S11dObject[playerid] = td;
            PlayerTextDrawFont(playerid, td, TEXT_DRAW_FONT_MODEL_PREVIEW);
            PlayerTextDrawTextSize(playerid, td, 120.0, 150.0);
            PlayerTextDrawColor(playerid, td, 0xFFFFFFFF);
            PlayerTextDrawBackgroundColor(playerid, td, 0x00000000);
            PlayerTextDrawSetPreviewModel(playerid, td, 356);
            PlayerTextDrawSetPreviewRot(playerid, td, 0.0, 0.0, 90.0, 1.0);
            PlayerTextDrawShow(playerid, td);
            printf("[TEST S11D] step 3: player textdraw %d: object model 356 (rotation 0, 0, 90, zoom 1.0, background 00000000)",
                   _:td);
            S5bSay(playerid, "[TEST S11D] step 3: M4 rifle at the right with no square behind it (see-through background)");
        }
        case 4:
        {
            TextDrawSetPreviewModel(S11dCar, 560);
            TextDrawSetPreviewVehCol(S11dCar, 0, 1);
            TextDrawSetPreviewRot(S11dCar, -20.0, 0.0, -45.0, 0.8);
            TextDrawShowForPlayer(playerid, S11dCar);
            print("[TEST S11D] step 4: vehicle textdraw shown again: model 560, colours 0 / 1, zoom 0.8");
            S5bSay(playerid, "[TEST S11D] step 4: the middle is now a black Sultan, a bit bigger (zoom 0.8)");
        }
        case 5:
        {
            TextDrawSetPreviewModel(S11dCar, 570);
            TextDrawSetPreviewRot(S11dCar, -20.0, 0.0, -45.0, 1.0);
            TextDrawShowForPlayer(playerid, S11dCar);
            print("[TEST S11D] step 5: vehicle textdraw shown again: model 570 (train carriage, SA-MP draws engine 538)");
            S5bSay(playerid, "[TEST S11D] step 5: the middle is a train engine (SA-MP draws carriage 570 as engine 538)");
        }
        case 6:
        {
            TextDrawSetPreviewModel(S11dCar, 452);
            TextDrawShowForPlayer(playerid, S11dCar);
            print("[TEST S11D] step 6: vehicle textdraw shown again: model 452 (boat: SA-MP ignores zoom)");
            S5bSay(playerid, "[TEST S11D] step 6: the middle is a Speeder boat, the whole boat fits");
        }
        case 7:
        {
            TextDrawSetPreviewRot(S11dPed, 0.0, 0.0, 180.0, 1.0);
            TextDrawShowForPlayer(playerid, S11dPed);
            print("[TEST S11D] step 7: ped textdraw shown again: rotation 0, 0, 180");
            S5bSay(playerid, "[TEST S11D] step 7: the man at the left turned around (you see his back)");
        }
        case 8:
        {
            PlayerTextDrawSetPreviewModel(playerid, S11dObject[playerid], 74);
            PlayerTextDrawShow(playerid, S11dObject[playerid]);
            print("[TEST S11D] step 8: object textdraw shown again: model 74 (no such model: SA-MP draws nothing)");
            S5bSay(playerid, "[TEST S11D] step 8: the right side is empty now (model 74 does not exist, SA-MP draws nothing)");
        }
        case 9:
        {
            PlayerTextDrawSetPreviewModel(playerid, S11dObject[playerid], 19300);
            PlayerTextDrawShow(playerid, S11dObject[playerid]);
            print("[TEST S11D] step 9: object textdraw shown again: model 19300 (SA-MP draws question mark object 18631)");
            S5bSay(playerid, "[TEST S11D] step 9: right side: SA-MP object 19300 from samp.img (no model info = question mark 18631)");
        }
        case 10:
        {
            TextDrawSetString(S11dPed, "S11D");
            print("[TEST S11D] step 10: ped textdraw text changed (font 5 keeps the same picture)");
            S5bSay(playerid, "[TEST S11D] step 10: nothing changes at the left (a model picture keeps its image)");
        }
        case 11:
        {
            TextDrawHideForPlayer(playerid, S11dCar);
            print("[TEST S11D] step 11: vehicle textdraw hidden");
            S5bSay(playerid, "[TEST S11D] step 11: the middle picture is gone");
        }
        case 12:
        {
            S11dDestroy(playerid);
            print("[TEST S11D] step 12: all S11d textdraws destroyed");
            S5bSay(playerid, "[TEST S11D] step 12: no model picture left");
            delay = 1500;
        }
        default:
        {
            SetPVarInt(playerid, "s11d", 0);
            SendClientMessage(playerid, COLOR_OK, "[TEST S11D] done");
            printf("[TEST S11D] done: id %d, all S11d steps sent by the server", playerid);
            return 1;
        }
    }
    SetTimerEx("TestS11dStep", delay, false, "i", playerid);
    return 1;
}

// SA-MP tiada sync projektil: setiap game buat roket / bom tangan / api pemain lain sendiri ikut senjata + kekunci dia.
// Bot CI: mesej "walker: ..." = "fire" (bidik + tembak RPG) / "hold:<s>" (KEY_FIRE ditahan). NPC laptop: rakaman
// mc_arms sekali (MC_S9F_ARMS). Telefon kedua bernama MC_Walker: ikut mesej sendiri. Semua ke timur sepanjang jalan,
// kau 10 m di selatan (selamat).

#define S9F_X 2493.0       // tempat rakaman NPC (npc/make_rec.py SHOW_X, jalan y -1674)
#define S9F_WALKER_Y -1674.0
#define S9F_Y -1684.0
#define S9F_Z 13.5

forward TestS9fStep(playerid);

stock S9fArm(walker, weaponid, ammo)
{
    ResetPlayerWeapons(walker);
    GivePlayerWeapon(walker, weaponid, ammo);
    SetPlayerArmedWeapon(walker, weaponid);
}

public TestS9fStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        S9fWatch = false;
        return 0;
    }
    new step = GetPVarInt(playerid, "s9f"), delay = 3000;
    new walker = WalkerId;
    if (walker != INVALID_PLAYER_ID && !IsPlayerConnected(walker))
    {
        walker = INVALID_PLAYER_ID;
    }
    new bool:npc = walker != INVALID_PLAYER_ID && IsPlayerNPC(walker);
    new bool:bot = walker != INVALID_PLAYER_ID && !npc;
    switch (step)
    {
        case 1:
        {
            S9fWatch = true;
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, S9F_X, S9F_Y, S9F_Z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetPlayerHealth(playerid, 100.0);
            SetPlayerTeam(playerid, NO_TEAM);
            ResetPlayerWeapons(playerid);
            if (walker != INVALID_PLAYER_ID)
            {
                SetPlayerVirtualWorld(walker, 0);
                SetPlayerInterior(walker, 0);
                SetPlayerTeam(walker, NO_TEAM);
            }
            if (bot)
            {
                SetPlayerPos(walker, S9F_X, S9F_WALKER_Y, S9F_Z);
                SetPlayerFacingAngle(walker, 270.0);
                SetPlayerHealth(walker, 100.0);
                S9fArm(walker, WEAPON_ROCKETLAUNCHER, 20);
            }
            S5bSay(playerid, "[TEST S9F] step 1: MC_Walker stands 10 m north of you, facing east along the road");
        }
        case 2:
        {
            if (npc)
            {
                TellWalker(walker, "MC_S9F_ARMS");
                S5bSay(playerid, "[TEST S9F] step 2: MC_Walker (NPC, 25 s): rocket, grenade, molotov, flamethrower, satchel + detonator");
                SetPVarInt(playerid, "s9f", 8);  // NPC: satu rakaman untuk langkah 2-7
                SetTimerEx("TestS9fStep", 26000, false, "i", playerid);
                return 1;
            }
            if (bot)
            {
                SendClientMessage(walker, COLOR_TEST, "[TEST S9F] walker: fire the rocket now");
            }
            S5bSay(playerid, "[TEST S9F] step 2: MC_Walker fires a rocket east: rocket smoke + explosion down the road");
            delay = 4000;
        }
        case 3:
        {
            if (bot)
            {
                S9fArm(walker, WEAPON_GRENADE, 5);
                SendClientMessage(walker, COLOR_TEST, "[TEST S9F] walker: throw the grenade now");
            }
            S5bSay(playerid, "[TEST S9F] step 3: MC_Walker throws a grenade east: it bounces, explodes after 3 s");
        }
        case 4:
        {
            if (bot)
            {
                S9fArm(walker, WEAPON_MOLTOV, 5);  // ejaan a_samp.inc
                SendClientMessage(walker, COLOR_TEST, "[TEST S9F] walker: throw the molotov now");
            }
            S5bSay(playerid, "[TEST S9F] step 4: MC_Walker throws a molotov: fire on the road");
        }
        case 5:
        {
            if (bot)
            {
                S9fArm(walker, WEAPON_FLAMETHROWER, 500);
                SendClientMessage(walker, COLOR_TEST, "[TEST S9F] walker: use the flamethrower now");
            }
            S5bSay(playerid, "[TEST S9F] step 5: MC_Walker uses a flamethrower for 2 s: flames + fire sound");
            delay = 3500;
        }
        case 6:
        {
            if (bot)
            {
                S9fArm(walker, WEAPON_SATCHEL, 3);
                SendClientMessage(walker, COLOR_TEST, "[TEST S9F] walker: throw the satchel now");
            }
            S5bSay(playerid, "[TEST S9F] step 6: MC_Walker throws a satchel charge on the road");
            delay = 2500;
        }
        case 7:
        {
            if (bot)
            {
                S9fArm(walker, WEAPON_BOMB, 1);
                SendClientMessage(walker, COLOR_TEST, "[TEST S9F] walker: press the detonator now");
            }
            S5bSay(playerid, "[TEST S9F] step 7: MC_Walker presses the detonator: his satchel explodes");
            delay = 2500;
        }
        case 8:
        {
            if (walker != INVALID_PLAYER_ID && !npc)
            {
                ResetPlayerWeapons(walker);
            }
            delay = 1000;
        }
        default:
        {
            S9fWatch = false;
            SendClientMessage(playerid, COLOR_OK, "[TEST S9F] done");
            printf("[TEST S9F] done: id %d, all S9f steps sent by the server", playerid);
            SetPVarInt(playerid, "s9f", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9f", step + 1);
    SetTimerEx("TestS9fStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9e peluru pemain lain = peluru GTA sebenar ----
// Langkah 2: MC_Walker tembak kau. Bot CI: mesej "walker: shoot me now" = "hit" (206 jenis 1 + GiveDamage; game kau
// main semula peluru GTA, kena = TakeDamage). Telefon kedua: tembak sendiri. NPC laptop: rakaman mc_aim (M4 bidik +
// tembak 8-12 s, Desert Eagle 12-16 s, muka ke selatan = ke kau): peluru hanya bila lagcompmode 0. Langkah 3: kau dalam
// Sultan 10 m selatan dia (NPC: tembakan Desert Eagle kena kereta), bot CI "walker: shoot the car now" = "hitcar"
// (206 jenis 2). Rosak dicetak OnPlayerGiveDamage / OnPlayerTakeDamage / OnPlayerWeaponShot (S9b).

#define S9E_X 2493.0       // 5 m selatan tempat rakaman NPC mc_aim (npc/make_rec.py SHOW_X, jalan y -1674)
#define S9E_Y -1679.0
#define S9E_Z 13.5
#define S9E_WALKER_Y -1674.0
#define S9E_CAR_Y -1684.0  // Sultan 10 m selatan MC_Walker, muka ke timur
#define S9E_CAR_Z 13.4

forward TestS9eStep(playerid);

public TestS9eStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s9e"), delay = 4000, car;
    new walker = WalkerId;
    if (walker != INVALID_PLAYER_ID && !IsPlayerConnected(walker))
    {
        walker = INVALID_PLAYER_ID;
    }
    new bool:npc = walker != INVALID_PLAYER_ID && IsPlayerNPC(walker);
    switch (step)
    {
        case 1:
        {
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, S9E_X, S9E_Y, S9E_Z);
            SetPlayerFacingAngle(playerid, 0.0);
            SetPlayerHealth(playerid, 100.0);
            SetPlayerTeam(playerid, NO_TEAM);
            ResetPlayerWeapons(playerid);
            if (walker != INVALID_PLAYER_ID)
            {
                SetPlayerVirtualWorld(walker, 0);
                SetPlayerInterior(walker, 0);
                SetPlayerTeam(walker, NO_TEAM);
                if (!npc)
                {
                    SetPlayerPos(walker, S9E_X, S9E_WALKER_Y, S9E_Z);
                    SetPlayerFacingAngle(walker, 180.0);
                    SetPlayerHealth(walker, 100.0);
                    ResetPlayerWeapons(walker);
                    GivePlayerWeapon(walker, WEAPON_DEAGLE, 100);
                    SetPlayerArmedWeapon(walker, WEAPON_DEAGLE);
                }
            }
            S5bSay(playerid, "[TEST S9E] step 1: MC_Walker stands 5 m north of you, facing you");
            delay = 3000;
        }
        case 2:
        {
            if (npc)
            {
                TellWalker(walker, S5C_NPC_AIM);
                S5bSay(playerid, "[TEST S9E] step 2: MC_Walker (NPC) aims and fires at you: GTA bullets only with lagcompmode 0");
                delay = 12000;
            }
            else if (walker != INVALID_PLAYER_ID)
            {
                SendClientMessage(walker, COLOR_TEST, "[TEST S9E] walker: shoot me now");
                S5bSay(playerid, "[TEST S9E] step 2: MC_Walker shoots you: a real GTA bullet in your game (blood, health down)");
            }
            else
            {
                S5bSay(playerid, "[TEST S9E] step 2: no walker, nobody shoots");
                delay = 1000;
            }
        }
        case 3:
        {
            car = CreateVehicle(560, S9E_X, S9E_CAR_Y, S9E_CAR_Z, 90.0, 1, 1, -1);
            SetPVarInt(playerid, "s9ecar", car);
            PutPlayerInVehicle(playerid, car, 0);
            if (walker != INVALID_PLAYER_ID && !npc)
            {
                SendClientMessage(walker, COLOR_TEST, "[TEST S9E] walker: shoot the car now");
            }
            S5bSay(playerid, "[TEST S9E] step 3: you sit in a Sultan, MC_Walker shoots the car: sparks on the car, its health goes down");
            delay = npc ? 6000 : 5000;
        }
        case 4:
        {
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S9E] step 4: out of the car");
            delay = 2000;
        }
        case 5:
        {
            car = GetPVarInt(playerid, "s9ecar");
            if (car > 0)
            {
                DestroyVehicle(car);
            }
            SetPVarInt(playerid, "s9ecar", 0);
            if (walker != INVALID_PLAYER_ID && !npc)
            {
                ResetPlayerWeapons(walker);
            }
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S9E] done");
            printf("[TEST S9E] done: id %d, all S9e steps sent by the server", playerid);
            SetPVarInt(playerid, "s9e", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9e", step + 1);
    SetTimerEx("TestS9eStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9d tumbukan + drive-by pemandu pemain lain ----
// Langkah 2: MC_Walker hayun kayu besbol (bot CI: mesej "walker: swing the bat now" = "swing"); NPC laptop tak boleh
// menyerang: perlu peranti kedua. Langkah 3: kau tumbuk dia (butang tumbuk; bot CI "swing"). Langkah 5: drive-by kiri
// (butang tembak kiri GTA; bot CI "driveby:left"). Rosak dicetak OnPlayerGiveDamage / OnPlayerTakeDamage (S9b).

#define S9D_X 2500.0
#define S9D_Y -1682.0
#define S9D_Z 13.5
#define S9D_CAR_X 2507.5   // tempat kereta S6c di jalan, arah barat: kiri = selatan (di 2520 tembok menolak Greenwood 5 m)
#define S9D_CAR_Y -1674.0
#define S9D_CAR_Z 13.4

forward TestS9dStep(playerid);

public TestS9dStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s9d"), delay = 3000, car;
    new walker = WalkerId;
    if (walker != INVALID_PLAYER_ID && !IsPlayerConnected(walker))
    {
        walker = INVALID_PLAYER_ID;
    }
    switch (step)
    {
        case 1:
        {
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, S9D_X, S9D_Y, S9D_Z);
            SetPlayerFacingAngle(playerid, 270.0);
            SetPlayerHealth(playerid, 100.0);
            SetPlayerTeam(playerid, NO_TEAM);
            ResetPlayerWeapons(playerid);
            if (walker != INVALID_PLAYER_ID)
            {
                SetPlayerVirtualWorld(walker, 0);
                SetPlayerInterior(walker, 0);
                SetPlayerPos(walker, S9D_X + 1.5, S9D_Y, S9D_Z);
                SetPlayerFacingAngle(walker, 90.0);
                SetPlayerHealth(walker, 100.0);
                SetPlayerTeam(walker, NO_TEAM);
                ResetPlayerWeapons(walker);
                GivePlayerWeapon(walker, WEAPON_BAT, 1);
            }
            S5bSay(playerid, "[TEST S9D] step 1: MC_Walker stands 1.5 m in front of you with a baseball bat");
        }
        case 2:
        {
            if (walker != INVALID_PLAYER_ID)
            {
                SendClientMessage(walker, COLOR_TEST, "[TEST S9D] walker: swing the bat now");
            }
            S5bSay(playerid, "[TEST S9D] step 2: MC_Walker swings the bat at you: you get hurt (your game counts it)");
        }
        case 3:
        {
            S5bSay(playerid, "[TEST S9D] step 3: punch MC_Walker (attack button): he gets hurt in his game");
        }
        case 4:
        {
            car = CreateVehicle(492, S9D_CAR_X, S9D_CAR_Y, S9D_CAR_Z, 90.0, 1, 1, -1);
            SetPVarInt(playerid, "s9dcar", car);
            GivePlayerWeapon(playerid, WEAPON_UZI, 500);
            PutPlayerInVehicle(playerid, car, 0);
            SetPlayerArmedWeapon(playerid, WEAPON_UZI);
            if (walker != INVALID_PLAYER_ID)
            {
                ResetPlayerWeapons(walker);
                SetPlayerPos(walker, S9D_CAR_X, S9D_CAR_Y - 6.0, S9D_Z);
            }
            S5bSay(playerid, "[TEST S9D] step 4: you drive a Greenwood (facing west) with a Micro Uzi, MC_Walker is 6 m to your left");
            delay = 4000;
        }
        case 5:
        {
            S5bSay(playerid, "[TEST S9D] step 5: drive-by to the left: hold the left shoot button (MC_Walker gets hurt)");
            delay = 4000;
        }
        case 6:
        {
            RemovePlayerFromVehicle(playerid);
            S5bSay(playerid, "[TEST S9D] step 6: out of the car");
        }
        case 7:
        {
            car = GetPVarInt(playerid, "s9dcar");
            if (car > 0)
            {
                DestroyVehicle(car);
            }
            SetPVarInt(playerid, "s9dcar", 0);
            ResetPlayerWeapons(playerid);
            delay = 1000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S9D] done");
            printf("[TEST S9D] done: id %d, all S9d steps sent by the server", playerid);
            SetPVarInt(playerid, "s9d", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9d", step + 1);
    SetTimerEx("TestS9dStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9c kill feed (RPC 55 SendDeathMessage) ----
// Client tunjuk baris kill feed (gaya A: 3 baris, hilang 6 s, baris kau merah, ikon fon gtaweap3.ttf dari data).
// Warna ditetapkan supaya CI boleh semak warna nama dalam JSON mcui. Tiada MC_Walker: baris tanpa dia.

forward TestS9cStep(playerid);

public TestS9cStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s9c"), delay = 2500;
    new walker = WalkerId;
    if (walker != INVALID_PLAYER_ID && !IsPlayerConnected(walker))
    {
        walker = INVALID_PLAYER_ID;
    }
    switch (step)
    {
        case 1:
        {
            SetPlayerColor(playerid, 0x3EE6FFFF);
            if (walker != INVALID_PLAYER_ID)
            {
                SetPlayerColor(walker, 0xFF2E4DFF);
            }
            S5bSay(playerid, "[TEST S9C] step 1: colors: you 3EE6FF, MC_Walker FF2E4D (the kill feed uses player colors)");
            delay = 2000;
        }
        case 2:
        {
            SendDeathMessage(walker, playerid, WEAPON_M4);
            S5bSay(playerid, "[TEST S9C] step 2: MC_Walker killed you with an M4: red line (you died), M4 icon");
        }
        case 3:
        {
            SendDeathMessage(playerid, walker == INVALID_PLAYER_ID ? playerid : walker, WEAPON_DEAGLE);
            S5bSay(playerid, "[TEST S9C] step 3: you killed MC_Walker with a Desert Eagle: red line (you killed)");
        }
        case 4:
        {
            SendDeathMessage(INVALID_PLAYER_ID, playerid, 53);
            S5bSay(playerid, "[TEST S9C] step 4: you drowned: line without a killer, skull icon");
        }
        case 5:
        {
            SendDeathMessage(INVALID_PLAYER_ID, playerid, 200);
            if (walker != INVALID_PLAYER_ID)
            {
                SendDeathMessage(INVALID_PLAYER_ID, walker, 201);
            }
            S5bSay(playerid, "[TEST S9C] step 5: join icon (200) for you, leave icon (201) for MC_Walker");
        }
        case 6:
        {
            SendDeathMessageToPlayer(playerid, walker, playerid, WEAPON_SNIPER);
            S5bSay(playerid, "[TEST S9C] step 6: SendDeathMessageToPlayer: only you see MC_Walker sniping you");
        }
        case 7:
        {
            for (new i = 0; i < 3; i++)
            {
                SendDeathMessage(INVALID_PLAYER_ID, INVALID_PLAYER_ID, 0);
            }
            S5bSay(playerid, "[TEST S9C] step 7: 3 empty death messages: the kill feed is cleared");
        }
        case 8:
        {
            SetPlayerHealth(playerid, 0.0);
            S5bSay(playerid, "[TEST S9C] step 8: SetPlayerHealth 0: you die, OnPlayerDeath sends SendDeathMessage");
            delay = 9000;
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S9C] done");
            printf("[TEST S9C] done: id %d, all S9c steps sent by the server", playerid);
            SetPVarInt(playerid, "s9c", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9c", step + 1);
    SetTimerEx("TestS9cStep", delay, false, "i", playerid);
    return 1;
}

// ---- S9b peluru + rosak + friendly fire ----
// MC_Walker 4 m timur, Desert Eagle. Bot CI: "hit" = tembakan kena MC_Walker (206 + GiveDamage; MC_Walker terima
// peluru, rosak, TakeDamage), "miss" = kena dinding (jenis 0), "hurt" = MC_Walker tumbuk kau (TakeDamage). Langkah 4:
// pasukan sama (friendly fire) = OnPlayerGiveDamage / OnPlayerTakeDamage tetap dipanggil macam SA-MP PC, tapi nyawa tak
// turun. Langkah 5: pasukan dibuang, tumbukan kena.

forward TestS9bStep(playerid);

public TestS9bStep(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    new step = GetPVarInt(playerid, "s9b"), delay = 4000;
    new bool:walker = WalkerId != INVALID_PLAYER_ID && IsPlayerConnected(WalkerId);
    switch (step)
    {
        case 1:
        {
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerInterior(playerid, 0);
            SetPlayerPos(playerid, 2500.0, -1682.0, 13.5);
            SetPlayerFacingAngle(playerid, 270.0);
            SetPlayerHealth(playerid, 100.0);
            SetPlayerTeam(playerid, NO_TEAM);
            ResetPlayerWeapons(playerid);
            GivePlayerWeapon(playerid, WEAPON_DEAGLE, 50);
            SetPlayerArmedWeapon(playerid, WEAPON_DEAGLE);
            if (walker)
            {
                SetPlayerVirtualWorld(WalkerId, 0);
                SetPlayerInterior(WalkerId, 0);
                SetPlayerPos(WalkerId, 2504.0, -1682.0, 13.5);
                SetPlayerHealth(WalkerId, 100.0);
                SetPlayerTeam(WalkerId, NO_TEAM);
            }
            S5bSay(playerid, "[TEST S9B] step 1: MC_Walker stands 4 m east of you, you hold a Desert Eagle, no teams");
            delay = 3000;
        }
        case 2:
        {
            S5bSay(playerid, "[TEST S9B] step 2: shoot MC_Walker: bullet sync + GiveDamage, he takes the damage");
        }
        case 3:
        {
            S5bSay(playerid, "[TEST S9B] step 3: shoot a wall: bullet sync hit type 0, no damage");
            delay = 3000;
        }
        case 4:
        {
            SetPlayerTeam(playerid, 3);
            if (walker)
            {
                SetPlayerTeam(WalkerId, 3);
            }
            S5bSay(playerid, "[TEST S9B] step 4: friendly fire: you and MC_Walker in team 3, shoot him + he punches you: no damage");
            delay = 5000;
        }
        case 5:
        {
            SetPlayerTeam(playerid, NO_TEAM);
            if (walker)
            {
                SetPlayerTeam(WalkerId, NO_TEAM);
            }
            S5bSay(playerid, "[TEST S9B] step 5: teams removed: MC_Walker punches you, you take the damage");
        }
        default:
        {
            SendClientMessage(playerid, COLOR_OK, "[TEST S9B] done");
            printf("[TEST S9B] done: id %d, all S9b steps sent by the server", playerid);
            SetPVarInt(playerid, "s9b", 99);
            return 1;
        }
    }
    SetPVarInt(playerid, "s9b", step + 1);
    SetTimerEx("TestS9bStep", delay, false, "i", playerid);
    return 1;
}

// ---- arahan ujian ----

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/s2", true) || !strcmp(cmdtext, "/s3", true))  // urutan yang biasanya mula masa spawn
    {
        new key[8], step;
        key = cmdtext[2] == '2' ? "step" : "s3";
        step = GetPVarInt(playerid, key);
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, key, 1);
        SetTimerEx(cmdtext[2] == '2' ? "TestS2Step" : "TestS3Step", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, cmdtext[2] == '2' ? "[TEST S2] /s2 received: the own player test starts" : "[TEST S3] /s3 received: the other player test starts");
        printf("[TEST %s] sequence started by %s (id %d)", cmdtext[2] == '2' ? "S2" : "S3", cmdtext, playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s4", true))
    {
        new step = GetPVarInt(playerid, "s4");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S4] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s4", 1);
        SetTimerEx("TestS4Step", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S4] /s4 received: the chat test starts");
        printf("[TEST S4] sequence started by /s4 (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s5", true))
    {
        new step = GetPVarInt(playerid, "s5");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S5] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s5", 1);
        SetTimerEx("TestS5Step", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S5] /s5 received: the player state test starts");
        printf("[TEST S5] sequence started by /s5 (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s5b", true))
    {
        new step = GetPVarInt(playerid, "s5b");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S5B] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s5b", 1);
        SetTimerEx("TestS5bStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S5B] /s5b received: the special action test starts");
        printf("[TEST S5B] sequence started by /s5b (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s5c", true))
    {
        new step = GetPVarInt(playerid, "s5c");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S5C] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s5c", 1);
        S5cWatch = true;
        S5cAimMode[playerid] = 0;
        S5cTarget[playerid] = 0;
        SetTimerEx("TestS5cStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S5C] /s5c received: the aim + weapon test starts");
        printf("[TEST S5C] sequence started by /s5c (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s6", true))
    {
        new step = GetPVarInt(playerid, "s6");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S6] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s6", 1);
        SetTimerEx("TestS6Step", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S6] /s6 received: the vehicle test starts");
        printf("[TEST S6] sequence started by /s6 (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s6b", true))
    {
        new step = GetPVarInt(playerid, "s6b");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S6B] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s6b", 1);
        SetTimerEx("TestS6bStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S6B] /s6b received: the other player in a vehicle test starts");
        printf("[TEST S6B] sequence started by /s6b (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s6c", true))
    {
        new step = GetPVarInt(playerid, "s6c");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S6C] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s6c", 1);
        SetTimerEx("TestS6cStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S6C] /s6c received: the passenger seat test starts");
        printf("[TEST S6C] sequence started by /s6c (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s7", true))
    {
        new step = GetPVarInt(playerid, "s7");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S7] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s7", 1);
        SetTimerEx("TestS7Step", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S7] /s7 received: the vehicle state test starts");
        printf("[TEST S7] sequence started by /s7 (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s7b", true))
    {
        new step = GetPVarInt(playerid, "s7b");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S7B] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s7b", 1);
        SetTimerEx("TestS7bStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S7B] /s7b received: the trailer + unoccupied sync test starts");
        printf("[TEST S7B] sequence started by /s7b (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s8", true))
    {
        new step = GetPVarInt(playerid, "s8");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S8] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s8", 1);
        SetTimerEx("TestS8Step", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S8] /s8 received: the vehicle mods + mod shop test starts");
        printf("[TEST S8] sequence started by /s8 (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s8b", true))
    {
        new step = GetPVarInt(playerid, "s8b");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S8B] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s8b", 1);
        SetTimerEx("TestS8bStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S8B] /s8b received: the cuffed passenger test starts");
        printf("[TEST S8B] sequence started by /s8b (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s8c", true))
    {
        new step = GetPVarInt(playerid, "s8c");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S8C] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s8c", 1);
        SetTimerEx("TestS8cStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S8C] /s8c received: the vehicle surfing test starts");
        printf("[TEST S8C] sequence started by /s8c (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s8d", true))
    {
        new step = GetPVarInt(playerid, "s8d");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S8D] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s8d", 1);
        SetTimerEx("TestS8dStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S8D] /s8d received: the passenger drive-by test starts");
        printf("[TEST S8D] sequence started by /s8d (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s8e", true))
    {
        new step = GetPVarInt(playerid, "s8e");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S8E] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s8e", 1);
        SetTimerEx("TestS8eStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S8E] /s8e received: the train test starts");
        printf("[TEST S8E] sequence started by /s8e (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9a", true))
    {
        new step = GetPVarInt(playerid, "s9a");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9A] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9a", 1);
        SetTimerEx("TestS9aStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9A] /s9a received: the death + explosion test starts");
        printf("[TEST S9A] sequence started by /s9a (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9b", true))
    {
        new step = GetPVarInt(playerid, "s9b");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9B] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9b", 1);
        SetTimerEx("TestS9bStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9B] /s9b received: the bullet + damage test starts");
        printf("[TEST S9B] sequence started by /s9b (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s11b", true))
    {
        if (GetPVarInt(playerid, "s11b") > 0)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11B] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S11B] /s11b received: the textdraw test starts");
        printf("[TEST S11B] sequence started by /s11b (id %d)", playerid);
        SetPVarInt(playerid, "s11b", 1);
        SetTimerEx("TestS11bStep", 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s15", true))
    {
        new now = GetPVarInt(playerid, "s15");
        if (now > 0 && now < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S15] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S15] /s15 received: the gang zone, 3D label and world bounds test starts");
        printf("[TEST S15] sequence started by /s15 (id %d)", playerid);
        S15Go(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/s18", true))
    {
        new now = GetPVarInt(playerid, "s18");
        if (now > 0 && now < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S18] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S18] /s18 received: the actor and menu test starts");
        printf("[TEST S18] sequence started by /s18 (id %d)", playerid);
        S18Go(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/s20", true))
    {
        new now = GetPVarInt(playerid, "s20");
        if (now > 0 && now < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S20] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S20] /s20 received: the settings and F4 test starts");
        printf("[TEST S20] sequence started by /s20 (id %d)", playerid);
        S20Go(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/s19radio", true))
    {
        printf("[TEST S19] https radio test started by /s19radio (id %d)", playerid);
        TestS19Radio(playerid, 1);
        return 1;
    }
    if (!strcmp(cmdtext, "/s19", true))
    {
        new now = GetPVarInt(playerid, "s19");
        if (now > 0 && now < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S19] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S19] /s19 received: the client command and https test starts");
        printf("[TEST S19] sequence started by /s19 (id %d)", playerid);
        S19Go(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/s17radio", true))
    {
        printf("[TEST S17] radio test started by /s17radio (id %d)", playerid);
        TestS17Radio(playerid, 1);
        return 1;
    }
    if (!strcmp(cmdtext, "/s17 stop", true))
    {
        StopAudioStreamForPlayer(playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s17 ", true, 5) && cmdtext[5])
    {
        PlayAudioStreamForPlayer(playerid, cmdtext[5]);
        SendClientMessage(playerid, COLOR_OK, "[TEST S17] your address was sent, /s17 stop = silence");
        return 1;
    }
    if (!strcmp(cmdtext, "/s17", true))
    {
        new now = GetPVarInt(playerid, "s17");
        if (now > 0 && now < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S17] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S17] /s17 received: the sound and audio stream test starts");
        printf("[TEST S17] sequence started by /s17 (id %d)", playerid);
        S17Go(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/s16", true))
    {
        new now = GetPVarInt(playerid, "s16");
        if (now > 0 && now < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S16] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S16] /s16 received: the camera and spectate test starts");
        printf("[TEST S16] sequence started by /s16 (id %d)", playerid);
        S16Go(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/s14", true))
    {
        new now = GetPVarInt(playerid, "s14");
        if (now > 0 && now < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S14] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S14] /s14 received: the pickup, checkpoint and map test starts");
        printf("[TEST S14] sequence started by /s14 (id %d)", playerid);
        S14Go(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/s13", true))
    {
        new now = GetPVarInt(playerid, "s13");
        if (now > 0 && now < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S13] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S13] /s13 received: the object editor test starts");
        printf("[TEST S13] sequence started by /s13 (id %d)", playerid);
        S13Go(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/s12f", true))
    {
        if (GetPVarInt(playerid, "s12f") > 0)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S12F] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S12F] /s12f received: the removed building + draw distance test starts");
        printf("[TEST S12F] sequence started by /s12f (id %d)", playerid);
        SetPVarInt(playerid, "s12f", 1);
        SetTimerEx("TestS12fStep", 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s12e", true))
    {
        if (GetPVarInt(playerid, "s12e") > 0)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S12E] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S12E] /s12e received: the material text test starts");
        printf("[TEST S12E] sequence started by /s12e (id %d)", playerid);
        SetPVarInt(playerid, "s12e", 1);
        SetTimerEx("TestS12eStep", 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s12d", true))
    {
        if (GetPVarInt(playerid, "s12d") > 0)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S12D] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S12D] /s12d received: the object material test starts");
        printf("[TEST S12D] sequence started by /s12d (id %d)", playerid);
        SetPVarInt(playerid, "s12d", 1);
        SetTimerEx("TestS12dStep", 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s12c", true))
    {
        if (GetPVarInt(playerid, "s12c") > 0)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S12C] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S12C] /s12c received: the bone attached object test starts");
        printf("[TEST S12C] sequence started by /s12c (id %d)", playerid);
        SetPVarInt(playerid, "s12c", 1);
        SetTimerEx("TestS12cStep", 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s12b", true))
    {
        if (GetPVarInt(playerid, "s12b") > 0)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S12B] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S12B] /s12b received: the attached object + object surfing test starts");
        printf("[TEST S12B] sequence started by /s12b (id %d)", playerid);
        S12bSurfSeen = 0;
        SetPVarInt(playerid, "s12b", 1);
        SetTimerEx("TestS12bStep", 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s12a", true))
    {
        if (GetPVarInt(playerid, "s12a") > 0)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S12A] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S12A] /s12a received: the object test starts");
        printf("[TEST S12A] sequence started by /s12a (id %d)", playerid);
        for (new i = 0; i < 4; i++)
        {
            S12aObj[playerid][i] = INVALID_OBJECT_ID;
        }
        SetPVarInt(playerid, "s12a", 1);
        SetTimerEx("TestS12aStep", 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s11d", true))
    {
        if (GetPVarInt(playerid, "s11d") > 0)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11D] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S11D] /s11d received: the model preview test starts");
        printf("[TEST S11D] sequence started by /s11d (id %d)", playerid);
        SetPVarInt(playerid, "s11d", 1);
        SetTimerEx("TestS11dStep", 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s11c", true))
    {
        new now = GetPVarInt(playerid, "s11c");
        if (now > 0 && now < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11C] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S11C] /s11c received: the textdraw select test starts");
        printf("[TEST S11C] sequence started by /s11c (id %d)", playerid);
        S11cGo(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/s11a", true))
    {
        if (GetPVarInt(playerid, "s11a") > 0)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S11A] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S11A] /s11a received: game text, time, clock, weather, widescreen test starts");
        printf("[TEST S11A] sequence started by /s11a (id %d)", playerid);
        SetPVarInt(playerid, "s11a", 1);
        SetTimerEx("TestS11aStep", 1000, false, "i", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s10", true))
    {
        new step = GetPVarInt(playerid, "s10");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S10] already running, wait for done");
            return 1;
        }
        SendClientMessage(playerid, COLOR_OK, "[TEST S10] /s10 received: the dialog + player list test starts");
        printf("[TEST S10] sequence started by /s10 (id %d)", playerid);
        S10Go(playerid, 1, 1000);
        return 1;
    }
    if (!strcmp(cmdtext, "/ghost", true))
    {
        new bool:on = GetPVarInt(playerid, "ghost") == 0;
        if (!S9lGhost(playerid, on))
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9L] this server has no ghost mode (open.mp only)");
            return 1;
        }
        SetPVarInt(playerid, "ghost", on);
        SendClientMessage(playerid, COLOR_OK, on ? ("[TEST S9L] ghost mode ON: others walk and drive through you") : ("[TEST S9L] ghost mode OFF"));
        return 1;
    }
    if (!strcmp(cmdtext, "/s9l", true))
    {
        new step = GetPVarInt(playerid, "s9l");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9L] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9l", 1);
        SetTimerEx("TestS9lStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9L] /s9l received: the ghost mode test starts");
        printf("[TEST S9L] sequence started by /s9l (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9k", true))
    {
        new step = GetPVarInt(playerid, "s9k");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9K] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9k", 1);
        SetTimerEx("TestS9kStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9K] /s9k received: the server settings + carjack test starts");
        printf("[TEST S9K] sequence started by /s9k (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9j", true))
    {
        new step = GetPVarInt(playerid, "s9j");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9J] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9j", 1);
        SetTimerEx("TestS9jStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9J] /s9j received: the hydraulics test starts");
        printf("[TEST S9J] sequence started by /s9j (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9i", true))
    {
        new step = GetPVarInt(playerid, "s9i");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9I] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9i", 1);
        SetTimerEx("TestS9iStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9I] /s9i received: the parachute + Hydra nozzles + nitro test starts");
        printf("[TEST S9I] sequence started by /s9i (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9h", true))
    {
        new step = GetPVarInt(playerid, "s9h");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9H] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9h", 1);
        SetTimerEx("TestS9hStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9H] /s9h received: the turret test starts");
        printf("[TEST S9H] sequence started by /s9h (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9g", true))
    {
        new step = GetPVarInt(playerid, "s9g");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9G] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9g", 1);
        SetTimerEx("TestS9gStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9G] /s9g received: the air vehicle weapons test starts");
        printf("[TEST S9G] sequence started by /s9g (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9f", true))
    {
        new step = GetPVarInt(playerid, "s9f");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9F] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9f", 1);
        SetTimerEx("TestS9fStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9F] /s9f received: the projectile + flamethrower test starts");
        printf("[TEST S9F] sequence started by /s9f (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9e", true))
    {
        new step = GetPVarInt(playerid, "s9e");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9E] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9e", 1);
        SetPVarInt(playerid, "s9ecar", 0);
        SetTimerEx("TestS9eStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9E] /s9e received: the GTA bullet test starts");
        printf("[TEST S9E] sequence started by /s9e (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9d", true))
    {
        new step = GetPVarInt(playerid, "s9d");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9D] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9d", 1);
        SetPVarInt(playerid, "s9dkeys", 0);
        SetTimerEx("TestS9dStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9D] /s9d received: the melee + driver drive-by test starts");
        printf("[TEST S9D] sequence started by /s9d (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/s9c", true))
    {
        new step = GetPVarInt(playerid, "s9c");
        if (step > 0 && step < 99)
        {
            SendClientMessage(playerid, COLOR_TEST, "[TEST S9C] already running, wait for done");
            return 1;
        }
        SetPVarInt(playerid, "s9c", 1);
        SetTimerEx("TestS9cStep", 1000, false, "i", playerid);
        SendClientMessage(playerid, COLOR_OK, "[TEST S9C] /s9c received: the kill feed test starts");
        printf("[TEST S9C] sequence started by /s9c (id %d)", playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/pos", true))
    {
        new Float:x, Float:y, Float:z, message[96];
        GetPlayerPos(playerid, x, y, z);
        format(message, sizeof message, "[TEST] position: %.2f %.2f %.2f", x, y, z);
        SendClientMessage(playerid, COLOR_TEST, message);
        return 1;
    }
    return 0;
}
