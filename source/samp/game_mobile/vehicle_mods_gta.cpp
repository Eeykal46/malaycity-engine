// C++, source/samp/game_mobile/vehicle_mods_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S8a jambatan mod kenderaan (game.h bahagian S8a) + 4 pintu (source/doors README #33-#36). Ikut client Android lama
// (game/vehicle.cpp AddComponent / RemoveComponent / SetPaintJob / SetColor, game/patches.cpp jadual 256 warna,
// game/hooks.cpp 09C6 / 09D3 + CVehicle::UsesSiren) dan client SA-MP 0.3.DL R5 (events.cpp GameSetEventOpcode /
// GamePlayerDriverOpcode, hooks.cpp siren) tetapi GTA dipanggil terus ikut nama macam badan arahan skrip GTA
// (REQUEST_VEHICLE_MOD, ADD_VEHICLE_MOD, REMOVE_VEHICLE_MOD, GIVE_VEHICLE_PAINTJOB, CHANGE_CAR_COLOUR). Tiada hook:
// client lama tukar penunjuk GOT jadual warna + hook pengendali opcode + UsesSiren; di sini pintu satu baris.
#include "../core/game.h"
#include "../core/vehicle_mods.h"
#include "mc_doors.h"
#include "private_member.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Control/script.h"
#include "Code/Control/shopping.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Game.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/hud.h"
#include "Code/FrontEnd/menusystem.h"
#include "Code/ModelInfo/AtomicModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Vehicles/Heli.h"    // kolam kenderaan: slot = CHeli pada 32-bit, CPlane pada 64-bit (Pools.h)
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
constexpr uint16_t NoVehicle = 0xFFFF;

// Warna kenderaan SA-MP 128-255 (palet tambahan SA-MP, RGB). 0-127 = jadual GTA (carcols.dat). Nilai sama dengan
// client Android lama (game/patches.cpp g_mcVehicleColours[128..255], 23 Okt) dan SA-MP PC ApplyVehicleColorPatches.
const uint32_t ExtraColours[128] = {
    0x177517, 0x210606, 0x125478, 0x452A0D, 0x571E1E, 0x010701, 0x25225A, 0x2C89AA,  // 128-135
    0x8A4DBD, 0x35963A, 0xB7B7B7, 0x464C8D, 0x84888C, 0x817867, 0x817A26, 0x6A506F,  // 136-143
    0x583E6F, 0x8CB972, 0x824F78, 0x6D276A, 0x1E1D13, 0x1E1306, 0x1F2518, 0x2C4531,  // 144-151
    0x1E4C99, 0x2E5F43, 0x1E9948, 0x1E9999, 0x999976, 0x7C8499, 0x992E1E, 0x2C1E08,  // 152-159
    0x142407, 0x993E4D, 0x1E4C99, 0x198181, 0x1A292A, 0x16616F, 0x1B6687, 0x6C3F99,  // 160-167
    0x481A0E, 0x7A7399, 0x746D99, 0x53387E, 0x222407, 0x3E190C, 0x46210E, 0x991E1E,  // 168-175
    0x8D4C8D, 0x805B80, 0x7B3E7E, 0x3C1737, 0x733517, 0x781818, 0x83341A, 0x8E2F1C,  // 176-183
    0x7E3E53, 0x7C6D7C, 0x020C02, 0x072407, 0x163012, 0x16301B, 0x642B4F, 0x368452,  // 184-191
    0x999590, 0x818D96, 0x99991E, 0x7F994C, 0x839292, 0x788222, 0x2B3C99, 0x3A3A0B,  // 192-199
    0x8A794E, 0x0E1F49, 0x15371C, 0x15273A, 0x375775, 0x060820, 0x071326, 0x20394B,  // 200-207
    0x2C5089, 0x15426C, 0x103250, 0x241663, 0x692015, 0x8C8D94, 0x516013, 0x090F02,  // 208-215
    0x8C573A, 0x52888E, 0x995C52, 0x99581E, 0x993A63, 0x998F4E, 0x99311E, 0x0D1842,  // 216-223
    0x521E1E, 0x42420D, 0x4C991E, 0x082A1D, 0x96821D, 0x197F19, 0x3B141F, 0x745217,  // 224-231
    0x893F8D, 0x7E1A6C, 0x0B370B, 0x27450D, 0x071F24, 0x784573, 0x8A653A, 0x732617,  // 232-239
    0x319490, 0x56941D, 0x59163D, 0x1B8A2F, 0x38160B, 0x041804, 0x355D8E, 0x2E3F5B,  // 240-247
    0x561A28, 0x4E0E27, 0x706C67, 0x3B3E42, 0x2E2D33, 0x7B7E7D, 0x4A4442, 0x28344E,  // 248-255
};

// addsiren (R5 g_hookSirenOnce + CVehicle::HasSiren, client lama McSirenList): kenderaan server yang ada siren. Pintu
// UsesSiren dipanggil kerap, jadi senarai pendek (kenderaan addsiren sahaja). Penunjuk + handle pool: slot pool yang
// dipakai semula kenderaan lain (GTA buang sendiri) tak dikira.
constexpr int MaxSirens = 256;
struct Siren
{
    const CVehicle *vehicle;
    int32 handle;
};
Siren Sirens[MaxSirens];
int SirenCount;
bool SirenCreating;  // masa kenderaan addsiren dibina: audio GTA (CAEVehicleAudioEntity::Initialise) tanya UsesSiren

unsigned ScriptEventLogs;
int DriverLogged = -1;  // keputusan 09D3 terakhir yang dilog (log bila berubah sahaja)
bool ShopScriptTells;   // skrip bengkel menghantar 09C6 sendiri (script.img SA-MP PC): arahan GTA tak dikira kali kedua

// SCRIPT_NAME 'CARMOD' dalam skrip telefon dan skrip SA-MP PC (GTA simpan huruf kecil)
bool shop_script(const void *script)
{
    return !strncasecmp(((const CRunningScript *)script)->ScriptName, "carmod", 6);
}

bool local_driver(CPlayerPed *p)
{
    return p && p->m_nPedFlags.bInVehicle && p->m_pMyVehicle && p->m_pMyVehicle->pDriver == p;
}

bool is_car(const CVehicle *v)
{
    // R5 GameGetVehicleSubtype == 1 (vtable CAutomobile): kereta biasa sahaja
    return v && v->GetVehicleType() == VEHICLE_TYPE_CAR && v->GetRwObject();
}

// pasangan komponen kiri / kanan (data/carmods.dat) ialah medan peribadi CVehicleModelInfo (private_member.h)
struct LinkedUpgrades
{
    typedef CVehicleModelInfo::CLinkedUpgradeList *type;
    friend type member_of(LinkedUpgrades);
};
template struct Grant<LinkedUpgrades, &CVehicleModelInfo::ms_linkedUpgrades>;

bool component_model(uint16_t component)
{
    if (component < 1000 || component > 1193)
        return false;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(component);
    return mi && mi->GetModelType() == MI_TYPE_ATOMIC;
}

CPlayerPed *local_ped()
{
    return FindPlayerPed(-1);
}

// Satu lawatan bengkel: dari skrip mengambil kawalan pemain di pintu (SET_PLAYER_CONTROL 0) sampai memulangkannya di luar (1).
// Skrip tu tahu satu jalan keluar sahaja, iaitu dia memandu keluar. Kalau server mengeluarkan dia dari kereta di dalam (SetPlayerPos,
// RemovePlayerFromVehicle, kenderaan dibuang, spawn semula), skrip berpusing selama-lamanya: kawalan mati, kamera tetap pada bengkel
// yang sudah tiada (skrin hitam), dan kereta seterusnya yang dia pandu membuka menu bengkel di tengah jalan.
constexpr float StillInside = 15.0f;  // m dari tempat kereta: server tak memindahkan dia
constexpr int Upgrades = 15;          // CVehicle::m_upgrades
struct ShopVisit
{
    bool on = false;
    int32 car = -1;  // handle pool
    uint16_t id = NoVehicle;
    eCarLockState lock = CARLOCK_UNLOCKED;  // sebelum skrip mengunci pintunya
    CVector door, seen;                     // tempat kereta di pintu bengkel; tempat terakhir dengan dia di stereng
    float heading = 0.0f;
    int16 parts[Upgrades] = {};  // yang betul-betul dipasang, tanpa yang sedang dicuba
    uint8_t c1 = 0, c2 = 0;
    int area = 0;
    unsigned interior_orders = 0, camera_orders = 0;
    int32 *step = NULL;  // langkah skrip: permulaannya sendiri tak menetapkannya semula
} Visit;

// Di pintu: IF langkah == 0 (7 bait), GOTO_IF_FALSE (7), SET_PLAYER_CONTROL yang baru dibaca (7). Nombor pemboleh ubahnya milik data game,
// jadi ia dibaca dari arahan tu sendiri
int32 *door_step(const CRunningScript *s)
{
    const UInt8 *at = s->PCPointer - 21;
    const bool same = at >= s->BaseAddressOfThisScript && at[0] == 0x38 && !at[1] && at[2] == 2 && at[5] == 4 && !at[6] && at[7] == 0x4D &&
                      !at[8] && at[9] == 1 && at[14] == 0xB4 && at[15] == 1;
    return same ? (int32 *)&CTheScripts::ScriptSpace[at[3] | at[4] << 8] : NULL;
}

void visit_part(uint16_t id, uint16_t component, bool added)  // server memasang / membuang komponen semasa lawatan
{
    if (!Visit.on || id != Visit.id)
        return;
    int16 *at = std::find(Visit.parts, Visit.parts + Upgrades, added ? (int16)-1 : (int16)component);
    if (at != Visit.parts + Upgrades)
        *at = added ? (int16)component : (int16)-1;
}

void visit_step(const CRunningScript *script, int what, int value)
{
    CPlayerPed *p = local_ped();
    CVehicle *v = local_driver(p) ? p->m_pMyVehicle : NULL;
    if (what == MC_SHOP_CONTROL)
    {
        Visit.on = !value && v;
        if (!Visit.on)
            return;
        Visit.car = CPools::GetVehiclePool().GetIndex(v);
        Visit.id = mcsamp::game::vehicle_id_of(v);
        Visit.lock = v->m_eDoorLockState;
        Visit.door = Visit.seen = v->GetPosition();
        Visit.heading = v->GetHeading();
        Visit.c1 = v->m_colour1;
        Visit.c2 = v->m_colour2;
        Visit.area = 0;
        Visit.step = door_step(script);
    }
    else if (what == MC_SHOP_INSIDE)
    {
        Visit.area = value;
        Visit.interior_orders = mcsamp::game::interior_orders();
        Visit.camera_orders = mcsamp::game::camera_orders();
    }
    if (v && (what == MC_SHOP_CONTROL || what == MC_SHOP_BOUGHT))
        memcpy(Visit.parts, v->m_upgrades, sizeof(Visit.parts));
}

// Kereta macam sebelum skrip memegangnya: kunci pintu, warna dan komponen yang cuma dicuba (RESTORE_CAR_MOD_STATE perlukan pemain
// di dalam kereta)
void release_car(CVehicle *v)
{
    v->SetCarDoorLocks(Visit.lock);
    v->m_colour1 = Visit.c1;
    v->m_colour2 = Visit.c2;
    for (int i = 0; i < Upgrades; ++i)
    {
        const int16 now = v->m_upgrades[i];
        if (now >= 0 && std::find(Visit.parts, Visit.parts + Upgrades, now) == Visit.parts + Upgrades)
            v->RemoveVehicleUpgrade(now);
    }
    for (const int16 want : Visit.parts)
        if (want >= 0 && std::find(v->m_upgrades, v->m_upgrades + Upgrades, want) == v->m_upgrades + Upgrades)
            mcsamp::game::vehicle_add_component(Visit.id, (uint16_t)want);
}

// SA-MP: hanya pemandu boleh masuk bengkel mod (GTA: sesiapa dalam kereta)
bool driver_checked(const void *script)
{
    const bool driver = local_driver(local_ped());
    if (DriverLogged != (driver ? 1 : 0))
    {
        DriverLogged = driver ? 1 : 0;
        mc_samp_log("mod shop check (%.8s): %s", ((const CRunningScript *)script)->ScriptName,
                    driver ? "we are the driver, the mod shop can start" : "we are not the driver, no mod shop");
    }
    return driver;
}
}  // namespace

namespace mcsamp
{
namespace game
{
// R5 CVehicle::AddComponent / client lama: REQUEST_VEHICLE_MOD (komponen + pasangan kiri / kanan) + muat terus +
// ADD_VEHICLE_MOD + MARK_VEHICLE_MOD_AS_NO_LONGER_NEEDED: dua-dua model dikunci sampai siap dipasang (model_gta.cpp), lepas tu
// kenderaan pegang rujukan model sendiri (CVehicle::CreateUpgradeAtomic AddRef, RemoveUpgradeCB RemoveRef).
bool vehicle_add_component(uint16_t id, uint16_t component)
{
    CVehicle *v = vehicle_of(id);
    if (!is_car(v) || !component_model(component))
        return false;
    const int other = member_of(LinkedUpgrades())->FindOtherUpgrade(component);
    const bool loaded = require_model(component) && (other < 0 || require_model(other));
    if (loaded)
    {
        v->AddVehicleUpgrade(component);
        visit_part(id, component, true);
    }
    release_model(component);
    if (other >= 0)
        release_model(other);
    return loaded;
}

// R5 CVehicle::RemoveComponent: arahan skrip REMOVE_VEHICLE_MOD (slot komponen tu dikosongkan)
void vehicle_remove_component(uint16_t id, uint16_t component)
{
    CVehicle *v = vehicle_of(id);
    if (!is_car(v) || !component_model(component))
        return;
    v->RemoveVehicleUpgrade(component);
    visit_part(id, component, false);
}

// Setiap frame. frozen: server yang membekukan dia (TogglePlayerControllable 0). Kembali: kenderaan lawatan yang baru ditamatkan di
// sini, 0xFFFF = tiada.
uint16_t mod_shop_process(bool frozen)
{
    CPlayerPed *p = local_ped();
    if (!Visit.on || !p)
        return NoVehicle;
    CVehicle *car = CPools::GetVehiclePool().GetAt(Visit.car);
    if (car && local_driver(p) && p->m_pMyVehicle == car)
    {
        Visit.seen = car->GetPosition();
        return NoVehicle;
    }
    if (ped_dead() || ped_dying())
        return NoVehicle;  // spawn memindahkan dia dulu
    Visit.on = false;

    for (CRunningScript *s = CTheScripts::pActiveScripts, *next; s; s = next)  // TERMINATE_ALL_SCRIPTS_WITH_THIS_NAME
    {
        next = s->pNext;
        if (!shop_script(s))
            continue;
        s->RemoveScriptFromList(&CTheScripts::pActiveScripts);
        s->AddScriptToList(&CTheScripts::pIdleScripts);
        s->ShutdownThisScript();
    }
    if (Visit.step)
        *Visit.step = 0;  // kalau tidak lawatan seterusnya bermula di tengah: tanpa fade dan dengan kawalan, atau tak bermula langsung
    // selebihnya jalan keluar skrip tu sendiri
    CTouchInterface::DeleteWidget(CTouchInterface::WIDGET_SHOP);
    CMenuSystem::SwitchOffMenu(0);
    CMenuSystem::SwitchOffMenu(1);
    CHud::SetHelpMessage(NULL, NULL, true, false, false, 0);
    CShopping::RemoveLoadedShop();
    CTheScripts::bPlayerIsOffTheMap = FALSE;
    CTheScripts::bMiniGameInProgress = FALSE;
    CTheScripts::bDisplayNonMiniGameHelpMessages = TRUE;
    hud_again();
    if (!frozen)
        CWorld::Players[0].MakePlayerSafe(false, 10.0f);
    if (camera_orders() == Visit.camera_orders)
        camera_behind();
    if (car)
        release_car(car);
    if (Visit.area && CGame::currArea == Visit.area && interior_orders() == Visit.interior_orders)
    {
        interior(0);
        if (car && (car->GetPosition() - Visit.seen).Magnitude() < StillInside)
        {
            car->SetAreaCode(0);
            vehicle_position(Visit.id, Visit.door.x, Visit.door.y, Visit.door.z);
            car->SetHeading(Visit.heading);
        }
        // dikeluarkan dari kereta tanpa dipindahkan: bengkel tiada pintu untuk orang berjalan kaki
        if ((p->GetPosition() - Visit.seen).Magnitude() < StillInside)
            set_position(Visit.door.x - 2.0f * cosf(Visit.heading), Visit.door.y - 2.0f * sinf(Visit.heading), Visit.door.z);
    }
    return Visit.id;
}

// R5 CVehicle::SetPaintjob: arahan skrip GIVE_VEHICLE_PAINTJOB (CVehicle::SetRemap; nombor tanpa paintjob = buang)
void vehicle_paintjob(uint16_t id, uint8_t paintjob)
{
    CVehicle *v = vehicle_of(id);
    if (is_car(v) && paintjob <= 3)
        v->SetRemap(paintjob);
}

// R5 CVehicle::SetColor / UpdateColor: warna utama + kedua kenderaan GTA
void vehicle_colours(uint16_t id, uint8_t c1, uint8_t c2)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return;
    if (v->m_colour1 != c1)
        v->m_colour1 = c1;
    if (v->m_colour2 != c2)
        v->m_colour2 = c2;
}

bool vehicle_get_colours(uint16_t id, uint8_t &c1, uint8_t &c2)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return false;
    c1 = v->m_colour1;
    c2 = v->m_colour2;
    return true;
}

// vehicle_gta.cpp vehicle_create / vehicle_destroy: kenderaan addsiren
void siren_creating(bool on)
{
    SirenCreating = on;
}

void siren_add(const CVehicle *v)
{
    if (!v || SirenCount >= MaxSirens)
        return;
    Sirens[SirenCount].vehicle = v;
    Sirens[SirenCount].handle = CPools::GetVehiclePool().GetIndex((CVehicle *)v);
    ++SirenCount;
}

void siren_remove(const CVehicle *v)
{
    for (int i = 0; i < SirenCount; ++i)
        if (Sirens[i].vehicle == v)
        {
            Sirens[i] = Sirens[--SirenCount];
            return;
        }
}
}  // namespace game
}  // namespace mcsamp

// ---------------------------------------------------------------- pintu (source/doors README #33-#36, #199-#203)

// #33 CRunningScript::ProcessCommands2500To2599, opcode 09C6 (GTA: SET_ALL_CARS_IN_AREA_VISIBLE, kosong tanpa
// parameter). Skrip SA-MP (SAMP/main.scm + script.img: carmod1, kasino, payung terjun) guna 09C6 dengan 4 parameter:
// jenis, handle kenderaan, arg1, arg2 (R5 GameSetEventOpcode). Parameter mesti dibaca walau jenis bukan bengkel mod:
// kalau tak, skrip baca parameter sebagai opcode = skrip rosak. Jenis 1..4 dari kenderaan SA-MP dihantar (RPC 96).
extern "C" void mc_samp_script_event(void *script)
{
    if (!script || !mc_samp_active())
        return;
    ((CRunningScript *)script)->CollectParameters(4);
    const int32 type = ScriptParams[0], handle = ScriptParams[1];
    const uint32_t a1 = (uint32_t)ScriptParams[2], a2 = (uint32_t)ScriptParams[3];
    uint16_t id = NoVehicle;
    // CPool::GetAt tak semak hujung pool: handle dari skrip disemak dulu
    if (type >= 1 && type <= 4 && handle >= 0 && (handle >> 8) < CPools::GetVehiclePool().GetSize())
    {
        CVehicle *v = CPools::GetVehiclePool().GetAt(handle);
        if (v)
            id = mcsamp::game::vehicle_id_of(v);
        ShopScriptTells = true;
    }
    if (id != NoVehicle)
    {
        mcsamp::vehicle_mods_script_event((uint32_t)type, id, a1, a2);
        return;
    }
    if (ScriptEventLogs < 20)
    {
        ++ScriptEventLogs;
        mc_samp_log("SA-MP script event %d (%.8s): %s", (int)type, ((CRunningScript *)script)->ScriptName,
                    type >= 1 && type <= 4 ? "not a SA-MP vehicle, not sent" : "not a mod shop event, ignored");
    }
}

// #34 CRunningScript::ProcessCommands2500To2599, opcode 09D3 (GTA: IS_AMBIENT_CRIME_ENABLED, kosong tanpa keputusan).
// SA-MP (R5 GamePlayerDriverOpcode): syarat BENAR bila pemain sendiri BUKAN pemandu. carmod1 "if not 09D3" = hanya
// pemandu mula bengkel mod (dulu penumpang pun boleh, sebab keputusan syarat sebelum kekal).
extern "C" void mc_samp_script_not_driver(void *script)
{
    if (!script || !mc_samp_active())
        return;
    ((CRunningScript *)script)->UpdateCompareFlag(!driver_checked(script));
}

// #199-#203 bengkel mod dengan skrip telefon (mc_doors.h MC_SHOP_*). SA-MP menyisip 09C6 betul-betul sebelum SET_AREA_VISIBLE,
// selepas GIVE_VEHICLE_PAINTJOB dan BUY_ITEM, dan warna akhir selepas pemain memandu semula: tempat yang sama di sini.
extern "C" int mc_samp_mod_shop(void *script, int what, int value)
{
    if (!mc_samp_active() || !script || !shop_script(script))
        return 1;
    visit_step((const CRunningScript *)script, what, value);
    if (ShopScriptTells)
        return 1;
    if (what == MC_SHOP_DRIVER)
        return driver_checked(script);
    CPlayerPed *p = local_ped();
    const uint16_t id = local_driver(p) ? mcsamp::game::vehicle_id_of(p->m_pMyVehicle) : NoVehicle;
    if (id == NoVehicle)
        return 1;
    uint8_t c1, c2;
    switch (what)
    {
    case MC_SHOP_INSIDE:
        mcsamp::vehicle_mods_script_event(4, id, value ? 1 : 0, (uint32_t)value);
        break;
    case MC_SHOP_PAINTJOB:
        mcsamp::vehicle_mods_script_event(1, id, (uint32_t)value, 0);
        break;
    case MC_SHOP_BOUGHT:
        if (component_model((uint16_t)value))  // warna dan paintjob dibeli dengan nombor sendiri
            mcsamp::vehicle_mods_script_event(2, id, (uint32_t)value, 0);
        break;
    case MC_SHOP_CONTROL:
        if (value && mcsamp::game::vehicle_get_colours(id, c1, c2))
            mcsamp::vehicle_mods_script_event(3, id, c1, c2);
        break;
    }
    return 1;
}

// #35 SetEditableMaterialsCB (VehicleModelInfo.cpp), sebelum warna jadual ditulis ke bahan badan: warna 128-255 dari
// palet SA-MP (jadual GTA 128 warna sahaja, indeks 128+ baca memori lain = warna berubah ikut kenderaan lain, client
// lama 23 Okt). 1 = warna sudah ditulis.
extern "C" int mc_samp_vehicle_colour(int index, void *rgba)
{
    if (index < 128 || index > 255 || !rgba || !mc_samp_active())
        return 0;
    const uint32_t c = ExtraColours[index - 128];
    RwRGBA *col = (RwRGBA *)rgba;
    col->red = (RwUInt8)(c >> 16);
    col->green = (RwUInt8)(c >> 8);
    col->blue = (RwUInt8)c;
    return 1;
}

// #36 CVehicle::UsesSiren, baris pertama: kenderaan server addsiren = siren macam kenderaan polis (bunyi + butang hon
// hidup / matikan siren). R5 hook UsesSiren sama.
extern "C" int mc_samp_vehicle_siren(const void *vehicle)
{
    if (!SirenCreating && !SirenCount)
        return 0;
    if (!mc_samp_active())
        return 0;
    if (SirenCreating)
        return 1;
    for (int i = 0; i < SirenCount; ++i)
        if (Sirens[i].vehicle == vehicle)
            return CPools::GetVehiclePool().GetAt(Sirens[i].handle) == vehicle ? 1 : 0;
    return 0;
}
