// C++, tools/gta_harness/touch.h, Linux x86_64. Skrin sentuh dan butang GTA SEBENAR tanpa telefon: jari diletak oleh ujian
// (Fingers), CTouchInterface::CreateAll / Clear / Update dan CWidget kod GTA sendiri. Fail yang guna: people.h dahulu, dan
// panggil fingers_after_frame() di hujung setiap frame.
#pragma once
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/Renderer/sprite2d.h"
#include "Code/skeleton/skeleton.h"

typedef CTouchInterface T;

static const int Width = 2532, Height = 1170, FrameMs = 16;
unsigned int OS_ScreenGetWidth()
{
    return Width;
}
unsigned int OS_ScreenGetHeight()
{
    return Height;
}
double OS_TimeAccurate()
{
    return CTimer::m_snTimeInMilliseconds / 1000.0;
}
struct Finger
{
    bool down, was;
    CVector2D at;
};
static Finger Fingers[4];
OSPointerState LIB_PointerGetButton(int n, int)
{
    const Finger &f = Fingers[n];
    return f.down ? (f.was ? OSPS_ButtonDown : OSPS_ButtonPressed) : (f.was ? OSPS_ButtonReleased : OSPS_ButtonUp);
}
int LIB_PointerGetCoordinates(int n, int *x, int *y, float *)
{
    if (x)
        *x = (int)Fingers[n].at.x;
    if (y)
        *y = (int)Fingers[n].at.y;
    return 1;
}
OSPointerState LIB_KeyboardState(OSKeyboardKey)  // butang "back" Android tak ditekan
{
    return OSPS_ButtonUp;
}
void CSprite2d::SetTexture(char *)  // tiada gambar di sini
{
    mpTexture = NULL;
}
void CSprite2d::SetTexture(char *, char *)
{
    mpTexture = NULL;
}
// susun atur telefon GTA (data/TouchDefaultPhoneWidescreen.cfg), unit 640 x 448
static CVector2D place(float x, float y)
{
    return CVector2D(x * Width / 640.0f, y * Height / 448.0f);
}
static const CVector2D AttackSpot(607.0f, 310.0f), SprintSpot(603.0f, 381.0f), EmptySpot(320.0f, 120.0f);

static void make_buttons()
{
    RsGlobal.screenWidth = Width, RsGlobal.screenHeight = Height;
    T::m_nMaxTouches = 4;
    const float medium = 20.4f, large = 26.0f;
    WidgetPosition *at = T::m_WidgetPosition;
    at[T::WIDGET_POSITION_TARGETING_AND_ATTACK] = WidgetPosition(AttackSpot.x, AttackSpot.y, medium, medium);
    at[T::WIDGET_POSITION_BUTTON_SPRINT_AND_SWIM] = WidgetPosition(SprintSpot.x, SprintSpot.y, large, large);
    at[T::WIDGET_POSITION_SPRINT_AND_BASKETBALL_JUMP] = WidgetPosition(520.0f, 348.0f, 120.0f, 100.0f);
    at[T::WIDGET_POSITION_LOOK] = WidgetPosition(320.0f, 224.0f, 320.0f, 224.0f);
    at[T::WIDGET_POSITION_PED_MOVE] = WidgetPosition(120.0f, 348.0f, 120.0f, 100.0f);
    T::CreateAll();
}

static bool enabled(T::WidgetIDs id)
{
    return T::GetWidget(id) && T::GetWidget(id)->GetEnabled();
}
static int alpha(T::WidgetIDs id)
{
    return T::GetWidget(id) ? T::GetWidget(id)->m_Color.alpha : 0;
}

static void fingers_after_frame()
{
    for (Finger &f : Fingers)
        f.was = f.down;
}
