// C++, source/samp/core/local_player.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Pemain sendiri SA-MP, fasa S2 (client lama CLocalPlayer): skrin muat, pilih kelas, spawn, spawn semula lepas mati,
// ForceClassSelection, interior, RPC skrip pemain sendiri + kamera pilih kelas. Tiada kod GTA: kerja dalam game lewat
// game.h. Thread game sahaja.
#pragma once

#include <cstdint>

namespace mcsamp
{
// Setiap frame (pintu CGame::Process), selepas network_process. Tak tersambung: skrin muat (kamera atas LS).
// Tersambung: pilih kelas, kesan mati (RPC 53), spawn semula, interior berubah (RPC 118).
void local_player_process();

// network.cpp: InitGame diterima (jadi Tersambung). Client lama HandleClassSelection.
void local_player_connected();

// network.cpp: keluar dari Tersambung (gmx, putus, ditolak). Client lama DeactivateAll + ResetAllSyncAttributes.
void local_player_disconnected();

// Butang skrin pilih kelas mcui (sp_prev, sp_next, sp_spawn).
enum class SpawnButton
{
    Prev,
    Next,
    Spawn,
};
void local_player_button(SpawnButton b);

bool local_player_class_screen();  // skrin pilih kelas terbuka
// Kekunci papan kekunci (hotkeys.cpp) dibaca sekarang: SA-MP PC abaikan 2 saat pertama, dan bila dialog terbuka
bool local_player_class_keys();
bool local_player_class_answered();  // server sudah menjawab kelas yang ditunjukkan

// mcui "ready" (WebView dimuat semula): hantar semula keadaan skrin pilih kelas.
void local_player_resend_ui();

// Teks ringkas ASCII untuk garis debug ("pilih kelas 2/3", "spawn", "mati"), "" kalau tiada.
const char *local_player_status();

// S5b: pemain sudah spawn, hidup dan mengawal badan sendiri (client lama m_bIsActive): butang penumpang, rosak, sempadan
// dunia. S16b: false semasa menonton (TogglePlayerSpectating).
bool local_player_spawned();
bool local_player_frozen();        // TogglePlayerControllable(0) server sedang berkuat kuasa
bool local_player_ever_spawned();  // pernah spawn sejak app dibuka (pintu CCamera::Fade)

// S20: kekunci F4 SA-MP PC (arahan /f4): lepas mati seterusnya, pilih kelas ganti spawn semula. Belum spawn, atau sudah
// diminta (F4 / RPC 74) = tiada kesan.
void local_player_change_class();

// S16b: berhenti menonton (RPC 124 mati, atau pemain yang ditonton keluar server) = spawn terus, atau pilih kelas bila
// ForceClassSelection / belum ada maklumat spawn (PC ToggleSpectating).
void local_player_after_spectating();
void local_player_app_left();       // app ditinggalkan (mc_samp_app_left): satu sync terakhir tanpa laju dan tanpa kekunci
uint32_t local_player_send_rate();  // ms: kadar sync on-foot 207 + penonton 212 (InitGame + bilangan pemain dalam strim)

// Notis pulau sekejap mcui (gaya launcher, English; notis lain, chat lain). kind "err" / "warn" / "info". S9k: carjack.
void local_player_notice(const char *kind, const char *text);
}  // namespace mcsamp
