// C++, tools/gta_harness/stand_ins.cpp, Linux x86_64. Pengganti kecil untuk benda yang tiada di sini: panggilan RenderWare
// yang perlukan enjin lukisan, log SA-MP dan skrin sentuh (nilai dari ujian: harness.h).
#include "tools/gta_harness/harness.h"

#include "source/samp/core/sync_report.h"

#include "Code/Audio/AudioEngine.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Pad.h"
#include "Code/Effects/fxSystem.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/Peds/Ped.h"
#include "Code/RwStuff/setup.h"

CVector2D TouchLook;
unsigned TouchButtons;
bool LogShown;
mcsamp::SyncMeter mcsamp::SyncOnFoot, mcsamp::SyncDriving;  // diisi jambatan (teras tiada di sini)
const double *LogClock;  // two_phones: masa babak dan telefon di hadapan setiap baris log
const char *LogName = "";

RwCamera *RwCameraSetNearClipPlane(RwCamera *c, RwReal n)
{
    c->nearPlane = n;
    return c;
}

RwCamera *RwCameraSetFarClipPlane(RwCamera *c, RwReal f)
{
    c->farPlane = f;
    return c;
}

RwFrame *RwFrameOrthoNormalize(RwFrame *f)
{
    return f;
}

RwFrame *RwFrameUpdateObjects(RwFrame *f)
{
    f->ltm = f->modelling;
    return f;
}

RwMatrix *RwFrameGetLTM(RwFrame *f)
{
    return &f->ltm;
}

static RwV3d transform(const RwV3d &v, const RwMatrix &m, float w)
{
    RwV3d r;
    r.x = v.x * m.right.x + v.y * m.up.x + v.z * m.at.x + w * m.pos.x;
    r.y = v.x * m.right.y + v.y * m.up.y + v.z * m.at.y + w * m.pos.y;
    r.z = v.x * m.right.z + v.y * m.up.z + v.z * m.at.z + w * m.pos.z;
    return r;
}

RwV3d *RwV3dTransformVector(RwV3d *out, const RwV3d *in, const RwMatrix *m)
{
    *out = transform(*in, *m, 0.0f);
    return out;
}

RwV3d *RwV3dTransformPoint(RwV3d *out, const RwV3d *in, const RwMatrix *m)
{
    *out = transform(*in, *m, 1.0f);
    return out;
}

RwV3d *RwV3dTransformVectors(RwV3d *out, const RwV3d *in, RwInt32 n, const RwMatrix *m)
{
    for (RwInt32 i = 0; i < n; ++i)
        out[i] = transform(in[i], *m, 0.0f);
    return out;
}

RwV3d *RwV3dTransformPoints(RwV3d *out, const RwV3d *in, RwInt32 n, const RwMatrix *m)
{
    for (RwInt32 i = 0; i < n; ++i)
        out[i] = transform(in[i], *m, 1.0f);
    return out;
}

RwMatrix *RwMatrixCreate()
{
    RwMatrix *m = (RwMatrix *)calloc(1, sizeof(RwMatrix));
    m->right.x = m->up.y = m->at.z = 1.0f;
    return m;
}

RwBool RwMatrixDestroy(RwMatrix *m)
{
    free(m);
    return TRUE;
}

RwReal _rwSqrt(const RwReal n)  // jadual akar tak dimuat
{
    return std::sqrt(n);
}

RwReal _rwInvSqrt(const RwReal n)
{
    return 1.0f / std::sqrt(n);
}

// Kereta yang menyentuh jalan atau kereta lain: tiada bunyi, tiada percikan
void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}

void FxSystem_c::AddParticle(RwV3d *, RwV3d *, float, FxPrtMult_c *, float, float, float, bool8)
{
}

void FxSystem_c::AddParticle(RwMatrix *, RwV3d *, float, FxPrtMult_c *, float, float, float, bool8)
{
}

// Tiada rangka (model): semua tulang = tengah ped
void CPed::GetBonePosition(RwV3d &out, uint32, bool)
{
    const CVector &p = GetPosition();
    out.x = p.x;
    out.y = p.y;
    out.z = p.z;
}

#ifndef MC_PC_CONTROLS  // ujian PC: butang dan pintu GTA sebenar
// Peraturan GTA dikekalkan: pad dimatikan = tiada sentuhan. Butang sebenar (touch.h, CreateAll) = sama dengan kod GTA
bool CTouchInterface::IsTouched(CTouchInterface::WidgetIDs id, CVector2D *out, int frames)
{
    if (CWidget *w = m_pWidgets[id])
    {
        if (CPad::GetPad(0)->DisablePlayerControls != 0 && !(w->m_nFlags & WIDGET_FLAG_ENABLED_IN_CUTSCENE))
            return false;
        if (frames > 0)
        {
            w->SetEnabled(true);
            w->m_nFrameCount = frames > w->m_nFrameCount ? frames : w->m_nFrameCount;
        }
        return w->IsTouched(out);
    }
    if (CPad::GetPad(0)->DisablePlayerControls != 0)
        return false;
    if (id == WIDGET_LOOK)
    {
        if (out)
            *out = TouchLook;
        return TouchLook.x != 0.0f || TouchLook.y != 0.0f;
    }
    return (id == WIDGET_VC_SHOOT && (TouchButtons & TouchShoot)) || (id == WIDGET_ENTER_TARGETING && (TouchButtons & TouchAim)) ||
           (id == WIDGET_SPRINT && (TouchButtons & TouchSprint));
}
#endif

extern "C" void mc_samp_log(const char *format, ...)
{
    if (!LogShown)
        return;
    va_list a;
    va_start(a, format);
    if (LogClock)
        printf("%8.0f %s", *LogClock, LogName);
    else
        printf("    ");
    printf(" [SAMP] ");
    vprintf(format, a);
    printf("\n");
    va_end(a);
}
