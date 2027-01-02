// C++, source/samp/game_mobile/hydraulics_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S9j jambatan hidraulik (game.h bahagian S9j, docs/SAMP_TERTINGGAL.md C4 separuh 2). Tiada hook.
// Pemain lain: client R5 (ped pemain lain CPlayerPed, pad = kekunci 200) jalankan CAutomobile::HydraulicControl dalam
// ProcessControl kereta dia: hon baru (HornJustDown = KEY_CROUCH) togol naik / turun (pembilang JACKED / ACTIVE), kayu
// kanan (GetCarGunLeftRight / UpDown = KEY_ANALOG_*) pilih roda. Kereta pemain lain kita STATUS_PLAYER_PLAYBACKFROMBUFFER:
// HydraulicControl pulang awal (perlu STATUS_PLAYER dengan pemandu CPlayerPed, atau STATUS_PHYSICS + kereta misi). Jadi
// fungsi GTA yang sama dipanggil setiap frame lewat cabang STATUS_PHYSICS kereta misi (kereta server kita dicipta
// MISSION_VEHICLE): aScriptControl[4] = kawalan roda dikira tepat macam cabang pad (magnitud kayu x 1.5, sudut - 45
// darjah), hon = pembilang ditogol macam cabang pad sebelum panggilan. Status dipulihkan sejurus selepas panggilan.
// Pemain sendiri: GTA jalankan HydraulicControl sendiri (STATUS_PLAYER); sync 200 bawa KEY_ANALOG_* dari butang
// hidraulik GTA (CWidgetButtonHydraulics, sama yang dibaca GetCarGunLeftRight / UpDown) atau kayu kanan joypad, hon sudah
// dihantar sejak S6a (KEY_CROUCH).
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Audio/PC/GameAudioEvents.h"
#include "Code/Core/Pad.h"
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/WidgetButtonHydraulics.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/handlingMgr.h"

#include <cmath>

namespace
{
constexpr int Slots = 1004;  // MAX_PLAYERS 0.3.7
constexpr uint16_t NoVehicle = 0xFFFF;
constexpr uint16_t KeyAnalogUp = 2048, KeyAnalogDown = 4096, KeyAnalogLeft = 8192, KeyAnalogRight = 16384;

// Pemalar GTA (static dalam Automobile.cpp, tak boleh dirujuk ikut nama; JACKED_COUNTER lewat GetJackedCounter)
constexpr int32 ActiveCounter = 60;                // ACTIVE_COUNTER
constexpr float HydraulicStickControlMult = 1.5f;  // HYDRAULIC_STICK_CONTROL_MULT
constexpr float HydraulicStickRotateAngle = -3.14159265f / 4.0f;  // HYDRAULIC_STICK_ROTATE_ANGLE
constexpr float PadStickMax = 128.0f;                             // PAD_STICK_MAX

struct Hydraulic
{
    uint16_t vehicle = NoVehicle;
    bool toggle = false;  // hon baru ditekan, belum dipakai
    bool told = false, high = false;  // keadaannya di telefon dia (vehicle_state_told), bukan kiraan hon
    int8_t lr = 0, ud = 0;
    bool no_slot_logged = false;
};
Hydraulic Hyds[Slots];
unsigned Logs;

void new_car(Hydraulic &h, uint16_t vehicle)
{
    const Hydraulic old = h;
    h = Hydraulic();
    h.vehicle = vehicle;
    h.told = old.told;  // paket yang sama sudah menyebutnya
    h.high = old.high;
}

bool log_ok()
{
    return ++Logs <= 60 || Logs % 100 == 0;
}

CAutomobile *hydraulic_car(CVehicle *v)
{
    if (!v || v->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
        return NULL;
    CAutomobile *a = (CAutomobile *)v;
    return (a->hFlagsLocal & HF_HYDRAULICS_INSTALLED) ? a : NULL;
}

// cabang pad HydraulicControl: kayu (GetCarGunLeftRight, GetCarGunUpDown) -> kawalan roda 0 depan kiri, 1 belakang
// kiri, 2 depan kanan, 3 belakang kanan
void stick_control(float lr, float ud, float out[4])
{
    const float mag = std::sqrt(lr * lr + ud * ud) * HydraulicStickControlMult / PadStickMax;
    const float angle = std::atan2(lr, ud) + HydraulicStickRotateAngle;
    const float c30 = std::cos(angle) * mag;
    const float c21 = std::sin(angle) * mag;
    out[0] = std::fmax(0.0f, -c30);
    out[1] = std::fmax(0.0f, -c21);
    out[2] = std::fmax(0.0f, c21);
    out[3] = std::fmax(0.0f, c30);
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool vehicle_hydraulics(uint16_t vehicle)
{
    return hydraulic_car(vehicle_of(vehicle)) != NULL;
}

void remote_hydraulics(uint16_t id, uint16_t vehicle, bool toggle, int8_t lr, int8_t ud)
{
    if (id >= Slots)
        return;
    Hydraulic &h = Hyds[id];
    if (h.vehicle != vehicle)
    {
        new_car(h, vehicle);
    }
    if (toggle && !h.told)
        h.toggle = true;
    h.lr = lr;
    h.ud = ud;
}

int hydraulics_high(CVehicle *v)
{
    const CAutomobile *a = hydraulic_car(v);
    return !a ? -1 : a->m_nSuspensionHydraulics >= CAutomobile::GetJackedCounter() ? 1 : 0;
}

void hydraulics_told(uint16_t id, int high)
{
    Hyds[id].told = high >= 0;
    Hyds[id].high = high > 0;
}

// vehicle_remote_apply (remote_vehicle_gta.cpp) setiap frame untuk pemandu pemain lain, selepas pedal
void hydraulics_remote_frame(uint16_t id, CVehicle *v, uint16_t vehicle, bool stale)
{
    if (id >= Slots)
        return;
    CAutomobile *a = hydraulic_car(v);
    if (!a || (a->hFlagsLocal & HF_HYDRAULICS_NOT_AVAILABLE))
        return;
    Hydraulic &h = Hyds[id];
    if (h.vehicle != vehicle)
    {
        new_car(h, vehicle);  // belum ada sync kekunci untuk kereta ni: kayu kosong (GTA tetap urus rendah / naik)
    }
    // GTA ada 4 model perlanggaran khas (hidraulik, lori sampah, forklift ...): penuh = kereta ni tanpa hidraulik
    if (!a->GetSpecialColModel())
    {
        if (!h.no_slot_logged && log_ok())
            mc_samp_log("remote player %u: vehicle %u hydraulics skipped (GTA special collision slots full, 4)",
                        (unsigned)id, (unsigned)vehicle);
        h.no_slot_logged = true;
        h.toggle = false;
        return;
    }
    h.no_slot_logged = false;
    if (h.told)
        h.toggle = h.high != (a->m_nSuspensionHydraulics >= CAutomobile::GetJackedCounter());
    if (h.toggle && !stale)
    {
        // cabang pad HornJustDown: rendah / naik biasa -> jacked, jacked -> aktif
        const int32 jacked = CAutomobile::GetJackedCounter();
        const bool up = a->m_nSuspensionHydraulics < jacked;
        a->m_nSuspensionHydraulics = (UInt16)(up ? jacked : ActiveCounter);
        a->m_VehicleAudioEntity.AddAudioEvent(up ? AUDIO_EVENT_SUSPENSION_TRIGGER : AUDIO_EVENT_SUSPENSION_HYDRAULIC,
                                              0.0f);
        if (log_ok())
            mc_samp_log("remote player %u: vehicle %u hydraulics %s (GTA HydraulicControl)", (unsigned)id,
                        (unsigned)vehicle, up ? "jacked up" : "back to normal");
    }
    h.toggle = false;
    float control[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    if (!stale)
        stick_control(h.lr * PadStickMax, h.ud * PadStickMax, control);
    tHydraulicData &data = CVehicle::m_aSpecialHydraulicData[a->m_nSpecialColModel];
    for (int i = 0; i < 4; ++i)
        data.aScriptControl[i] = control[i];
    // cabang STATUS_PHYSICS kereta misi = aScriptControl dipakai (HydraulicControl kosongkan semula di hujung)
    const int32 status = a->GetStatus();
    a->SetStatus(STATUS_PHYSICS);
    a->HydraulicControl();
    a->SetStatus(status);
}

void hydraulics_remote_cleanup(uint16_t id)
{
    if (id < Slots)
        Hyds[id] = Hydraulic();
}

// local_incar (vehicle_gta.cpp): kayu hidraulik kita = KEY_ANALOG_* macam pad PC (numpad 8 / 2 / 4 / 6). Nilai sama yang
// GetCarGunLeftRight / GetCarGunUpDown(true) beri HydraulicControl, dibaca tanpa IsTouched (tiada kesan sampingan).
uint16_t hydraulics_local_keys(CVehicle *v)
{
    if (!hydraulic_car(v))
        return 0;
    int lr = 0, ud = 0;
    if (CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD)
    {
        CPad *pad = CPad::GetPad(0);
        lr = pad->GetRightStickX();
        ud = -pad->GetRightStickY();
    }
    else if (CWidgetButtonHydraulics *w =
                 (CWidgetButtonHydraulics *)CTouchInterface::GetWidget(CTouchInterface::WIDGET_HYDRAULICS))
    {
        switch (w->GetHydraulicState())
        {
        case CWidgetButtonHydraulics::FRONT_2_ACTIVE:
            ud = -128;
            break;
        case CWidgetButtonHydraulics::BACK_2_ACTIVE:
            ud = 128;
            break;
        case CWidgetButtonHydraulics::LEFT_2_ACTIVE:
            lr = -128;
            break;
        case CWidgetButtonHydraulics::RIGHT_2_ACTIVE:
            lr = 128;
            break;
        case CWidgetButtonHydraulics::FRONT_LEFT_ACTIVE:
            ud = -128;
            lr = -128;
            break;
        case CWidgetButtonHydraulics::FRONT_RIGHT_ACTIVE:
            ud = -128;
            lr = 128;
            break;
        case CWidgetButtonHydraulics::BACK_LEFT_ACTIVE:
            ud = 128;
            lr = -128;
            break;
        case CWidgetButtonHydraulics::BACK_RIGHT_ACTIVE:
            ud = 128;
            lr = 128;
            break;
        default:
            break;
        }
    }
    uint16_t keys = 0;
    if (lr < -64)
        keys |= KeyAnalogLeft;
    else if (lr > 64)
        keys |= KeyAnalogRight;
    if (ud < -64)
        keys |= KeyAnalogUp;
    else if (ud > 64)
        keys |= KeyAnalogDown;
    static uint16_t last = 0;
    if (keys != last)
    {
        if (log_ok())
            mc_samp_log("my hydraulics: analog keys %u sent in the in-car sync (packet 200)", (unsigned)keys);
        last = keys;
    }
    return keys;
}
}  // namespace game
}  // namespace mcsamp
