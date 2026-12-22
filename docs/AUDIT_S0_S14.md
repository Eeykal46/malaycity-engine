# Semakan semula S0 sampai S14 (22 Dis 2026)

Semua kod SA-MP dari S0 dibaca semula dan dibanding dengan: SA-MP PC 0.3.7 (nota bongkar `ghosty2004/sa-engine`, 384 tampalan
GTA), source R5 (`dashr9230`), client Android MALAYCITY lama (81 ujian telefon), open.mp, dan source GTA 2.10 sendiri.
Kolum **Baiki** = apa yang dibuat. Semua belum diuji di telefon (ujian sekali bila semua fasa siap).

## Besar (nampak jelas masa main)

| Masalah | Kesan | Baiki |
|---|---|---|
| Ped pemain lain diberi bendera kalis rosak | Kita tembak / tumbuk orang, `OnPlayerGiveDamage` **tak pernah** dihantar (GTA pulang sebelum pintu #38). CI tak nampak sebab game palsu panggil pintu terus | Bendera dibuang; nyawa ped dia tetap ikut server (pintu #38 pulang 1) |
| Pemain lain tak melompat / memanjat | Ped meluncur atas tanah masa dia lompat | `KEY_JUMP` baru ditekan = lompat GTA sebenar (`CTaskComplexJump`) |
| Pemain lain jatuh, payung terjun, berenang | Ped tersentak setiap 3 m | Laju ikut sync di udara + dalam air |
| Ped pemain lain ada akal GTA | Lari dari tembakan, elak kereta, jalan keliling dinding, lawan kedudukan server | Otak kosong + pintu `CEventGroup::Add` |
| Skil senjata pemain sendiri 0 | Tembak perlahan, peluru berserak, tiada pistol berkembar | Semua stat ditahan macam SA-MP (skil 1000 lalai / ikut `SetPlayerSkillLevel`) |
| Nyawa penuh 125 | Hidup semula dan pickup hati beri 125 HP (server anggap curang), bar HUD 80% | Pintu `CPlayerInfo::Process`: 100 |
| Memori model 50 MB, 1500 entiti | Objek server + kenderaan hilang timbul, tersekat | Ikut RAM telefon (128 sampai 512 MB), 12000 entiti |
| Pool `VehicleStruct` 50 | Lebih 50 jenis kenderaan dimuat = crash | 512 |
| Senarai lukis 1000 tanpa semak had, penimbal lukis 1 MB | Peta server padat = memori rosak / crash rawak | 20000 entiti, 16 MB |

## Sederhana dan kecil

| Masalah | Baiki |
|---|---|
| Semua skin jalan macam CJ walau server tak guna `UsePlayerPedAnims` | Gaya jalan ikut skin (pintu `ProcessAnimGroups`) |
| Skrin gelap bila mati | `CCamera::Fade` mati lepas spawn pertama (sama PC) |
| Peta dimuat semula setiap kali mati (tersekat) | `DeleteRwObjectsAfterDeath` mati (sama PC) |
| Tukar skin masa animasi main: penunjuk animasi berjuntai | Animasi dipindah ke model baru (cara GTA) |
| `TogglePlayerControllable(1)` tak bersihkan animasi | Task dibersihkan (sama PC) |
| `SetPlayerArmedWeapon` dalam kenderaan tiada kesan | Ditukar terus (sama PC, untuk halang drive-by) |
| Spawn / mati: aksi khas, gari dan mabuk kekal | Dibersihkan (sama PC) |
| Memandu mabuk tiada kesan | Stereng goyang bila tahap > 2000 |
| Pilih kelas bermula walau dialog log masuk terbuka | Tunggu dialog dijawab |
| Butang SPAWN ditekan dua kali = dua permintaan | Sekali sampai server jawab (3 saat) |
| Paket diterima 30 kali sesaat | Setiap frame |
| `ApplyAnimation` pustaka SEX | Diabai (sama PC) |
| `SetPlayerName` gagal tukar nama pemain lain | Hanya bila server kata berjaya |
| Pool task 1524 / event 456 | 6000 / 1000 (ped pemain lain guna task GTA penuh) |
| Senarai lut sinar 200 | 1000 (kaca / pagar tak hilang) |

## Sisa GTA seorang pemain yang dimatikan (S14d)

Trafik + keretapi rawak + kapal terbang + ambulans / bomba, kereta parkir peta, pejalan kaki, orang dalam kedai / rumah,
hadiah kenderaan khas (shotgun polis, duit teksi, armor Enforcer, kayu golf), kotak bantuan GTA, tulisan "Wasted", lapar,
animasi bosan, bunyi tembakan jauh Los Santos, cheat papan kekunci. Duit $100 kekal (sama PC).
