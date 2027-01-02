// C++, tools/gta_harness/parachute.h, Linux x86_64. Skrip PLAYER_PARACHUTE versi telefon yang SEBENAR (MC_SCRIPTS=<scriptv1.img>, data game:
// tak pernah masuk repo, jadi CI langkau ujiannya), dijalankan oleh CRunningScript GTA. Dipakai parachute_check dan two_phones.
#pragma once
#include "Code/Control/script.h"
#include "Code/Core/Pools.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/ModelInfo/ClumpModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Objects/CutsceneObject.h"
#include "Code/Peds/copped.h"
#include "Code/Renderer/Streaming.h"

#include <cstring>
#include <strings.h>
#include <vector>

static const int ParachuteModel = 3131, SensorModel = 3132;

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

static CRunningScript Script;
static std::vector<UInt8> Code;
// false = tiada fail skrip
static bool load_parachute_script()
{
    Code = entry(file(getenv("MC_SCRIPTS")), "PLAYER_PARACHUTE.SCM");
    // nombor butang dalam fail lama (GTA 2.00) satu kurang dari GTA 2.10
    for (size_t i = 0; i + 5 <= Code.size(); ++i)
        if (Code[i + 1] == 0x0A && (Code[i] == 0x52 || Code[i] == 0x53) && Code[i + 2] == 5)
        {
            const int id = Code[i + 3] | Code[i + 4] << 8;
            if (id == CTouchInterface::WIDGET_PARACHUTE - 1 || id == CTouchInterface::WIDGET_LOOK - 1)
                Code[i + 3]++;
        }
    return !Code.empty();
}
static int &global(int index)
{
    return *(int *)&CTheScripts::ScriptSpace[index * 4];
}
static float &global_float(int index)
{
    return *(float *)&CTheScripts::ScriptSpace[index * 4];
}


static void make_parachute_models()
{
    CStreaming::ms_rwObjectInstances.Init(100);
    for (int model : {ParachuteModel, SensorModel})
    {
        CColModel *empty = new CColModel();  // payung tiada kolisi
        empty->SetBoundBoxMin(CVector(-0.5f, -0.5f, -0.5f));
        empty->SetBoundBoxMax(CVector(0.5f, 0.5f, 0.5f));
        empty->SetBoundOffset(CVector(0.0f, 0.0f, 0.0f));
        empty->SetBoundRadius(0.9f);
        CClumpModelInfo *mi = CModelInfo::AddClumpModel(model);
        mi->SetColModel(empty, false);
        mi->SetIsAnimated(1);  // bahagian "anim" fail IDE: GTA tak rehatkan objek ni
        CStreaming::ms_aInfoForModel[model].SetStatus(STRINFO_LOADED);
    }
    CStreaming::ms_aInfoForModel[371].SetStatus(STRINFO_LOADED);
    CTheScripts::UsedObjectArray[309].Index = ParachuteModel;
    CTheScripts::UsedObjectArray[338].Index = SensorModel;
}

static void start_parachute_script(CPed *ped)
{
    global(2) = 0;
    global(3) = CPools::GetPedPool().GetIndex(ped);
    // nilai yang main.scm beri (SA-MP): meluncur 5 m/s ke depan, turun 5 m/s, jatuh bebas paling laju 30 m/s
    global_float(2886) = 5.0f, global_float(2887) = -5.0f, global_float(2888) = 8.5f, global_float(2889) = -1.5f;
    global_float(2890) = -30.0f, global_float(2891) = 32.0f, global_float(2892) = 0.0f;
    Script.Init();
    Script.BaseAddressOfThisScript = Script.PCPointer = Code.data();
    Script.bIsThisAStreamedScript = TRUE;
    Script.bActive = TRUE;
}

static void run_parachute_script(int ms)
{
    Script.Locals[SCRIPT_LOCAL_TIMERA] += ms;
    Script.Locals[SCRIPT_LOCAL_TIMERA + 1] += ms;
    if (Script.bActive)
        Script.Process();
}

// CRenderer: payung yang nampak dapat rupanya bila hendak dilukis (skrip menunggu animasinya)
static void draw_parachutes()
{
    for (int i = CPools::GetObjectPool().GetSize() - 1; i >= 0; --i)
        if (CObject *o = CPools::GetObjectPool().GetSlot(i))
            if ((o->GetModelIndex() == ParachuteModel || o->GetModelIndex() == SensorModel) && o->m_nFlags.bIsVisible && !o->GetRwObject())
                o->CreateRwObject();
}
