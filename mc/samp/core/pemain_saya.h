// C++, mc/samp/core/pemain_saya.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Pemain sendiri SA-MP, fasa S2 (client lama CLocalPlayer): skrin muat, pilih kelas, spawn, spawn semula lepas mati,
// ForceClassSelection, interior, RPC skrip pemain sendiri + kamera pilih kelas. Tiada kod GTA: kerja dalam game lewat
// game.h. Thread game sahaja.
#pragma once

namespace mcsamp
{
// Setiap frame (pintu CGame::Process), selepas rangkaian_proses. Tak tersambung: skrin muat (kamera atas LS).
// Tersambung: pilih kelas, kesan mati (RPC 53), spawn semula, interior berubah (RPC 118).
void pemain_saya_proses();

// rangkaian.cpp: InitGame diterima (jadi Tersambung). Client lama HandleClassSelection.
void pemain_saya_tersambung();

// rangkaian.cpp: keluar dari Tersambung (gmx, putus, ditolak). Client lama DeactivateAll + ResetAllSyncAttributes.
void pemain_saya_putus();

// Butang skrin pilih kelas mcui (sp_prev, sp_next, sp_spawn).
enum class ButangSpawn
{
    Sebelum,
    Seterus,
    Spawn,
};
void pemain_saya_butang(ButangSpawn b);

// mcui "ready" (WebView dimuat semula): hantar semula keadaan skrin pilih kelas.
void pemain_saya_ui_semula();

// Teks ringkas ASCII untuk garis debug ("pilih kelas 2/3", "spawn", "mati"), "" kalau tiada.
const char *pemain_saya_status();
}  // namespace mcsamp
