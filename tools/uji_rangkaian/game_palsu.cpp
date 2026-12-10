// C++17, tools/uji_rangkaian/game_palsu.cpp, Linux (CI / mesin pembangun).
// Game palsu untuk ujian CI tanpa GTA: tulis mc/samp/core/game.h dengan ped olok-olok. Setiap arahan dilog
// "PALSU ..." supaya uji_samp boleh semak RPC server sampai ke "game". Aliran mati GTA ditiru: bunuh() -> 3 s
// "animasi mati / wasted" -> hidup semula dengan health 100 (macam CGameLogic RestorePlayerStuffDuringResurrection).
#include "mc_samp.h"

#include "../../mc/samp/core/game.h"

#include <chrono>

namespace
{
struct PedPalsu
{
    float x = 0.0f, y = 0.0f, z = 0.0f, sudut = 0.0f, health = 100.0f, armour = 0.0f;
    int skin = 0, skin_tertangguh = -1;
    uint8_t interior = 0;
    bool kawal = true, mati = false;
    double masa_mati = 0.0;
};
PedPalsu P;

double saat()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool ped_ada()
{
    return true;
}

bool ped_mati()
{
    return P.health <= 0.0f || P.mati;
}

bool ped_sedang_mati()
{
    return P.mati;
}

float ped_health()
{
    return P.health;
}

uint8_t interior()
{
    return P.interior;
}

uint8_t sebab_mati()
{
    return 255;
}

bool skrin_muat_mula()
{
    P.kawal = false;
    mc_samp_log("PALSU skrin_muat_mula");
    return true;
}

void skrin_muat()
{
}

void pilih_kelas()
{
    P.health = 100.0f;
    P.kawal = false;
    mc_samp_log("PALSU pilih_kelas");
}

bool spawn(const InfoSpawn &s, bool pertama)
{
    P.x = s.x;
    P.y = s.y;
    P.z = s.z + 0.5f;
    P.sudut = s.sudut;
    P.skin = s.skin;
    P.kawal = true;
    mc_samp_log("PALSU spawn skin %d pos %.1f %.1f %.1f sudut %.1f senjata %d/%d/%d peluru %d%s", (int)s.skin, s.x, s.y,
                s.z, s.sudut, (int)s.senjata[0], (int)s.senjata[1], (int)s.senjata[2], (int)s.peluru[0],
                pertama ? " pertama" : "");
    return true;
}

void kedudukan(float x, float y, float z)
{
    P.x = x;
    P.y = y;
    P.z = z;
    mc_samp_log("PALSU kedudukan %.1f %.1f %.1f", x, y, z);
}

void kedudukan_cari_z(float x, float y, float z)
{
    P.x = x;
    P.y = y;
    P.z = 13.5f;
    mc_samp_log("PALSU cari_z %.1f %.1f %.1f", x, y, z);
}

void sudut(float darjah)
{
    P.sudut = darjah;
    mc_samp_log("PALSU sudut %.1f", darjah);
}

void skin(int32_t model)
{
    if (P.mati || P.health <= 0.0f)
    {
        P.skin_tertangguh = model;
        mc_samp_log("PALSU skin %d ditangguh (mati)", (int)model);
        return;
    }
    P.skin = model;
    mc_samp_log("PALSU skin %d", (int)model);
}

void interior(uint8_t id)
{
    P.interior = id;
    mc_samp_log("PALSU interior %u", (unsigned)id);
}

void kawal(bool boleh)
{
    P.kawal = boleh;
    mc_samp_log("PALSU kawal %d", boleh ? 1 : 0);
}

void health(float h)
{
    P.health = h;
    mc_samp_log("PALSU health %.1f", h);
}

void armour(float a)
{
    P.armour = a;
    mc_samp_log("PALSU armour %.1f", a);
}

void kosong_senjata()
{
}

void bunuh()
{
    P.health = 0.0f;
    P.mati = true;
    P.masa_mati = saat();
    mc_samp_log("PALSU bunuh");
}

void bunyi(int id)
{
    mc_samp_log("PALSU bunyi %d", id);
}

void kamera_kedudukan(float x, float y, float z)
{
    mc_samp_log("PALSU kamera_kedudukan %.1f %.1f %.1f", x, y, z);
}

void kamera_pandang(float x, float y, float z, uint8_t jenis)
{
    mc_samp_log("PALSU kamera_pandang %.1f %.1f %.1f jenis %u", x, y, z, (unsigned)jenis);
}

void kamera_belakang()
{
    mc_samp_log("PALSU kamera_belakang");
}

void proses()
{
    if (P.mati && saat() - P.masa_mati >= 3.0)
    {
        P.mati = false;
        P.health = 100.0f;
        mc_samp_log("PALSU hidup semula (aliran mati GTA ditiru 3 s)");
    }
    if (!P.mati && P.skin_tertangguh >= 0)
    {
        P.skin = P.skin_tertangguh;
        P.skin_tertangguh = -1;
        mc_samp_log("PALSU skin %d (tertangguh dipakai)", P.skin);
    }
}
}  // namespace game
}  // namespace mcsamp
