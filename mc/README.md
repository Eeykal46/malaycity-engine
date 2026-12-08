# mc/: kod MALAYCITY

- `samp/core/`: client SA-MP (RakNet, rangkaian, RPC, pemain/kenderaan/objek). Disalin dari client Android, **tanpa alamat memori atau hook**. (F5)
- `samp/game_mobile/`: jambatan ke GTA. Panggil fungsi GTA terus ikut nama (contoh `CPed::SetModelIndex`). (F5)
- `pintu/`: fail `.patch` kecil, satu untuk setiap tempat GTA perlu panggil kita (frame, ped update, HUD, input). Ditampal ke **salinan** source masa build; `game/` asal tak berubah. Patch yang gagal tampal akan hentikan build (tak senyap).
