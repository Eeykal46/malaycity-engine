# S14d + semakan semula S0 sampai S14 (22 + 23 Dis 2026)

User minta: check semua dari awal sampai sekarang, cari apa yang kurang / salah, baiki semua, baru S15. Senarai penuh
masalah + pembetulan: `docs/AUDIT_S0_S14.md`. Pintu baru: #54 sampai #137 (`source/doors/README.md`).

Tak ada arahan ujian baru. Semua benda ni nampak masa main biasa, jadi guna jadual bawah masa ujian akhir di server awam
yang besar (satu bahagian setiap kali).

## 1. Dunia GTA yang patut kosong

| Buat | Patut jadi | Kalau salah |
|---|---|---|
| Jalan keliling Los Santos seminit | Tiada kereta, orang, kapal terbang atau keretapi GTA. Hanya benda server | Tangkap gambar + `log.txt` |
| Masuk kedai / rumah | Tiada orang GTA di dalam | sama |
| Naik teksi, ambulans, Enforcer; naik + turun kereta polis dan Caddy | Duit, nyawa, armor dan senjata **tak berubah** | Tulis nama kereta |
| Mati | Tiada tulisan "Wasted", skrin tak gelap, peta tak dimuat semula (tak tersekat) | |
| Berdiri lama tak bergerak | Watak tak buat animasi bosan, nyawa tak turun sebab lapar | |

## 2. Tembak dan jalan

| Buat | Patut jadi |
|---|---|
| Tembak pemain lain di server yang ada PvP | Nyawa dia turun, `log.txt` ada `RPC 115 sent` |
| Bidik sambil gerak kayu bedik | Watak berjalan sambil bidik (dulu tak bergerak langsung) |
| Tembak dinding dari dekat dan jauh | Peluru kena di tengah crosshair |
| Tembak sampai peluru habis | Peluru terakhir pun ada api di muncung |
| Tengok nyawa penuh | 100, bukan 125; bar penuh |
| Pusing kamera masa berdiri / dalam kereta | Kepala watak ikut kamera. `/headmove` = mati / hidup |
| Ketik dua kali kayu gerak (cangkung) | Kawan di PC nampak kau cangkung / bangun |
| Server main animasi pada kau (duduk, tari, cedera) | Butang lari + tumbuk masih ada; tekan = server terima SPACE / klik (berhenti animasi kalau server sokong) |
| Mati di server yang log masuk guna dialog | Terus hidup semula, tiada skrin pilih kelas |
| Tukar skin (server tanpa gaya CJ) | Cara jalan ikut skin (perempuan, orang tua, gemuk) |
| Tembak orang rapat-rapat (kurang 1 m), tikam dengan katana | Rosak biasa, bukan mati terus |
| Tembak badan kereta (Deagle, M4) | Tayar tak pecah kecuali kena tayar |

## 3. Pemain lain

| Tengok | Patut jadi |
|---|---|
| Dia lompat, jatuh, terjun payung | Bergerak licin, tak tersentak setiap 3 m |
| Dia panjat pagar / tembok | Tangan pegang tepi, dia naik (dulu "terbang" dengan animasi jatuh) |
| Dia masuk laut, berenang laju, menyelam, naik ke jeti | Berenang macam kau, badan condong masa menyelam, boleh naik ke jeti. **Tak mati lemas di skrin kau** |
| Dia lompat sambil lari | Mendarat ringan dan terus lari |
| Dia tumbuk: ketik, ketik laju, sambil lari, tendang orang yang jatuh, gaya khas, tangkis, gergaji ditahan | Gerak sama macam di skrin dia |
| Dia tikam kau dari belakang dengan pisau (bidik + tembak) | Animasi sembelih, kau mati |
| Dia menembak sampai habis klip | Dia berhenti, animasi + bunyi isi semula, baru sambung. Tiada api muncung semasa isi semula |
| Kau tembak dia dengan shotgun / Deagle | Dia tersentak tapi tak jatuh |
| Kereta sentuh dia perlahan | Dia tak terpelanting |
| Kau bakar dia (molotov) | Api padam lebih kurang 2 saat, atau bila dia masuk air |
| Dia sakit / kena langgar | Suara ikut skin (perempuan = suara perempuan) |
| Talian dia putus-putus | Dia berdiri diam, bukan berjalan di tempat |
| Dia lalu depan kereta / kena tembakan orang | Tak lari atau elak sendiri |
| Dia pusing kamera | Kepala dia menoleh |
| Dia pandu kapal terbang, heli, bot | Baling-baling berpusing (heli: mula perlahan, ada habuk), ada bunyi enjin, roda kapal terbang naik / turun |
| Dia tekan hon | Kau dengar |
| Heli dia terbakar | Terbakar sahaja di udara, meletup bila terhempas |
| Kereta dia dari jauh (lebih 30 m) | Nampak orang di dalam; tangan dia ikut stereng |
| Dia guna forklift, lori tunda, jentolak, dumper | Garpu / cangkuk / bilah bergerak |
| Dia tarik treler | Treler tak tercabut sendiri |
| Dia naik motosikal | Badan motosikal condong masa membelok |
| Bot server (NPC, contoh pemandu bas) | Tiada nama atas kepala, kereta dia tak boleh dirampas |

## 4. Kenderaan

| Buat | Patut jadi |
|---|---|
| Pergi tempat letak kereta yang dibina server (objek) | Kereta duduk atas lantai, tak jatuh tembus |
| Server yang guna `/engine`: matikan enjin, tekan pecut + undur (kereta, motosikal, bot, heli) | Tak bergerak |
| Turun kereta atas jambatan / bumbung objek server | Kau berdiri atas objek, tak jatuh ke bawah |
| Bawa keretapi laju di selekoh | Tak terkeluar landasan |
| Pay 'n' Spray dengan mana-mana kenderaan | Diterima |
| Langgar BMX yang terbakar | Tiada api pada basikal |
| Musnahkan kereta yang kau pandu | Server hidupkan semula ikut masa dia (`RPC 136 sent`) |
| Server yang bagi "kebal" (admin duty, zon selamat, kereta kebal) | Nyawa kau / kereta tak turun |

## 5. Peta dan lukisan

| Tengok | Patut jadi |
|---|---|
| Peta server padat (ribuan objek) 10 minit | Tiada crash, objek tak hilang timbul |
| Peta objek waktu siang | Tiada tompok gelap berselang-seli |
| Pulau server jauh di laut (lebih 3000 m) | Objek, kereta dan pemain ada |
| Papan tanda / skrin bergerak | Gambar bergerak, bukan hitam |
| Lampu isyarat dengan kawan | Warna sama di dua telefon |
| Cuaca khas server (langit merah / hijau) | Warna langit berubah, bukan crash |
| Papan teks server | Huruf sebesar di PC, latar warna penuh |

## 6. Teks dan UI

| Tengok | Patut jadi |
|---|---|
| Panel maklumat server yang panjang | Teks penuh, tiada crash |
| Nama / gelembung chat dengan huruf é ç ñ ü | Huruf betul, bukan kotak |
| Chat server dengan nama butang (`~k~`) | Nama butang dalam kurungan |
| Minum banyak (mabuk teruk) | Kamera goyang, HUD + radar hilang sampai kurang mabuk |
| Server kata "tak boleh pilih kelas lagi" (belum log masuk) | Butang `<` `SPAWN` `>` tak buat apa-apa sampai server benarkan (macam PC) |
| Server mula semula (`gmx`) atau sambungan putus | Duit jadi 0 dulu, kemudian ikut server |

## Log telefon

- Mula app: `streaming memory 50 MB -> N MB`, `pool VehicleStruct 50 -> 512`, `render queue 1024 KB -> 16 MB`,
  `single player disabled: ...` (sekali setiap fungsi yang GTA cuba jalankan).
- Pemain lain: `remote player N: reloads weapon W`, `remote player N: knife kill from behind on me`,
  `remote player N: melee with weapon W`.
- Masa main: `RPC 115 sent` (kena / tembak orang), `vehicle N ...: RPC 136 sent` (hanya kereta yang kita pandu terakhir),
  `class selection button ignored: the server has not allowed class N`, `money N -> 0, armour 0 (server restarting or
  connection closed)`, `drunk level N: GTA HUD and radar hidden`.

## CI

- "Offline checks" (tanpa server) kini empat program; yang baru `tools/audit_check/audit_check.cpp` (26 semakan: baris chat,
  nametag bot, gelembung, huruf cp1252, objek dilekat tanpa ikut putaran, bahan model 0 / -1, teks bahan, HUD mabuk,
  kekunci cangkung, nyawa kebal, `/headmove`).
- Job baru `fuzz` (`tools/fuzz_check`): paket sah setiap jenis + 3 minit rawak ke teras, 1 minit datagram rawak ke RakNet, semua
  mesej ujian ke mcui sebenar dalam Chrome.
- Ujian penuh dengan server open.mp: semua fasa S1 sampai S14 seperti biasa, beberapa jangkaan ditukar sebab perangai kini
  betul (contoh RPC 136 hanya dari pemandu terakhir, RPC 115 untuk kawan sepasukan, piksel teks bahan).
- Yang CI **tak boleh** sahkan (game sebenar, telefon sahaja): semua jadual di atas kecuali baris RPC. Kod game disemak
  dengan compile arm64 + bacaan source GTA.

**Keputusan CI (23 Dis 2026):** lulus semua pada `8c87988`. SA-MP test 51141917676 (1185 semakan lulus, 0 gagal; job `fuzz` lulus),
satu fasa s14 dengan pengesan memori 51141120611 (address) dan 51141935061 (thread, 0 amaran), iOS 51141917620 (unit gagal
0, IPA 17583192052, dSYM 17581404707), PAWN 51077703936. GitHub kekurangan Mac malam tu: dua build iOS dibatalkan sebelum
mula, bukan sebab kod.

## Fungsi ikut platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| S14d sisa seorang pemain (pintu #54-#68) | siap (CI 8c87988), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
| Semakan semula S0-S14 (pintu #69-#137 + `engine_limits_gta`, `frame_rate_gta`, `engine_gta`, `ground_gta`, `head_look_gta`, `weather_gta`, `remote_driver_gta`, `remote_body_gta`) | siap (CI 8c87988), tunggu uji akhir | belum build (kod + pintu sama) | belum (F6) |
