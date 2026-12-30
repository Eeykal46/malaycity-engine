// C++, source/samp/game_mobile/touch_buttons_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Butang GTA yang kita minta kekal di skrin walau GTA menyoroknya: lari + tumbuk semasa animasi server ("tekan SPACE untuk
// berhenti"), tumbuk bila memegang botol / rokok.
// Butang GTA hidup selagi ada yang memintanya: CTouchInterface::Clear (awal frame) beri jari baru kepada butang yang hidup lalu
// matikan semuanya, Update + DrawAll (hujung frame) lukis yang diminta semula. Kod SA-MP jalan SEBELUM Clear: butang yang
// diminta di situ mati sebelum dilukis, jadi tak nampak tapi masih mengambil jari. Uji telefon 25 Dis 2026: butang tumbuk yang
// tak nampak duduk tepat atas butang payung terjun, payung tak pernah terbuka. Jadi permintaan disimpan dan butang dihidupkan di
// hujung CGame::Process: nampak frame ni, boleh ditekan frame depan.
#include "remote_gta.h"

#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/Widget.h"

namespace
{
typedef CTouchInterface T;

struct Kept
{
    T::WidgetIDs id;
    bool wanted;
};
Kept Buttons[] = {{T::WIDGET_ATTACK, false}, {T::WIDGET_BUTTON_SPRINT, false}, {T::WIDGET_SPRINT, false}};

// Butang yang GTA atau skripnya sendiri minta di tempat yang sama menang (payung terjun, kedai, kasino, bidik)
bool place_taken(CWidget *button)
{
    CRect a = button->GetScreenRect();
    for (int i = 0; i < T::NUM_WIDGETS; ++i)
    {
        CWidget *other = T::GetWidget((T::WidgetIDs)i);
        if (!other || other == button || !other->GetEnabled() || !other->IsButton())
            continue;
        CRect b = other->GetScreenRect();
        const float apart = (a.GetCenter() - b.GetCenter()).Magnitude();
        if (apart * 2.0f < (a.Width() > b.Width() ? a.Width() : b.Width()))
            return true;  // pusat satu di dalam yang satu lagi
    }
    return false;
}
}  // namespace

namespace mcsamp
{
namespace game
{
void keep_attack_button()
{
    Buttons[0].wanted = true;
}

void keep_sprint_button()  // satu daripada dua, ikut "Touch Layout" dalam tetapan GTA
{
    Buttons[1].wanted = Buttons[2].wanted = true;
}

void buttons_after_process()
{
    for (Kept &k : Buttons)
    {
        CWidget *w = T::GetWidget(k.id);
        if (k.wanted && w && !(w->IsButton() && place_taken(w)))
            T::IsTouched(k.id, NULL, 1);
        k.wanted = false;
    }
}
}  // namespace game
}  // namespace mcsamp
