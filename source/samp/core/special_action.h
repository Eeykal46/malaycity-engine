// C++, source/samp/core/special_action.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S5b special action SA-MP 0.3.7 (docs/SAMP_FASA.md S5): SetPlayerSpecialAction (RPC 88), aksi pemain sendiri
// (jetpack, tari 1-4 + gerak ikut kayu bedik, angkat tangan, telefon, kencing, bir / wain / sprunk / rokok, gari,
// angkat barang), lapor dalam sync on-foot (bait aksi khas + animasi u32), aksi + animasi pemain lain ikut sync.
// Tiada kod GTA: kerja dalam game lewat game.h. Thread game sahaja.
#pragma once
#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
struct OnFoot;

void register_special_rpcs(RakClientInterface *k);  // network.cpp: RPC 88

// Setiap frame bila tersambung (local_player_process): butang mcui, tari, minum, had gari / angkat barang, UI.
void special_action_process();
void special_action_stop(const char *why);  // spawn / mati: semua aksi khas pemain sendiri dihentikan (termasuk gari)
void special_action_disconnected();  // putus / gmx: semua aksi pemain sendiri dihentikan, keadaan pemain lain dibuang

// Butang mcui (S5b): Stop = kekunci F SA-MP PC (berhenti tari / telefon / kencing / angkat tangan, buang botol /
// rokok), Use = klik kiri (minum / hisap).
enum class SpecialKey
{
    Stop,
    Use,
};
void special_ui_key(SpecialKey key);
void special_resend_ui();  // mcui "ready" (WebView dimuat semula): panel kekunci + petunjuk F dihantar semula

// Sync on-foot pemain sendiri: bait aksi khas (susunan client R5) + animasi u32 (ID jadual | bendera << 16).
void special_fill_onfoot(OnFoot &d);

// Pemain lain (remote_players.cpp): setiap frame untuk pemain dalam strim yang ada sync; aksi + animasi dari 207.
void remote_special_process(uint16_t id, uint8_t action, uint32_t animation);
void remote_special_reset(uint16_t id);       // StreamOut / keluar
// RPC 86 server pada pemain ni (anim = ID jadual, 0 = tiada dalam jadual): animasi tak dihentikan bila sync 0, dan
// tak dimula semula bila sync pemain tu lapor animasi yang sama (ApplyAnimation forcesync)
void remote_special_server_anim(uint16_t id, uint16_t anim);
// S8b penumpang bergari (client lama 19 Nov, sama PC / R5): gari pemain sendiri untuk sync 211 bit 7, dan bit 7 dari
// sync 211 pemain lain = pose gari (pintu #27 S5b) pada ped dia dalam kenderaan
bool special_local_cuffed();
void remote_special_passenger(uint16_t id, bool cuffed);
}  // namespace mcsamp
