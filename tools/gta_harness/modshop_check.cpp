// C++, tools/gta_harness/modshop_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Bengkel mod (S8a, pintu #199-#203): apa yang skrip carmod buat mesti sampai ke server (RPC 96) walaupun skrip tu versi telefon,
// yang tiada 09C6 / 09D3 SA-MP. Dua bahagian:
//   1. arahan GTA satu-satu lewat CRunningScript sebenar (tanpa data game, jalan di CI);
//   2. MC_SCRIPTS=<scriptv1.img telefon>: skrip carmod1 yang SEBENAR dari pintu Transfender sampai keluar semula.
// Dua-dua juga: server mengeluarkan dia dari kereta di dalam bengkel (game::mod_shop_process).
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/vehicles.h"

#include "source/samp/core/vehicle_mods.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Control/entryexits.h"
#include "Code/Control/script.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Game.h"
#include "Code/Peds/copped.h"
#include "Code/Control/shopping.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/hud.h"

#include <algorithm>
#include <vector>

static int Active = 1;
extern "C" int mc_samp_active(void)
{
    return Active;
}

struct Event
{
    uint32_t type;
    uint16_t id;
    uint32_t a1, a2;
    bool operator==(const Event &e) const
    {
        return type == e.type && id == e.id && a1 == e.a1 && a2 == e.a2;
    }
};
static std::vector<Event> Events;
namespace mcsamp
{
void vehicle_mods_script_event(uint32_t type, uint16_t id, uint32_t a1, uint32_t a2)
{
    Events.push_back(Event{type, id, a1, a2});
    printf("     event %u: vehicle %u, %d, %d\n", type, id, (int)a1, (int)a2);
}
}  // namespace mcsamp

// ---- kedai: harga dan senarai barang dari shopping.dat tak diperlukan
void CShopping::Buy(uint32, int32)
{
}
void CShopping::LoadPrices(const char *)
{
}
void CShopping::LoadShop(const char *)
{
}
void CShopping::RestoreVehicleMods()
{
}
void CStreaming::RemoveBuildingsNotInArea(int32)
{
}
void CStreaming::LoadScene(const CVector &)
{
}
void CTouchInterface::CreateShopWidget(const char *pszTitle, const char **pszEntries, int nNumEntries, WidgetPosition &WidgetPos, bool bShowThumbs)
{
}
void CEntryExitManager::SetEnabledByName(const char *, bool)
{
}

// ---- komponen: model 3D tiada di sini, senarainya sahaja
int32 CVehicle::AddVehicleUpgrade(int32 id)
{
    int16 *at = std::find(m_upgrades, m_upgrades + 15, (int16)-1);
    if (at != m_upgrades + 15)
        *at = (int16)id;
    return -1;
}
void CVehicle::RemoveVehicleUpgrade(int32 id)
{
    std::replace(m_upgrades, m_upgrades + 15, (int16)id, (int16)-1);
}

static const int FrameMs = 20;
static CRunningScript Script;

// ---- skrip kecil
struct Writer
{
    std::vector<UInt8> code;
    Writer &op(int number)
    {
        code.push_back((UInt8)number), code.push_back((UInt8)(number >> 8));
        return *this;
    }
    Writer &value(int v)
    {
        code.push_back(1);
        for (int i = 0; i < 4; ++i)
            code.push_back((UInt8)(v >> (i * 8)));
        return *this;
    }
    Writer &name(const char *text)
    {
        char label[8] = {};
        strncpy(label, text, 8);
        code.push_back(9);
        code.insert(code.end(), label, label + 8);
        return *this;
    }
};

static void run(const Writer &w)  // semua arahan dalam w, satu demi satu
{
    static std::vector<UInt8> code;  // skrip simpan penunjuk
    code = w.code;
    Script.BaseAddressOfThisScript = Script.PCPointer = code.data();
    while (Script.PCPointer < code.data() + code.size())
        Script.ProcessOneCommand();
}

static bool only(std::initializer_list<Event> want)
{
    const bool same = Events == std::vector<Event>(want);
    Events.clear();
    return same;
}

static const uint16_t Car = 30, Other = 31;
static const int CarModel = 400, Nitro = 1010;

static void commands()
{
    const int me = CPools::GetPedPool().GetIndex(Own), car = CPools::GetVehiclePool().GetIndex(game::vehicle_of(Car));
    Script.Init();
    run(Writer().op(0x03A4).name("CARMOD"));
    check(!strncmp(Script.ScriptName, "carmod", 8), "the script calls itself \"%.8s\"", Script.ScriptName);

    run(Writer().op(0x00DF).value(me));
    check(Script.CmpFlag == FALSE, "on foot: no mod shop");
    game::put_in_vehicle(Car, 0);
    run(Writer().op(0x00DF).value(me));
    check(Script.CmpFlag == TRUE, "driver: the mod shop may start");
    run(Writer().op(0x04BB).value(2));
    check(only({{4, Car, 1, 2}}), "inside Loco Low Co");
    run(Writer().op(0x06ED).value(car).value(1));
    check(only({{1, Car, 1, 0}}), "paintjob 1");
    run(Writer().op(0x06ED).value(car).value(-1));
    check(only({{1, Car, (uint32_t)-1, 0}}), "paintjob removed");
    run(Writer().op(0x0790).value(Nitro).op(0x0790).value(90));
    check(only({{2, Car, Nitro, 0}}), "component 1010 bought (a color has its own number and is not a component)");
    game::vehicle_colours(Car, 3, 7);
    run(Writer().op(0x04BB).value(0).op(0x01B4).value(0).value(1));
    check(only({{4, Car, 0, 0}, {3, Car, 3, 7}}), "outside again, then the final colors");

    game::put_in_vehicle(Car, 1);
    run(Writer().op(0x00DF).value(me));
    check(Own->m_pMyVehicle == game::vehicle_of(Car) && Script.CmpFlag == FALSE, "passenger: no mod shop (GTA alone would start it)");
    run(Writer().op(0x04BB).value(1));
    check(only({}), "a passenger never sends mod shop events");

    CRunningScript carmod = Script;
    Script.Init();
    run(Writer().op(0x03A4).name("AMMUNAT").op(0x00DF).value(me));
    check(Script.CmpFlag == TRUE, "other scripts keep GTA's own answer");
    game::put_in_vehicle(Car, 0);
    run(Writer().op(0x04BB).value(0));
    check(only({}), "other scripts send nothing");
    Script = carmod;
    Active = 0;
    game::put_in_vehicle(Car, 1);
    run(Writer().op(0x00DF).value(me).op(0x04BB).value(1));
    check(Script.CmpFlag == TRUE && only({}), "SA-MP switched off: GTA as it was");
    Active = 1;
}

static void running(std::vector<UInt8> &code)  // skrip berjalan dalam senarai GTA, macam START_NEW_STREAMED_SCRIPT
{
    for (CRunningScript **list : {&CTheScripts::pActiveScripts, &CTheScripts::pIdleScripts})
        for (CRunningScript *s = *list, *next; s; s = next)
        {
            next = s->pNext;
            if (s == &Script)
                s->RemoveScriptFromList(list);
        }
    Script.Init();
    Script.BaseAddressOfThisScript = Script.PCPointer = code.data();
    Script.bIsThisAStreamedScript = TRUE;
    Script.bActive = TRUE;
    Script.AddScriptToList(&CTheScripts::pActiveScripts);
    ((streamed_script_struct *)&CTheScripts::StreamedScripts)[2].pStreamedScriptMemory = code.data();  // ahli pertama, private
    CTheScripts::StreamedScripts.SetNumUsersOfStreamedScript(2, 1);
}

// Semua yang skrip bengkel pegang mesti dipulangkan: kawalan, kamera, peta, kawasan, kereta, dan skrip tu sendiri (skrip utama GTA
// memulakan yang baru bila dia ke bengkel lagi: pengguna skrip mesti 0)
static bool let_go(const char *when, bool server_freeze = false)
{
    const CVehicle *car = game::vehicle_of(Car);
    const bool script = !Script.bActive && CTheScripts::StreamedScripts.GetNumUsersOfStreamedScript(2) == 0 && CTheScripts::pActiveScripts != &Script;
    const bool controls = ((CPad::GetPad(0)->DisablePlayerControls & 0x20) != 0) == server_freeze && Own->m_nPhysicalFlags.bNotDamagedByBullets == server_freeze;
    const bool map = !CTheScripts::bPlayerIsOffTheMap && !CHud::bScriptDontDisplayRadar && !CTheScripts::bMiniGameInProgress;
    const bool same_car = !car || (car->m_eDoorLockState == CARLOCK_UNLOCKED && car->m_upgrades[0] == -1 && car->m_colour1 == 4 && car->m_colour2 == 5);
    check(script && controls && map && same_car, "%s: script ended %d, controls %d, map and radar %d, the car as it was %d", when, script, controls, map, same_car);
    return script && controls && map && same_car;
}

static const CVector ShopPlace(617.5f, -74.9f, 998.0f);  // di dalam, interior 2
static std::vector<UInt8> Small(64, 0);

static int &global(int index)
{
    return *(int *)&CTheScripts::ScriptSpace[index * 4];
}

// IF langkah == 0, GOTO_IF_FALSE, SET_PLAYER_CONTROL 0: susunan skrip carmod di setiap pintu
static const int Step = 9000;
static std::vector<UInt8> at_the_door()
{
    const UInt8 lo = (UInt8)(Step * 4), hi = (UInt8)(Step * 4 >> 8);
    return {0x38, 0, 2, lo, hi, 4, 0, 0x4D, 0, 1, 0, 0, 0, 0, 0xB4, 1, 2, 8, 0, 4, 0};
}

static void visit(bool door = false)  // pemandu, di dalam, sedang mencuba nitro yang belum dibeli
{
    const int car = CPools::GetVehiclePool().GetIndex(game::vehicle_of(Car));
    game::interior(0);
    game::vehicle_position(Car, 100.0f, 100.0f, 20.0f);
    game::vehicle_of(Car)->SetHeading(0.0f);
    game::vehicle_of(Car)->SetCarDoorLocks(CARLOCK_UNLOCKED);
    game::vehicle_colours(Car, 4, 5);
    game::set_controllable(true);
    game::put_in_vehicle(Car, 0);
    running(Small);
    strcpy(Script.ScriptName, "carmod");
    const CRunningScript kept = Script;
    Writer control;
    if (door)
    {
        global(2) = global(Step) = 0;
        control.code = at_the_door();
    }
    else
        control.op(0x01B4).value(0).value(0);
    run(control);
    run(Writer().op(0x09BD).value(1).op(0x020A).value(car).value(4).op(0x0581).value(0).op(0x057E).value(1).op(0x04BB).value(2));
    Script.PCPointer = kept.PCPointer;
    Script.BaseAddressOfThisScript = kept.BaseAddressOfThisScript;
    game::vehicle_of(Car)->SetAreaCode(2);
    Own->SetAreaCode(2);
    game::vehicle_of(Car)->SetPosition(ShopPlace);
    Own->SetPosition(ShopPlace);
    game::vehicle_of(Car)->AddVehicleUpgrade(Nitro);
    game::vehicle_colours(Car, 9, 9);
    TheCamera.m_bRestoreByJumpCut = FALSE;
    check(game::mod_shop_process(false) == 0xFFFF && (CPad::GetPad(0)->DisablePlayerControls & 0x20) && CGame::currArea == 2, "in the shop at the wheel: nothing is touched");
}

static void taken_out()
{
    visit();
    game::set_position(500.0f, 500.0f, 20.0f);
    check(game::mod_shop_process(false) == Car, "SetPlayerPos inside a mod shop: the visit is over");
    let_go("SetPlayerPos");
    check(CGame::currArea == 0 && (Own->GetPosition() - CVector(500.0f, 500.0f, 20.0f)).Magnitude() < 1.5f && TheCamera.m_bRestoreByJumpCut,
          "  outside where the server put him (%.1f, %.1f), camera behind him", Own->GetPosition().x, Own->GetPosition().y);
    check(game::mod_shop_process(false) == 0xFFFF, "  once only");

    visit();
    Own->GetPedIntelligence()->FlushImmediately(true);  // RemovePlayerFromVehicle, di tempat yang sama
    game::mod_shop_process(false);
    let_go("RemovePlayerFromVehicle");
    const CVector me = Own->GetPosition(), car = game::vehicle_of(Car)->GetPosition();
    check(CGame::currArea == 0 && (me - CVector(98.0f, 100.0f, 20.0f)).Magnitude() < 1.5f && (car - CVector(100.0f, 100.0f, 20.0f)).Magnitude() < 1.5f,
          "  he (%.1f, %.1f, %.1f) and the car (%.1f, %.1f, %.1f) are back at the door", me.x, me.y, me.z, car.x, car.y, car.z);

    visit();
    game::interior(2);  // rumah dalam interior nombor yang sama
    game::set_controllable(false);
    game::set_position(2468.8f, -1698.2f, 1013.5f);
    game::camera_position(10.0f, 10.0f, 30.0f);
    game::camera_look_at(0.0f, 0.0f, 20.0f, 2);
    TheCamera.m_bRestoreByJumpCut = FALSE;
    game::mod_shop_process(true);
    let_go("the server moved him to a house, froze him and set the camera", true);
    check(CGame::currArea == 2 && (Own->GetPosition() - CVector(2468.8f, -1698.2f, 1013.5f)).Magnitude() < 1.5f && !TheCamera.m_bRestoreByJumpCut,
          "  interior, place, freeze and camera of the server stay");
    game::set_controllable(true);
    game::interior(0);

    visit();
    game::vehicle_remove_component(Car, Nitro);  // OnVehicleMod return 0
    game::vehicle_destroy(Car);
    check(game::mod_shop_process(false) == Car, "DestroyVehicle: the visit is over");
    let_go("DestroyVehicle");
    spawn(Car, CarModel, 100.0f, 100.0f, 20.0f);

    visit();
    Own->m_nHealth = 0.0f;
    Own->GetPedIntelligence()->FlushImmediately(true);
    check(game::mod_shop_process(false) == 0xFFFF, "dead inside: wait for the spawn");
    Own->m_nHealth = 100.0f;
    game::interior(0);
    game::set_position(1500.0f, 1500.0f, 20.0f);  // spawn
    game::mod_shop_process(false);
    let_go("spawned again");
    check((Own->GetPosition() - CVector(1500.0f, 1500.0f, 20.0f)).Magnitude() < 1.5f, "  at his spawn point");

    visit();
    run(Writer().op(0x0790).value(Nitro));  // dibeli: kekal di kereta
    game::set_position(500.0f, 500.0f, 20.0f);
    game::mod_shop_process(false);
    check(game::vehicle_of(Car)->m_upgrades[0] == Nitro, "a part he paid for stays on the car");
    game::vehicle_remove_component(Car, Nitro);

    visit(true);
    global(Step) = 3;
    global(Step + 1) = 7;
    game::set_position(500.0f, 500.0f, 20.0f);
    game::mod_shop_process(false);
    check(global(Step) == 0 && global(Step + 1) == 7, "the next visit starts at its first step (%d)", global(Step));
    game::vehicle_remove_component(Car, Nitro);

    visit();
    run(Writer().op(0x04BB).value(0).op(0x01B4).value(0).value(1));
    game::set_position(500.0f, 500.0f, 20.0f);
    check(game::mod_shop_process(false) == 0xFFFF && Script.bActive, "after he drove out by himself nothing is ended");
    CTheScripts::bPlayerIsOffTheMap = FALSE;
    CTheScripts::bMiniGameInProgress = FALSE;
    game::vehicle_of(Car)->SetCarDoorLocks(CARLOCK_UNLOCKED);
    game::vehicle_remove_component(Car, Nitro);
    game::local_hud(true);
    Events.clear();
}

// skrip SA-MP PC (script.img 0.3.7) menghantar sendiri lewat 09C6: satu kejadian = satu event
static void own_events()
{
    const int car = CPools::GetVehiclePool().GetIndex(game::vehicle_of(Car));
    game::put_in_vehicle(Car, 0);
    run(Writer().op(0x09C6).value(4).value(car).value(1).value(1).op(0x04BB).value(1));
    check(only({{4, Car, 1, 1}}), "a SA-MP script that tells by itself (09C6): not told twice");
}

// ---- skrip telefon sebenar
static std::vector<UInt8> file(const char *path)
{
    std::vector<UInt8> d;
    if (FILE *f = path ? fopen(path, "rb") : NULL)
    {
        UInt8 b[65536];
        for (size_t n; (n = fread(b, 1, sizeof(b), f)) > 0;)
            d.insert(d.end(), b, b + n);
        fclose(f);
    }
    return d;
}
static UInt32 u32(const UInt8 *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (UInt32)p[3] << 24;
}
static std::vector<UInt8> entry(const std::vector<UInt8> &img, const char *name)  // arkib IMG "VER2"
{
    if (img.size() < 8 || memcmp(img.data(), "VER2", 4) != 0)
        return {};
    for (UInt32 i = 0; i < u32(&img[4]); ++i)
    {
        const UInt8 *e = &img[8 + i * 32];
        if (strncasecmp((const char *)e + 8, name, 24) != 0)
            continue;
        const size_t at = (size_t)u32(e) * 2048, size = (size_t)(e[4] | e[5] << 8) * 2048;
        return std::vector<UInt8>(img.begin() + at, img.begin() + at + size);
    }
    return {};
}
static void frame()
{
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    TheCamera.ProcessFade();
    for (int timer : {SCRIPT_LOCAL_TIMERA, SCRIPT_LOCAL_TIMERA + 1})
        Script.Locals[timer] += FrameMs;
    if (Script.bActive && getenv("MC_TRACE"))
    {
        while (true)
        {
            const int at = (int)(Script.PCPointer - Script.BaseAddressOfThisScript);
            const int number = *(UInt16 *)Script.PCPointer;
            const bool stop = Script.ProcessOneCommand();
            printf("     %5d: %04X -> %d\n", at, number, Script.CmpFlag);
            if (stop)
                break;
        }
    }
    else if (Script.bActive)
        Script.Process();
}

// pemboleh ubah carmod1 telefon: $11435 = kedai (0 pintu, 1.. dalam), $11436 = langkahnya
static void real_script(std::vector<UInt8> code)
{
    const CVector door(1042.01f, -1019.93f, 31.127f);  // Transfender, Los Santos
    make_floor(door.x, door.y, door.z - 1.0f);
    CVehicle *car = game::vehicle_of(Car);
    car->SetPosition(door);
    car->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    global(2) = 0;
    global(3) = CPools::GetPedPool().GetIndex(Own);
    auto start = [&]() {
        Script.Init();
        Script.BaseAddressOfThisScript = Script.PCPointer = code.data();
        Script.bIsThisAStreamedScript = TRUE;
        Script.bActive = TRUE;
        CGame::currArea = (eVisibleArea)0;
        Events.clear();
    };
    game::put_in_vehicle(Car, 1);
    start();
    for (int i = 0; i < 200; ++i)
        frame();
    check(global(11435) == 0 && CGame::currArea == 0 && only({}), "real script, passenger: nothing happens at the door");

    game::put_in_vehicle(Car, 0);
    start();
    int frames = 0;
    while (CGame::currArea == 0 && ++frames < 400)
        frame();
    check(CGame::currArea == 1 && only({{4, Car, 1, 1}}), "real script, driver: inside Transfender after %.1f s", frames * FrameMs / 1000.0f);
    for (int i = 0; i < 1500 && global(11435) != 3; ++i)
        frame();
    check(global(11435) == 3 && only({}), "the shop's menu is up (state %d, step %d)", global(11435), global(11436));
    game::vehicle_colours(Car, 6, 1);
    global(11436) = 1;  // butang keluar
    for (int i = 0; i < 400 && global(11436) != 4; ++i)
        frame();
    check(CGame::currArea == 0 && only({{4, Car, 0, 0}, {3, Car, 6, 1}}), "out again: the server hears that he left and the final colors");
}

// Skrip telefon sebenar: server mengeluarkan dia di setiap langkah bengkel
static void real_script_taken_out(std::vector<UInt8> code)
{
    const CVector door(1042.01f, -1019.93f, 31.127f);
    struct
    {
        int state, step;
    } const places[] = {{2, -1}, {3, -1}, {3, 2}, {3, 5}, {4, 1}, {5, 1}, {5, 2}, {5, 3}, {5, 4}};  // -1 = langkah yang ada
    for (const auto &place : places)
    {
        game::interior(0);
        game::set_controllable(true);
        game::vehicle_position(Car, door.x, door.y, door.z);
        game::vehicle_colours(Car, 4, 5);
        game::put_in_vehicle(Car, 0);
        global(11435) = global(11436) = 0;
        running(code);
        const int reach = place.state < 3 ? place.state : 3;
        int n = 0;
        while (global(11435) != reach && ++n < 2000)
            frame(), game::mod_shop_process(false);
        check(global(11435) == reach && CGame::currArea == 1 && (CPad::GetPad(0)->DisablePlayerControls & 0x20), "real script, state %d after %.1f s: in the shop, no controls", reach, n * FrameMs / 1000.0f);
        global(11435) = place.state;
        if (place.step >= 0)
            global(11436) = place.step;
        const int step = global(11436);
        game::set_position(500.0f, 500.0f, 20.0f);
        for (int i = 0; i < 100; ++i)
            frame(), game::mod_shop_process(false);
        let_go("real script, SetPlayerPos inside");
        check(CGame::currArea == 0 && global(11436) == 0, "  outside (state %d, step %d -> %d)", place.state, step, global(11436));
        // kereta lain di jalan: bengkel tak terbuka di situ
        game::put_in_vehicle(Car, 0);
        game::vehicle_position(Car, 500.0f, 500.0f, 20.0f);
        for (int i = 0; i < 300; ++i)
            frame(), game::mod_shop_process(false);
        check(CGame::currArea == 0 && !(CPad::GetPad(0)->DisablePlayerControls & 0x20), "  driving again in the street: no shop there");
        // dan bengkel masih boleh dipakai, dari langkah pertamanya: kawalan diambil dulu, skrin gelap, baru masuk
        game::vehicle_position(Car, door.x, door.y, door.z);
        running(code);
        bool dark = false;
        for (n = 0; n < 2000 && CGame::currArea == 0; ++n)
            frame(), game::mod_shop_process(false), dark = dark || (!CGame::currArea && TheCamera.GetFading());
        check(CGame::currArea == 1 && dark && (CPad::GetPad(0)->DisablePlayerControls & 0x20), "  the shop opens again after %.1f s, without controls, after a fade (%d)", n * FrameMs / 1000.0f, dark);
        for (; n < 2000 && global(11435) != 3; ++n)
            frame(), game::mod_shop_process(false);
        check(global(11435) == 3, "  and its menu after %.1f s", n * FrameMs / 1000.0f);
        game::set_position(500.0f, 500.0f, 20.0f);
        check(game::mod_shop_process(false) == Car, "  and it can be ended again");
    }
    Events.clear();
}

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    LogShown = getenv("MC_LOG") != NULL;
    start_game();
    start_vehicles();
    handling(CarModel, VEHICLE_TYPE_CAR, VT_LANDSTAL, 1700.0f, 5000.0f);
    // data/carmods.dat: kereta ni boleh dipasang nitro sahaja (tanpa apa-apa: "we can't work on that here")
    CModelInfo::AddAtomicModel(Nitro);
    ((CVehicleModelInfo *)CModelInfo::GetModelInfo(CarModel))->SetVehicleUpgrade(0, Nitro);
    make_floor(Own->GetPosition().x, Own->GetPosition().y, Own->GetPosition().z - 1.0f);
    CPlayerPed::SetupPlayerPed(0);
    Own = CWorld::Players[0].pPed;
    Own->m_nHealth = 100.0f;
    seats({CarModel});
    check(spawn(Car, CarModel, 100.0f, 100.0f, 20.0f) != NULL, "a car");
    commands();
    taken_out();
    const std::vector<UInt8> code = entry(file(getenv("MC_SCRIPTS")), "CARMOD1.SCM");
    if (code.empty())
        printf("skipped: the phone's real script (MC_SCRIPTS=<scriptv1.img of the phone game>)\n");
    else
    {
        real_script(code);
        real_script_taken_out(code);
    }
    own_events();
    printf("%d failed\n", Failed);
    return Failed != 0;
}
