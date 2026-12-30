# source/: kod MALAYCITY

Peraturan wajib: `docs/PELAN_FASA.md` bahagian "Peraturan SA-MP" (tiada hook, tiada alamat/offset libGTASA, `game/` tak
diubah, kod SA-MP tak dicampur dengan fail GTA).

- `samp/`: client SA-MP, sama untuk semua platform (`samp/README.md`). Fasa: `docs/SAMP_FASA.md`, senarai item:
  `docs/SENARAI_SAMP.md`.
  - `samp/core/`: teras (suis, log, fail `SAMP/`, UI; nanti RakNet, RPC, pemain/kenderaan/objek). Logik dari client
    Android (`MALAYCITY_FULL/mobile`), ditulis semula **tanpa alamat memori atau hook**. **Tiada kod GTA di sini.**
  - `samp/game_mobile/`: jambatan ke GTA. Panggil fungsi GTA terus ikut nama (contoh `CPed::SetPosition`), tanpa
    alamat. `ScriptCommand` lewat `CRunningScript`.
  - `samp/test/`: panduan uji setiap fasa + skrip PAWN gamemode ujian.
- `controls/`: kawalan PC, papan kekunci + tetikus macam GTA SA PC (`controls/README.md`). Dibina untuk PC sahaja, bukan SA-MP.
- `ui/mcui/`: UI HTML dalam game dari app Android lama (WebView lutsinar; `ui/README.md`). `ui/launcher/`: HTML launcher. Satu salinan
  untuk iOS, Android dan PC.
- `doors/`: fail `.patch` kecil, satu untuk setiap tempat GTA perlu panggil kita (frame, ped update, HUD, input). Satu
  baris panggilan sahaja setiap pintu. Ditampal ke **salinan** source masa build; `game/` asal tak berubah. Patch yang
  gagal tampal akan hentikan build (tak senyap). Senarai semua pintu: `doors/README.md`.

Server SA-MP (host, port, kata laluan, versi) datang dari launcher dalam memori: `mc_launcher_*`
(`platform/shared/include/mc_launcher.h`), bukan dari fail.
