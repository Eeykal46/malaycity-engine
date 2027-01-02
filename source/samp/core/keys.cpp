// C++, source/samp/core/keys.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S5b panel kekunci SA-MP (keys.h). Peta butang ikut panel app Android lama (gui/samp_widgets/buttonpanel.cpp +
// game/playerped.cpp GetKeys / GetAdditionalKeys): ALT = KEY_WALK 1024, F = KEY_SECONDARY_ATTACK 16, 2 =
// KEY_SUBMISSION 512, Y = KEY_YES (kekunci tambahan 1), N = KEY_NO (2), H = KEY_CTRL_BACK (3). Format sync disemak
// dengan open.mp (Shared/NetCode/core.hpp PlayerFootSync: AdditionalKey 2 bit atas bait senjata).
#include "keys.h"

#include "extension.h"
#include "game.h"
#include "mc_samp.h"
#include "passenger_button.h"
#include "special_action.h"

#include <chrono>
#include <cstring>

namespace mcsamp
{
namespace
{
constexpr uint32_t PulseMs = 150;
constexpr uint16_t KeyCrouch = 2;
constexpr uint32_t CrouchMs = 200;  // client lama

// KEY_CROUCH jalan kaki. Butang cangkung GTA mudah alih = ketik dua kali kayu gerak, jadi denyut dihantar bila keadaan
// cangkung bertukar (client lama 22 Okt): server OnPlayerKeyStateChange, dan pemain PC cangkung ikut kekunci ni.
bool Ducking, CrouchDown;
uint32_t CrouchUntil;

struct Key
{
    const char *name;
    uint16_t bits;  // kekunci biasa
    uint8_t extra;  // kekunci tambahan 1..3 (0 = tiada)
    uint16_t scancode;  // kekunci papan kekunci yang sama (ExtensionKey)
    uint32_t until = 0;
    bool down = false;
    unsigned presses = 0;  // S8d: kiraan tekanan (H penumpang = drive-by), tak dikosongkan
};
constexpr uint8_t KeyH = 3;
Key Keys[] = {
    {"alt", 1024, 0, 226}, {"f", 16, 0, 9}, {"2", 512, 0, 31}, {"y", 0, 1, 28}, {"n", 0, 2, 17}, {"h", 0, KeyH, 11},
};

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}
}  // namespace

void key_press(const char *name)
{
    if (!name)
        return;
    for (Key &k : Keys)
        if (strcmp(k.name, name) == 0)
        {
            k.until = now_ms() + PulseMs;
            k.down = true;
            ++k.presses;
            mc_samp_log("key panel: %s pressed", name);
            if (k.bits == 16)
                special_ui_key(SpecialKey::Stop);  // F: berhenti tari / telefon / kencing / angkat tangan, buang botol
            for (const bool down : {true, false})
                extension_key({k.scancode, name[1] ? 0u : (uint32_t)name[0], 0, down, false});
            return;
        }
    mc_samp_log("key panel: unknown key \"%s\", ignored", name);
}

void keys_process()
{
    game::KeyEdges p;
    game::key_edges(p);
    if (p.stop)
        special_ui_key(SpecialKey::Stop);
    if (p.passenger)
        passenger_key_pressed();
    if (p.drive_by)
        for (Key &k : Keys)
            if (k.extra == KeyH)
                ++k.presses;
}

void keys_fill_onfoot(OnFoot &d)
{
    keys_fill(d.keys, d.weapon);
    const uint32_t now = now_ms();
    if (d.ducking != Ducking)
    {
        Ducking = d.ducking;
        if (!d.entering && !d.keyboard)  // naik kenderaan batalkan cangkung sendiri: bukan kekunci cangkung
        {
            CrouchDown = true;
            CrouchUntil = now + CrouchMs;
        }
    }
    if (CrouchDown && (int32_t)(CrouchUntil - now) > 0)
        d.keys |= KeyCrouch;
    else
        CrouchDown = false;
}

void keys_not_on_foot()
{
    Ducking = CrouchDown = false;
}

void keys_fill(uint16_t &keys, uint8_t &weapon)
{
    const uint32_t now = now_ms();
    uint8_t extra = 0;
    for (Key &k : Keys)
    {
        if (!k.down)
            continue;
        if ((int32_t)(k.until - now) <= 0)
        {
            k.down = false;
            continue;
        }
        keys |= k.bits;
        if (k.extra)
            extra = k.extra;  // satu sahaja muat (2 bit); H > N > Y macam client lama
    }
    if (extra)  // tiada: Y / N / H papan kekunci PC atau gamepad kekal
        weapon = (uint8_t)((weapon & 0x3F) | (extra << 6));
}

unsigned key_presses(const char *name)
{
    for (const Key &k : Keys)
        if (name && strcmp(k.name, name) == 0)
            return k.presses;
    return 0;
}

void keys_reset()
{
    keys_not_on_foot();
    for (Key &k : Keys)
    {
        k.down = false;
        k.until = 0;
    }
}
}  // namespace mcsamp
