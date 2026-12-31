// C++, tools/gta_harness/modshop_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Bengkel mod (S8a, pintu #199-#203): apa yang skrip carmod buat mesti sampai ke server (RPC 96) walaupun skrip tu versi telefon,
// yang tiada 09C6 / 09D3 SA-MP. Dua bahagian:
//   1. arahan GTA satu-satu lewat CRunningScript sebenar (tanpa data game, jalan di CI);
//   2. MC_SCRIPTS=<scriptv1.img telefon>: skrip carmod1 yang SEBENAR dari pintu Transfender sampai keluar semula.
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
static int &global(int index)
{
    return *(int *)&CTheScripts::ScriptSpace[index * 4];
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
    seats({CarModel});
    check(spawn(Car, CarModel, 100.0f, 100.0f, 20.0f) != NULL, "a car");
    commands();
    const std::vector<UInt8> code = entry(file(getenv("MC_SCRIPTS")), "CARMOD1.SCM");
    if (code.empty())
        printf("skipped: the phone's real script (MC_SCRIPTS=<scriptv1.img of the phone game>)\n");
    else
        real_script(code);
    own_events();
    printf("%d failed\n", Failed);
    return Failed != 0;
}
