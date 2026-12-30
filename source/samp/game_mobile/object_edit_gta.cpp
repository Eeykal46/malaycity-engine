// C++, source/samp/game_mobile/object_edit_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S13 jambatan pilih + edit objek (game.h bahagian S13; teras object_edit.cpp + gizmo.cpp urus keadaan, matematik dan
// bentuk). Ikut client Android lama (java/editobject.cpp UJI37: unjuran CSprite::CalcScreenCoors, sentuhan diambil dalam
// AND_TouchEvent_hook; malaycity/mc_ui.cpp SelectTap) tetapi tanpa hook:
// - sentuhan: pintu #49 dalam CTouchInterface::Clear (awal gelung jari baru ditekan). Jari pada pemegang dilangkau GTA,
//   jadi tiada widget dapat InitialTouch (kamera / kayu bedik tak bergerak) dan jari lain tetap pusing kamera;
// - lukisan: pas 2D GTA (pintu #2) sekumpulan segi tiga bertekstur (RwIm2D), atlas alfa teras. Matriks kamera sama
//   frame dengan dunia 3D, jadi pemegang melekat pada objek walaupun kamera berpusing;
// - butang tindakan GTA (tembak, lompat / lari, naik kenderaan, tukar senjata, ...) dimatikan setiap frame macam
//   CTouchInterface::Update buat bila DisablePlayerControls, kecuali kayu bedik, seret kamera, radar dan HUD.
#include "../core/game.h"
#include "../core/object_edit.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Collision/ColPoint.h"
#include "Code/Core/Camera.h"
#include "Code/Core/World.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Objects/Object.h"
#include "Code/Renderer/Sprite.h"
#include "Code/Renderer/sprite2d.h"
#include "Code/RwStuff/handy.h"
#include "Code/skeleton/skeleton.h"
#include "RWMBR/SDK/src/batextur.h"

namespace
{
constexpr int MaxQuads = 64;  // 25 segi empat gizmo + 4 kurungan

// widget tindakan yang disorok semasa edit / pilih objek
const CTouchInterface::WidgetIDs ActionWidgets[] = {
    CTouchInterface::WIDGET_ENTER_CAR,          CTouchInterface::WIDGET_ATTACK,
    CTouchInterface::WIDGET_PHONE,              CTouchInterface::WIDGET_GIFT,
    CTouchInterface::WIDGET_KISS,               CTouchInterface::WIDGET_CAR_SHOOT,
    CTouchInterface::WIDGET_DROP_ITEM,          CTouchInterface::WIDGET_VEHICLE_SHOOT_LEFT,
    CTouchInterface::WIDGET_VEHICLE_SHOOT_RIGHT, CTouchInterface::WIDGET_ENTER_TARGETING,
    CTouchInterface::WIDGET_EXIT_TARGETING,     CTouchInterface::WIDGET_VC_SHOOT,
    CTouchInterface::WIDGET_VC_SHOOT_ALT,       CTouchInterface::WIDGET_AIR_GUN,
    CTouchInterface::WIDGET_ROCKET,             CTouchInterface::WIDGET_VEHICLE_BOMB,
    CTouchInterface::WIDGET_SWAP_WEAPONS,       CTouchInterface::WIDGET_BUTTON_SPRINT,
    CTouchInterface::WIDGET_BUTTON_CROUCH,      CTouchInterface::WIDGET_BUTTON_DIVE,
    CTouchInterface::WIDGET_BUTTON_SWIM,        CTouchInterface::WIDGET_GRAB,
    CTouchInterface::WIDGET_SPRINT,             CTouchInterface::WIDGET_RESPONSE,
    CTouchInterface::WIDGET_GANG_REGION,
};

bool ControlsHidden;
RwTexture *Atlas;
unsigned AtlasGeneration;
bool AtlasFailed;
mcsamp::GizmoDraw Quads;
RwIm2DVertex Vertices[MaxQuads * 4];
RwImVertexIndex Indices[MaxQuads * 6];

void hide_action_widgets()
{
    for (CTouchInterface::WidgetIDs id : ActionWidgets)
    {
        CWidget *w = CTouchInterface::GetWidget(id);
        if (w)
            w->SetEnabled(false);
    }
}

void copy(float out[3], const CVector &v)
{
    out[0] = v.x;
    out[1] = v.y;
    out[2] = v.z;
}

bool upload(const mcsamp::GizmoAtlas &a)
{
    if (Atlas && AtlasGeneration == a.generation())
        return true;
    if (AtlasFailed)
        return false;
    if (Atlas)
        RwTextureDestroy(Atlas);
    Atlas = mcsamp::game::alpha_texture(a.alpha(), a.width(), a.height());
    if (!Atlas)
    {
        AtlasFailed = true;
        mc_samp_log("object editor: atlas texture %dx%d could not be created, the handles are not drawn", a.width(),
                    a.height());
        return false;
    }
    AtlasGeneration = a.generation();
    mc_samp_log("object editor: atlas texture %dx%d (scale %.2f, screen %dx%d)", a.width(), a.height(),
                (double)a.scale(), (int)RsGlobal.screenWidth, (int)RsGlobal.screenHeight);
    return true;
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool world_to_screen(const float world[3], float &x, float &y)
{
    const RwV3d in = {world[0], world[1], world[2]};
    RwV3d out = {0.0f, 0.0f, 0.0f};
    CSprite::CalcScreenCoors(in, &out, NULL, NULL, false, false);
    x = out.x;
    y = out.y;
    return out.z >= 1.0f;  // client lama: z < 1 = belakang / rapat kamera
}

void camera_pose(CameraPose &c)
{
    const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
    CVector forward = cam.Front, up = cam.Up;
    forward.Normalise();
    CVector right = CrossProduct(forward, up);
    right.Normalise();
    up = CrossProduct(right, forward);
    copy(c.pos, TheCamera.GetPosition());
    copy(c.right, right);
    copy(c.forward, forward);
    copy(c.up, up);
}

bool object_pose(uint16_t id, ObjectPose &pose)
{
    CObject *o = object_entity(id);
    if (!o)
        return false;
    CMatrix &m = o->GetMatrix();  // GetTranslate const dalam source GTA tiada isi
    copy(pose.pos, m.GetTranslate());
    copy(pose.right, m.GetRight());
    copy(pose.forward, m.GetForward());
    copy(pose.up, m.GetUp());
    copy(pose.speed, CVector(0.0f, 0.0f, 0.0f));
    return true;
}

bool object_corners(uint16_t id, float corner[8][3])
{
    CObject *o = object_entity(id);
    CBaseModelInfo *mi = o ? CModelInfo::GetModelInfo(o->GetModelIndex()) : NULL;
    if (!mi)
        return false;
    CVector low(-0.5f, -0.5f, -0.5f), high(0.5f, 0.5f, 0.5f);  // kolisi tiada: kotak 1 m
    if (mi->HasColModel() && mi->GetColModel().GetBoundRadius() > 0.0f)
    {
        low = mi->GetColModel().GetBoundBoxMin();
        high = mi->GetColModel().GetBoundBoxMax();
    }
    CMatrix &m = o->GetMatrix();
    for (int i = 0; i < 8; i++)
    {
        const float x = i & 1 ? high.x : low.x, y = i & 2 ? high.y : low.y, z = i & 4 ? high.z : low.z;
        copy(corner[i], m.GetTranslate() + m.GetRight() * x + m.GetForward() * y + m.GetUp() * z);
    }
    return true;
}

float model_radius(int32_t model)
{
    CBaseModelInfo *mi = object_model_kind(model) == 1 ? CModelInfo::GetModelInfo(model) : NULL;
    return mi && mi->HasColModel() ? mi->GetColModel().GetBoundRadius() : 0.0f;
}

uint16_t object_on_line(const float from[3], const float to[3])
{
    CColPoint point;
    CEntity *hit = NULL;
    if (!CWorld::ProcessLineOfSight(CVector(from[0], from[1], from[2]), CVector(to[0], to[1], to[2]), point, hit, true,
                                    false, false, true, true, false, false, false) ||
        !hit)
        return 0xFFFF;
    return object_id_of(hit);
}

bool line_clear(const float from[3], const float to[3])
{
    return CWorld::GetIsLineOfSightClear(CVector(from[0], from[1], from[2]), CVector(to[0], to[1], to[2]), true, false,
                                         false, false, false, false, false);
}

void object_edit_controls(bool on)
{
    if (on == ControlsHidden)
        return;
    ControlsHidden = on;
    mc_samp_log("object editor: GTA action buttons %s (stick, camera, radar and HUD stay)", on ? "hidden" : "back");
}

void object_edit_after_process()
{
    if (ControlsHidden)
        hide_action_widgets();  // sebelum CTouchInterface::Update + DrawAll: pudar keluar, tak dilukis
}

void draw_object_edit()
{
    Quads.clear();
    if (!object_edit_draw(Quads) || !upload(object_edit_atlas()))
        return;
    const int count = Quads.size() < (size_t)MaxQuads ? (int)Quads.size() : MaxQuads;
    for (int q = 0; q < count; q++)
    {
        const GizmoQuad &g = Quads[(size_t)q];
        for (int i = 0; i < 4; i++)
        {
            RwIm2DVertex *v = &Vertices[q * 4 + i];
            RwIm2DVertexSetScreenX(v, g.x[i]);
            RwIm2DVertexSetScreenY(v, g.y[i]);
            RwIm2DVertexSetScreenZ(v, CSprite2d::NearScreenZ);
            RwIm2DVertexSetRecipCameraZ(v, CSprite2d::RecipNearClip);
            RwIm2DVertexSetU(v, g.u[i], CSprite2d::RecipNearClip);
            RwIm2DVertexSetV(v, g.v[i], CSprite2d::RecipNearClip);
            RwIm2DVertexSetIntRGBA(v, (RwUInt8)(g.rgba >> 24), (RwUInt8)(g.rgba >> 16), (RwUInt8)(g.rgba >> 8),
                                   (RwUInt8)g.rgba);
        }
        static const RwImVertexIndex Corners[6] = {0, 1, 2, 1, 3, 2};
        for (int i = 0; i < 6; i++)
            Indices[q * 6 + i] = (RwImVertexIndex)(q * 4 + Corners[i]);
    }
    if (!CSprite2d::IsVertexBufferEmpty())
        CSprite2d::RenderVertexBuffer();
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *)rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)RwTextureGetRaster(Atlas));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
    RwIm2DRenderIndexedPrimitive_BUGFIX(rwPRIMTYPETRILIST, Vertices, count * 4, Indices, count * 6);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);  // Render2dStuff: CFont::RenderFontBuffer perlu
}
}  // namespace game
}  // namespace mcsamp

// Pintu #49 (CTouchInterface::Clear, awal gelung jari baru ditekan): setiap frame setiap jari
extern "C" int mc_samp_touch(int finger)
{
    if (!mc_samp_active() || finger >= mcsamp::EditFingers - 1)
        return 0;
    // widget tindakan yang GTA hidupkan semula lepas pintu #46 tak boleh ambil sentuhan frame ni
    if (finger == 0 && ControlsHidden)
        hide_action_widgets();
    const bool down = CTouchInterface::IsTouchDown(finger) && !gMobileMenu.IsActive();
    const CVector2D at = CTouchInterface::GetTouchPosition(finger);
    if (!mcsamp::object_edit_touch(finger, down, at.x, at.y))
        return 0;
    // CWidgetRegionMove (WIDGET_FLAG_ALLOW_EARLY_TOUCH) baca titik mula jari terus: letak di luar skrin
    CWidget::SetTouchAnchor(finger, CVector2D(-10000.0f, -10000.0f));
    return 1;
}
