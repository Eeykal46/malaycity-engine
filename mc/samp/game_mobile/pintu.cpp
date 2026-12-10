// C++, mc/samp/game_mobile/pintu.cpp, semua platform.
// Fungsi yang pintu GTA panggil (mc/pintu/mc_pintu.h, senarai: mc/pintu/README.md). Jambatan SA-MP -> GTA: panggil
// fungsi dan pembolehubah GTA ikut nama dari source. Tiada hook, tiada alamat memori.
#include "mc_pintu.h"

#include "mc_samp.h"
#include "skrip.h"
#include "../core/pemain_saya.h"
#include "../core/rangkaian.h"
#include "../core/samp_teras.h"

#include "Code/Collision/ColModel.h"
#include "Code/Core/Clock.h"
#include "Code/Core/Pools.h"
#include "Code/Core/player.h"
#include "Code/Core/zones.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Renderer/font.h"
#include "Code/Renderer/weather.h"
#include "Code/skeleton/skeleton.h"
#include "OSWrapper/OS_BASE/OS/OSFile.h"
#include "RWMBR/SDK/src/texdb/batexdb.h"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
const char *const NamaSp[MC_SP_BILANGAN] = {
    "CClothes::Init",
    "CClothes::RebuildPlayer",
    "CPedGroupDefaultTaskAllocatorRandom::AllocateDefaultTasks",
    "CGlass::Init",
    "CGarages::Init_AfterRestart",
    "CGangs::Initialise",
    "CHeli::InitHelis",
    "CFileLoader::LoadPickup",
    "CSkidmarks::Update",
    "CSkidmarks::Render",
    "SurfaceInfos_c::CreatesWheelDust",
    "SurfaceInfos_c::CreatesWheelSpray",
    "Fx_c::AddWheelDust",
    "Fx_c::AddWheelSpray",
};
std::atomic<uint32_t> SpDilog{0};

bool MulaDiminta;    // menu utama dah minta game mula (mc_samp_mula_terus)
bool FramePertama = true;
bool SkripDiuji;
const char *KeadaanSkrip = "ScriptCommand belum diuji";
int MenuTadi = -1;   // menu GTA terbuka pada frame lepas (-1 = belum disemak)
uint32_t VersiDipakai;  // mcsamp::versi_tetapan() yang dah dipakai pada GTA
int MenuDilog;       // bilangan baris log buka/tutup menu (dihadkan supaya log tak penuh)

// Menu GTA (jeda, peta, tetapan, ...) terbuka: lapisan mcui disorok supaya tak bertindih dengan menu, macam SA-MP PC
// yang tak lukis UI atas menu jeda. Ditunjuk semula bila menu ditutup. Uji 9 Dis 16:11: kad menyambung atas peta jeda.
// gMobileMenu.Update dipanggil dalam CGame::Process juga, jadi semakan ni jalan setiap frame walaupun menu terbuka.
void semak_menu()
{
    const int menu = gMobileMenu.IsActive() ? 1 : 0;
    if (menu == MenuTadi)
        return;
    MenuTadi = menu;
    mc_ui_tunjuk(!menu);
    if (MenuDilog < 20)
    {
        MenuDilog++;
        mc_samp_log("menu GTA %s: mcui %s", menu ? "dibuka" : "ditutup", menu ? "disorok" : "ditunjuk");
    }
}

// S0: uji ScriptCommand sekali bila pemain wujud. Opcode 00A0 (get_char_coordinates) atas ped pemain, banding
// dengan kedudukan terus dari GTA.
void uji_skrip()
{
    CPlayerPed *ped = FindPlayerPed(-1);
    if (!ped)
        return;
    SkripDiuji = true;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    mc_samp_skrip(&mc_skrip_get_char_coordinates, (int)CPools::GetPedRef(ped), &x, &y, &z);
    const CVector &pos = ped->GetPosition();
    const bool sama = fabsf(x - pos.x) < 0.01f && fabsf(y - pos.y) < 0.01f && fabsf(z - pos.z) < 0.01f;
    KeadaanSkrip = sama ? "ScriptCommand OK" : "ScriptCommand GAGAL";
    mc_samp_log("ScriptCommand %04X %s: (%.2f, %.2f, %.2f), terus dari GTA (%.2f, %.2f, %.2f) -> %s",
                mc_skrip_get_char_coordinates.opcode, mc_skrip_get_char_coordinates.nama, x, y, z, pos.x, pos.y, pos.z,
                sama ? "SAMA" : "BEZA");
}
// S1: dunia ikut server. Jam dunia ditahan pada jam server (SA-MP: jam tak bergerak; client lama SetWorldTime setiap
// frame bila byteHoldTime), cuaca InitGame dipakai sekali setiap InitGame. Graviti, nametag, zon dll ikut fasa
// masing-masing (docs/SENARAI_SAMP.md).
void dunia_ikut_server()
{
    const mcsamp::Keadaan k = mcsamp::keadaan();
    if (k != mcsamp::Keadaan::Tersambung && k != mcsamp::Keadaan::MulaSemula)
        return;
    if (mcsamp::tahan_masa())
        CClock::SetGameClock(mcsamp::jam_dunia(), mcsamp::minit_dunia(), 0);
    if (VersiDipakai == mcsamp::versi_tetapan())
        return;
    VersiDipakai = mcsamp::versi_tetapan();
    const mcsamp::TetapanServer &t = mcsamp::tetapan();
    CWeather::ForceWeatherNow(t.cuaca);
    mc_samp_log("dunia ikut InitGame: jam %u:00 ditahan, cuaca %u", (unsigned)mcsamp::jam_dunia(), (unsigned)t.cuaca);
}
}  // namespace

extern "C" void mc_samp_setiap_frame(void)
{
    if (!mc_samp_aktif())
        return;

    if (FramePertama)
    {
        FramePertama = false;
        // peta terbuka penuh, macam client lama (ApplySAMPPatchesInGame): semua zon dilawati
        memset(CTheZones::ZonesVisited, 1, sizeof(CTheZones::ZonesVisited));
        CTheZones::ZonesRevealed = 100;
        mc_samp_log("dunia SA-MP mula (frame pertama CGame::Process): peta dibuka penuh, rangkaian %s (fasa %s)",
                    mcsamp::nama_keadaan(mcsamp::keadaan()), MC_SAMP_FASA);
    }
    if (!SkripDiuji)
        uji_skrip();

    semak_menu();
    mcsamp::proses_ui();
    mcsamp::rangkaian_proses();
    mcsamp::pemain_saya_proses();  // S2: skrin muat, pilih kelas, spawn, mati asas (pemain_gta.cpp buat kerja GTA)
    dunia_ikut_server();
}

extern "C" void mc_samp_lukis_2d(void)
{
    if (!mc_samp_aktif())
        return;

    char status[120], teks[200];
    mcsamp::teks_status(status, sizeof(status));
    snprintf(teks, sizeof(teks), "MALAYCITY SA-MP %s - %s - %s", MC_SAMP_FASA, status, KeadaanSkrip);
    GxtChar teks_gxt[200];
    AsciiToGxtChar(teks, teks_gxt);

    CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
    CFont::SetBackground(false, false);
    CFont::SetProportional(true);
    CFont::SetJustify(false);
    CFont::SetOrientation(FO_CENTRE);
    CFont::SetCentreSize(RsGlobal.screenWidth * 0.9f);
    CFont::SetScale(0.6f);
    CFont::SetColor(CRGBA(255, 255, 255, 230));
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetDropShadowPosition(0);
    CFont::SetEdge(1);
    // bawah skrin: atas tengah kini pulau notis mcui (gaya launcher, 10 Dis 2026), garis debug ni jangan bertindih
    CFont::PrintString(RsGlobal.screenWidth * 0.5f, RsGlobal.screenHeight * 0.955f, teks_gxt);
}

extern "C" int mc_samp_mula_terus(int skrin_jeda)
{
    if (!mc_samp_aktif() || skrin_jeda || MulaDiminta)
        return 0;
    MulaDiminta = true;
    mc_samp_log("menu utama: terus mula game SA-MP (StartGameScreen::OnNewGameCheck, macam client lama)");
    return 1;
}

extern "C" int mc_samp_halang_mula_game(void)
{
    if (!mc_samp_aktif() || !MulaDiminta)
        return 0;
    mc_samp_log("Start Game dihalang: dunia SA-MP tak boleh dimula semula sebagai single player");
    return 1;
}

extern "C" int mc_samp_halang_simpan(void)
{
    if (!mc_samp_aktif())
        return 0;
    mc_samp_log("simpanan jeda dihalang: dunia SA-MP tak disimpan sebagai simpanan single player");
    return 1;
}

extern "C" void mc_samp_muat_texdb(void)
{
    if (!mc_samp_aktif())
        return;
    TextureDatabaseRuntime *db = TextureDatabaseRuntime::Load("samp", false, DF_Default);
    mc_samp_log("pangkalan tekstur samp: %s", db ? "dimuat" : "TIADA (texdb/samp), objek SA-MP tiada tekstur");
}

extern "C" void mc_samp_tambah_img(void)
{
    if (!mc_samp_aktif())
        return;
    static const char *const Arkib[] = {"TEXDB\\SAMP.IMG", "TEXDB\\SAMPCOL.IMG"};
    for (const char *nama : Arkib)
    {
        // CdStreamOpen pulang 0 bila fail tiada, sama dengan pemegang arkib pertama: semak dulu
        OSFile f = NULL;
        if (OS_FileOpen(OSFDA_Storage, &f, nama, OSFAT_Read) != OSFE_NoError || !f)
        {
            mc_samp_log("arkib %s TIADA, dilangkau (semak fail dalam launcher)", nama);
            continue;
        }
        OS_FileClose(f);
        int32 slot = CStreaming::AddImageToList(nama, true);
        mc_samp_log("arkib %s ditambah (slot %d)", nama, (int)slot);
    }
}

// Pintu #23. Kolisi objek SA-MP (TEXDB\SAMPCOL.IMG) + GTA lebih had pool ColModel asal 10150: CPool::New pulang NULL,
// `new CColModel` bina atas NULL dan CBoundingBox::CBoundingBox tulis alamat 0x0 (crash dari
// CFileLoader::LoadCollisionFileFirstTime, uji iPhone 9 Dis 23:15 + 23:16, SA-MP ON tanpa cache CINFO). Client lama
// (SAMP/mc_limits.ini "colmodels", lalai 50000) dan kuzia15 (50000) guna saiz yang sama. Pool masih kosong di sini;
// CColAccel::startCache (lepas CGame::Init1) ambil saiz baru untuk cache CINFO SA-MP. SA-MP OFF: saiz asal.
extern "C" void mc_samp_besarkan_pool(void)
{
    if (!mc_samp_aktif())
        return;
    constexpr int32 MaksColModel = 50000;
    const int32 asal = CPools::GetColModelPool().GetSize();
    delete CPools::ms_pColModelPool;
    CPools::ms_pColModelPool = new CColModelPool(MaksColModel, "ColModel");
    mc_samp_log("pool ColModel %d -> %d (kolisi objek SA-MP)", (int)asal, (int)MaksColModel);
}

extern "C" int mc_samp_matikan(int fungsi)
{
    if (!mc_samp_aktif())
        return 0;
    if (fungsi >= 0 && fungsi < MC_SP_BILANGAN)
    {
        const uint32_t bit = 1u << fungsi;
        if (!(SpDilog.fetch_or(bit) & bit))
            mc_samp_log("single player dimatikan: %s", NamaSp[fungsi]);
    }
    return 1;
}
