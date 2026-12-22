// C++, mc/samp/core/local_player.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Pemain sendiri SA-MP, fasa S2 (client lama CLocalPlayer): skrin muat, pilih kelas, spawn, spawn semula lepas mati,
// ForceClassSelection, interior, RPC skrip pemain sendiri + kamera pilih kelas. Tiada kod GTA: kerja dalam game lewat
// game.h. Thread game sahaja.
#pragma once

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

// mcui "ready" (WebView dimuat semula): hantar semula keadaan skrin pilih kelas.
void local_player_resend_ui();

// Teks ringkas ASCII untuk garis debug ("pilih kelas 2/3", "spawn", "mati"), "" kalau tiada.
const char *local_player_status();

// S5b: pemain sudah spawn dan hidup (client lama m_bIsActive): panel kekunci mcui ditunjuk.
bool local_player_spawned();
bool local_player_ever_spawned();  // pernah spawn sejak app dibuka (pintu CCamera::Fade)

// Notis pulau sekejap mcui (gaya launcher, English; notis lain, chat lain). kind "err" / "warn" / "info". S9k: carjack.
void local_player_notice(const char *kind, const char *text);
}  // namespace mcsamp
