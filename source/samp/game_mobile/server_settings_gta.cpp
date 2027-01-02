// C++, source/samp/game_mobile/server_settings_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S9k jambatan tetapan server InitGame / RPC (game.h bahagian S9k, docs/SAMP_TERTINGGAL.md B1, B3, B4). Tiada hook,
// GTA dipanggil ikut nama:
//   B1 nama kawasan: badan arahan skrip 09BA DISPLAY_ZONE_NAMES (CHud::bScriptDontDisplayAreaName); R5 / client lama
//      CGame::EnableZoneNames guna arahan yang sama.
//   B3 penanda masuk / keluar bangunan: R5 CGame::DisableEnterExits kosongkan bendera (perkataan 16 bit di ofset 48)
//      setiap CEntryExit dalam pool CEntryExitManager = CEntryExit::flags di sini (EEFLAG_ENABLED hilang: kon kuning
//      tak dilukis, peralihan tak bermula, CEntryExitManager::Update).
//   B4 bonus stunt: skrip SA-MP sendiri (SAMP/main.scm, thread HJ) semak global $709 sebelum beri wang wheelie / dua roda
//      / lompatan; R5 CGame::EnableStuntBonus tulis 0xA4A474 = CTheScripts::ScriptSpace (0xA49960 PC) + 0xB14. Bytecode
//      SCM rujuk global ikut ofset ScriptSpace, sama semua platform. Disemak dulu: main.scm dimuat (GOTO di ofset 0) dan
//      ruang global dia (sampai sasaran GOTO pertama) meliputi $709, kalau tidak tiada apa ditulis.
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Control/entryexits.h"
#include "Code/Control/script.h"
#include "Code/FrontEnd/hud.h"

#include <cstring>

namespace
{
constexpr int32 StuntBonusGlobal = 709;  // $709 skrip SA-MP (R5: ScriptSpace + 0xB14)
constexpr int16 CommandGoto = 0x0002;    // arahan pertama main.scm: GOTO melepasi ruang global
}  // namespace

namespace mcsamp
{
namespace game
{
void zone_names(bool show)
{
    CHud::bScriptDontDisplayAreaName = !show || mc_samp_hud_hidden(MC_HUD_AREA_NAME);  // 09BA DISPLAY_ZONE_NAMES (ScriptParams[0] == 0)
}

int disable_enter_exits()
{
    CEntryExitPool *pool = CEntryExitManager::mp_poolEntryExits;
    if (!pool)
        return 0;
    int count = 0;
    for (int32 i = pool->GetSize(); i--;)
    {
        if (CEntryExit *e = pool->GetSlot(i))
        {
            e->flags = 0;  // R5: and word [penanda + 48], 0
            ++count;
        }
    }
    return count;
}

bool stunt_bonus(bool enable)
{
    uint8_t *space = CTheScripts::ScriptSpace;
    int16 command = 0;
    int32 globals_end = 0;
    memcpy(&command, space, sizeof(command));
    memcpy(&globals_end, space + 3, sizeof(globals_end));  // GOTO: u16 arahan, u8 jenis, i32 sasaran
    const int32 offset = StuntBonusGlobal * 4;
    if (command != CommandGoto || globals_end < offset + 4 || globals_end > SIZE_MAIN_SCRIPT)
    {
        static bool logged = false;
        if (!logged)
            mc_samp_log("stunt bonus: main.scm global space ends at %d (needs > %d for $%d): not the SA-MP script, "
                        "global not written", (int)globals_end, (int)offset, (int)StuntBonusGlobal);
        logged = true;
        return false;
    }
    const int32 value = enable ? 1 : 0;
    memcpy(space + offset, &value, sizeof(value));
    return true;
}
}  // namespace game
}  // namespace mcsamp
