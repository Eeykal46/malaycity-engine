# Panduan pengesan crash (16 Dis 2026)

User 16 Dis: semua fasa dibuat dulu, uji telefon sekali bila semua siap (server besar). Jadi bila app crash (tertutup
sendiri), app mesti tunjuk **di mana** crash. Ini caranya.

## Apa yang ditulis

Setiap kali app crash, dua tempat ditulis serentak:
- `Documents/crash.txt` (app Files > MalayCity > `crash.txt`): **tak dipadam** bila app dibuka semula. Setiap crash
  ditambah di hujung (lebih 512 KB = disimpan sebagai `crash_old.txt` masa app dibuka).
- `log.txt` (hujung fail). Bila app dibuka semula, log tu jadi `log_previous.txt`; lima run terakhir disimpan
  (`log_previous_2.txt` ... `log_previous_5.txt`, yang paling lama nombor paling besar).

Isi satu crash:
- Baris `*** CRASH SIGSEGV (11), address 0x..., ... after the app started (masa), build N, iPhone...`: jenis crash,
  bila, nombor build (= run CI iOS, untuk cari kod yang sama).
- `pc / lr / sp`: alamat CPU masa crash.
- `functions, newest first`: senarai fungsi (paling atas = tempat crash). Nama C++ bercampur (contoh
  `_ZN8CVehicle14ProcessControlEv` = `CVehicle::ProcessControl()`), Claude baca.
- `--- SA-MP at the crash`: fasa, keadaan rangkaian, id kau, dah spawn atau belum, bilangan pemain dalam strim,
  **`running:`** = bahagian SA-MP yang sedang jalan (contoh `remote players: peds follow sync (S3, S5, S6b, S8c)`;
  `GTA game process (after the SA-MP frame)` = crash dalam GTA sendiri), 48 RPC / paket terakhir dari server (contoh
  `-0.020 RPC 164 WorldVehicleAdd`), 12 baris log SA-MP terakhir.

Log permulaan (`log.txt`) ada baris `crash reports: function names exact` (nama fungsi tepat) atau `... NOT exact`
(hantar nombor build).

## Bila crash, hantar

1. Buka folder data: iPhone = app Files > On My iPhone > MalayCity. Android = app Files (atau "Fail Saya") > menu tepi > MALAYCITY.
2. Hantar `crash.txt` + `log_previous.txt` (kalau app dah dibuka semula) atau `log.txt` (kalau belum).
3. Tulis apa kau buat sebelum crash (contoh "taip /s8c langkah 6, pandu Sultan").

## Platform

| Fungsi | iOS | Android 32/64 | PC |
|---|---|---|---|
| Jejak SA-MP (`source/samp/core/crash_trace.cpp`: RPC / paket / peringkat bingkai / log) | siap | siap (kod sama) | siap (kod sama) |
| Pengendali crash + `crash.txt` (`platform/shared/system/mc_log.c`) | siap | siap (kod sama; jejak fungsi `platform/android/cpp/mc_android_crash.c`) | siap (`platform/pc/cpp/mc_pc_crash.c`; folder `data` sebelah `malaycity.exe`) |
| Crash Java (launcher, WebView) dalam `crash.txt` | tiada Java | siap (`Engine.catchJavaCrashes`) | tiada Java |
| Game beku 15 saat: apa setiap thread sedang buat, dalam `log.txt` (`*** FROZEN`) | belum | belum | siap |

PC: `python3 tools/ci/pc_symbolize.py <crash.txt atau log.txt> <malaycity.exe dari artifact MALAYCITY-pc-x64-symbols atau -x86-symbols> <llvm-symbolizer> --frames` = fungsi + fail:baris.
Setiap platform (30 Dis 2026): baris `[SAMP] you are at x y z, interior n, health h, on foot / in vehicle model m` setiap 5 saat bila bergerak.

CI (`samp_test`): laporan dijana sekali 2 s lepas tersambung, semakan `crash report: ... RPC 139 InitGame`.
CI 54871be: PAWN + SA-MP test lulus (laporan dalam log Test_D); build iOS run 49826277653 dibatal GitHub sebelum
mana-mana langkah jalan (tiada runner macOS), dibina semula dengan commit seterusnya.
