// C/C++, source/samp/include/mc_samp.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Antara muka client SA-MP (source/samp) untuk lapisan platform. Pintu GTA (source/doors/*.patch) guna source/doors/mc_doors.h.
// Fungsi "disediakan platform" ditulis sekali untuk setiap platform (iOS: platform/ios/platform/mc_ios_system.c,
// SDL_ios.cpp, MCUiOverlay.swift; Android: platform/android/cpp/mc_android_system.c, mc_android_jni.cpp, SDL_android.cpp).
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Fasa kod SA-MP sekarang (docs/SAMP_FASA.md), untuk log dan teks status.
#define MC_SAMP_PHASE "S20"

// Dipanggil platform sekali, selepas launcher (MAIN) dan sebelum enjin GTA mula: aktif = suis SA-MP dalam tetapan
// launcher (1 ON, 0 OFF = GTA asal tanpa SA-MP, untuk asingkan bug), nama = nama pemain dari launcher.
void mc_samp_setup(int active, const char *name);

// 1 kalau SA-MP ON untuk run ni. Tetap dari mc_samp_setup sampai app ditutup.
int mc_samp_active(void);

// Server SA-MP (S1): dipanggil platform sekali selepas mc_samp_setup, sebelum enjin GTA mula. host boleh IP atau nama
// domain (DNS dalam thread latar), versi = versi client dalam ClientJoin ("0.3.7"). Tak dipanggil / host kosong: tiada
// sambungan (kad mcui "belum ada server"). Sambungan berlaku dalam thread game (pintu setiap frame).
void mc_samp_server(const char *host, int port, const char *password, const char *version);

// S20: alamat server yang user taip dalam launcher ("203.0.113.10:7777", "play.example.com", "samp://..."; port lalai 7777).
// 1 = alamat sah, sambungan dibuat macam mc_samp_server; 0 = kosong atau bukan alamat (tiada apa berlaku).
int mc_samp_server_address(const char *address, const char *version);

// Fasa S1 (uji): cari server SA-MP dalam WiFi yang sama pada port (server di laptop) dan sambung ke yang pertama jawab.
// Ganti mc_samp_server untuk ujian; server MALAYCITY sebenar (manifest launcher) hanya bila user setuju.
void mc_samp_server_lan(int port, const char *version);

// Tetapan sa-mp.cfg untuk launcher (S20), sebelum game mula. path = laluan penuh <folder data>/SAMP/sa-mp.cfg, key = nama kunci
// SA-MP PC ("fpslimit", "pagesize", ...). get: missing kalau fail / kunci tiada. set: 1 = disimpan.
int mc_samp_config_get(const char *path, const char *key, int missing);
int mc_samp_config_set(const char *path, const char *key, int value);

// Fail GTA yang SA-MP ganti dengan fail dalam SAMP/ (macam client Android lama: main.scm, script.img, gta.dat,
// peds.ide, vehicles.ide, handling.cfg, weapon.dat). nama = laluan yang game minta ('/' atau '\\', huruf apa pun,
// contoh "data/script/mainV1.scm"). SA-MP ON + perlu dialih: 1, dan laluan relatif folder data dalam keluar
// ("SAMP/main.scm"). Lain: 0.
int mc_samp_redirect_file(const char *name, char *out, size_t size);

// 1 kalau fail dicari dalam folder data launcher dulu, baru fail APK (SA-MP ON: client Android lama baca folder
// files/ sahaja, jadi fail MALAYCITY yang dimuat turun menang atas fail APK asal). 0 = susunan GTA asal (APK dulu).
int mc_samp_data_first(void);

// Log bertanda "[SAMP] " (printf). Selamat dari mana-mana thread.
void mc_samp_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

// Pengesan crash (source/samp/core/crash_trace.cpp). RakNet panggil mc_samp_trace_rpc setiap RPC masuk (sebelum fungsi RPC
// jalan). Pengendali crash platform panggil mc_samp_crash_report(fd): tulis konteks SA-MP (fasa, rangkaian, peringkat
// bingkai yang sedang jalan, 48 RPC / paket terakhir, 12 baris log terakhir) ke fd dengan write, tanpa malloc.
void mc_samp_trace_rpc(int id);
void mc_samp_crash_report(int fd);

// App akan berhenti menjalankan frame (butang rumah, panggilan telefon, tukar app): dipanggil platform sekali, dalam thread
// game, selepas frame terakhir. Satu sync terakhir "berhenti" dihantar ke server: tanpanya, di skrin orang lain dia terus
// berlari dan keretanya terus meluncur sampai dia kembali.
void mc_samp_app_left(void);

// UI mcui (HTML, source/ui/mcui) -> SA-MP: window.mcNative.send(ev, json). Platform panggil dari thread UI; diproses
// dalam thread game (frame seterusnya). args = tatasusunan JSON ("[]", "[1,\"a\"]").
void mc_ui_receive(const char *ev, const char *args);

// 1 = panel mcui yang mengambil semua sentuhan (chat, dialog, senarai pemain, pilih TextDraw, ...) sedang terbuka dan nampak. Papan kekunci
// Bluetooth / PC masa tu milik panel, bukan game. Dari mana-mana thread.
int mc_samp_panel_open(void);

// Papan kekunci PC, semasa game memegangnya (panel terbuka: mcui sendiri hantar "hotkey"). name: "f4", "f5", "f7", "f9", "f10",
// "left", "right", "shift". 1 = pilih kelas sedang memakainya, jangan beri kepada game. Dari mana-mana thread; dikira dalam frame berikutnya.
int mc_samp_key(const char *name, int down);
// Setiap kekunci lain: code = kod kekunci maya Windows (0x42 = B), nombor yang skrip server beri kepada SvAddKey. Yang server tak
// daftar diabaikan. Dari mana-mana thread.
void mc_samp_voice_key(int code, int down);

// Setiap kekunci papan kekunci yang sampai ke game (PC, Bluetooth), termasuk ulangan kekunci yang ditahan: untuk sistem di atas client ni
// (source/samp/core/extension.h). scancode = kod kekunci USB HID (sama dengan SDL_Scancode), symbol = huruf pada kekunci tu tanpa SHIFT
// (SDL_Keycode), held = McKeyHeld. Dari mana-mana thread.
enum McKeyHeld
{
    MC_HELD_SHIFT = 1,
    MC_HELD_CONTROL = 2,
    MC_HELD_ALT = 4,
    MC_HELD_META = 8,
    MC_HELD_CAPS = 16,  // CAPS LOCK menyala
    MC_HELD_NUM = 32    // NUM LOCK menyala
};
void mc_samp_keyboard(int scancode, int symbol, int held, int down, int repeat);

// Tetikus PC dengan penunjuk nampak, di luar halaman UI: memilih dan menyeret objek (editor objek S13). Piksel; x < 0 = penunjuk tiada di
// situ; held = butang kiri ditekan. Dari mana-mana thread.
void mc_samp_pointer(float x, float y, int held);

// App sedang ditutup oleh pemain (butang X): server diberitahu dulu, macam /q. Biasanya 0.3 saat, paling lama 1.3. Dari mana-mana thread.
void mc_samp_leave(void);

// Notis pulau mcui dari lapisan platform (English; more = teks kecil, boleh NULL). Dari mana-mana thread.
void mc_samp_note(const char *text, const char *more);

// --- disediakan platform ---

// Satu baris ke log app (tanpa '\n' di hujung).
void mc_samp_platform_log(const char *line);

// Fail yang dibundle bersama app, laluan relatif folder assets app (iOS: MalayCity.app/assets/, Android: assets APK,
// PC: folder assets sebelah exe), contoh "mcui/f/LiberationSans-Bold.ttf". Pulang penimbal malloc (pemanggil free) +
// saiz, atau NULL kalau tiada. Boleh dipanggil dari thread game.
void *mc_samp_platform_load_asset(const char *path, size_t *size);

// Fon untuk teks pada objek (SetObjectMaterialText "Webdings", "Impact" ...): seluruh fail fon yang sistem pilih untuk nama tu, penimbal malloc
// (pemanggil free). *start = tempat fon dalam fail (koleksi .ttc), chosen = nama fon yang dipilih (lain dari face = face tak dipasang).
// PC: pemilih fon Windows, sama dengan yang SA-MP PC guna. Telefon: NULL (tiada fon Windows).
void *mc_samp_platform_system_font(const char *face, int bold, size_t *size, int *start, char *chosen, size_t chosen_size);

// S4: laluan penuh fail dalam folder data user (iOS Documents/, Android files/, PC folder game), contoh
// "SAMP/savedpositions.txt" (arahan /save). Fail yang dah ada dijumpai tanpa kira huruf besar / kecil; fail baru: folder induk
// dicipta kalau tiada. 0 kalau gagal.
int mc_samp_platform_data_path(const char *relative, char *out, size_t size);

// S4 /q /quit: tutup app (dipanggil selepas putus dari server). iOS: exit macam butang keluar launcher.
void mc_samp_platform_quit(void);

// Had FPS (S20): dipanggil thread game masa mula dan setiap kali had ditukar. Pulang kadar skrin tertinggi (Hz, 0 = tak tahu).
// *paced = 1 kalau skrin sendiri menahan frame pada had tu (had sama atau lebih dari kadar skrin, atau setiap frame dipapar
// beberapa vsync tepat); 0 = teras tidur ikut jadual sendiri (source/samp/core/frame_limit.cpp).
int mc_samp_platform_set_fps(int limit, int *paced);

// Bahagian lebar skrin (0..1) yang tertutup di SATU sisi oleh takuk, pulau dinamik, kamera lubang atau bucu bulat, dibaca dari
// peranti (iOS safeAreaInsets, Android DisplayCutout, PC 0). Sisi yang lebih lebar: telefon boleh dipusing ke sisi satu lagi.
// Dipanggil thread game masa GTA baca susun atur butang (selepas tetingkap wujud).
float mc_samp_platform_side_inset(void);

// SA-MP -> UI mcui: MC.recv(ev, data). json = nilai JSON sah ("false", "\"teks\"", "{\"a\":1}"). Boleh dipanggil dari
// thread game; platform hantar ke thread UI, dan simpan dulu apa yang datang sebelum halaman siap dimuat.
void mc_ui_send(const char *ev, const char *json);

// Tunjuk (1) atau sorok (0) seluruh lapisan UI mcui, contohnya masa menu GTA (jeda, peta, tetapan) terbuka. Boleh
// dipanggil dari thread game; platform tukar di thread UI. Bila tersorok, semua sentuhan terus ke game.
void mc_ui_show(int visible);

#ifdef __cplusplus
}
#endif
