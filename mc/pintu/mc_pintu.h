// C/C++, mc/pintu/mc_pintu.h, semua platform.
// Fungsi yang pintu GTA panggil. Header ni di-force-include (-include) ke SALINAN fail GTA yang bertampal sahaja
// (platform/ios/units.py), jadi setiap pintu kekal satu baris tanpa #include tambahan. Definisi:
// mc/samp/game_mobile/pintu.cpp. Senarai pintu: mc/pintu/README.md.
// Bila SA-MP OFF (suis launcher), setiap fungsi tak buat apa-apa dan pulang 0: game jalan macam GTA asal.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Fungsi single player yang client SA-MP lama matikan (patches.cpp ApplyPatches_level0, RET ikut simbol).
enum McSampSp
{
    MC_SP_CLOTHES_INIT,       // CClothes::Init
    MC_SP_CLOTHES_REBUILD,    // CClothes::RebuildPlayer
    MC_SP_PEDGROUP_TASKS,     // CPedGroupDefaultTaskAllocatorRandom::AllocateDefaultTasks
    MC_SP_GLASS_INIT,         // CGlass::Init
    MC_SP_GARAGES_RESTART,    // CGarages::Init_AfterRestart
    MC_SP_GANGS_INIT,         // CGangs::Initialise
    MC_SP_HELI_INIT,          // CHeli::InitHelis
    MC_SP_IPL_PICKUP,         // CFileLoader::LoadPickup
    MC_SP_SKIDMARKS_UPDATE,   // CSkidmarks::Update
    MC_SP_SKIDMARKS_RENDER,   // CSkidmarks::Render
    MC_SP_WHEEL_DUST,         // SurfaceInfos_c::CreatesWheelDust
    MC_SP_WHEEL_SPRAY,        // SurfaceInfos_c::CreatesWheelSpray
    MC_SP_FX_WHEEL_DUST,      // Fx_c::AddWheelDust
    MC_SP_FX_WHEEL_SPRAY,     // Fx_c::AddWheelSpray
    MC_SP_BILANGAN
};

// CGame::Process, baris pertama: kerja SA-MP setiap frame dalam game.
void mc_samp_setiap_frame(void);

// Render2dStuff, sebelum CFont::RenderFontBuffer: lukis 2D SA-MP (teks status, nanti textdraw).
void mc_samp_lukis_2d(void);

// MainMenuScreen::Update, hujung: 1 sekali sahaja bila SA-MP ON dan menu utama (bukan menu jeda) dibuka; pintu
// panggil StartGameScreen::OnNewGameCheck (terus mula game, macam client lama).
int mc_samp_mula_terus(int skrin_jeda);

// MainMenuScreen::OnStartGame, baris pertama: 1 = halang (SA-MP ON dan game SA-MP dah mula).
int mc_samp_halang_mula_game(void);

// SaveGameForPause, baris pertama: 1 = jangan simpan dunia SA-MP sebagai simpanan single player.
int mc_samp_halang_simpan(void);

// CGame::InitialiseRenderWare, sebelum pangkalan tekstur "mobile": muat pangkalan tekstur "samp".
void mc_samp_muat_texdb(void);

// CStreaming::InitImageList, hujung: tambah TEXDB\SAMP.IMG dan TEXDB\SAMPCOL.IMG.
void mc_samp_tambah_img(void);

// Baris pertama fungsi single player (enum McSampSp): 1 = pulang terus (SA-MP ON).
int mc_samp_matikan(int fungsi);

// CPools::Initialise, hujung: SA-MP ON besarkan pool ColModel (10150 -> 50000) untuk kolisi objek SA-MP.
void mc_samp_besarkan_pool(void);

#ifdef __cplusplus
}
#endif
