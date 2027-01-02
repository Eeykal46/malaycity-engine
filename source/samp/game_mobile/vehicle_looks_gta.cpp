// C++, source/samp/game_mobile/vehicle_looks_gta.cpp, semua platform (source GTA 2.10: iOS, Android, PC)
// Rupa kenderaan server yang GTA pilih secara RAWAK di setiap telefon semasa kenderaan dicipta. Kereta yang sama jadi nampak lain bagi
// setiap pemain, dan server tak menghantar apa-apa tentangnya:
// - bahagian tambahan (kotak dan muatan lori, bumbung, rak, spoiler, papan tanda): CVehicleModelInfo::ChooseComponent
// - warna ketiga dan keempat (Camper, lori simen, Squalo): CVehicleModelInfo::ChooseVehicleColour
// - lampu yang menyala dalam hujan, kabus, 20:00 dan 06:00: CEntity::RandomSeed
// - hidraulik pada satu daripada empat lowrider (CAutomobile::CAutomobile): tuan kereta melompat-lompat, orang lain tak nampak apa-apa.
//   Hidraulik datang dari server sahaja (AddVehicleComponent 1087, bengkel mod)
// Di sini semuanya dikira dari nombor kenderaan server: sama di semua telefon dan PC kita. SA-MP PC asal kekal rawak di setiap PC.
#include "../core/game.h"
#include "private_member.h"
#include "remote_gta.h"

#include "Code/Core/ModelIndices.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Vehicle.h"

#include <initializer_list>

namespace
{
constexpr uint32 NoPart = 15;  // COMPONENT_NONE

struct PossibleColours
{
    typedef uint8 (CVehicleModelInfo::*type)[4][8];
    friend type member_of(PossibleColours);
};
template struct Grant<PossibleColours, &CVehicleModelInfo::m_possibleColours>;
struct Structure
{
    typedef CVehicleModelInfo::CVehicleStructure *CVehicleModelInfo::*type;
    friend type member_of(Structure);
};
template struct Grant<Structure, &CVehicleModelInfo::m_pStructure>;

// nombor yang nampak rawak, tetapi sama untuk kenderaan yang sama
class Picks
{
public:
    explicit Picks(uint32 seed) : state(seed) {}
    uint32 next()
    {
        uint32 x = state += 0x9E3779B9u;
        x = (x ^ (x >> 16)) * 0x85EBCA6Bu;
        x = (x ^ (x >> 13)) * 0xC2B2AE35u;
        return x ^ (x >> 16);
    }
    int32 below(int32 count) { return count > 0 ? (int32)((next() >> 8) % (uint32)count) : 0; }

private:
    uint32 state;
};

// Dua peraturan, 16 bit setiap satu: tiga bahagian, 4 bit setiap satu, dan jenis peraturannya. "Hanya semasa hujan" ikut cuaca semasa kereta
// dicipta, dan itu tak sama di setiap telefon: di sini ia dikira tak hujan
uint32 kind_of(uint32 rule)
{
    const uint32 kind = (rule >> 12) & 0xF;
    return kind == COMPRULE_ONE_OF_IF_RAIN ? 0 : kind;
}

int32 parts_in(uint32 rule)
{
    int32 count = 0;
    for (uint32 parts = rule & 0xFFF; parts; parts >>= 4)
        count += (parts & 0xF) != NoPart;
    return count;
}

int32 one_of(uint32 rule, Picks &picks)
{
    int32 which = 0;
    switch (kind_of(rule))
    {
    case COMPRULE_ONE_OF:
        which = picks.below(parts_in(rule));
        break;
    case COMPRULE_ONE_OF_OR_NONE:
        which = picks.below(parts_in(rule) + 1) - 1;
        break;
    case COMPRULE_ANY:
        return picks.below(5);
    default:
        return -1;
    }
    return which < 0 ? -1 : (int32)((rule >> (4 * which)) & 0xF);
}

// GetListOfComponentsNotUsedByRules: dua kali daripada tiga, satu bahagian yang tiada dalam mana-mana peraturan
int32 spare(uint32 first, uint32 second, int32 parts, Picks &picks)
{
    if (picks.below(3) == 2 || kind_of(first) == COMPRULE_ANY)
        return -1;
    bool used[6] = {};
    for (const uint32 rule : {first, second})
        for (int i = 0; i < 3 && kind_of(rule); ++i)
            if (const uint32 part = (rule >> (4 * i)) & 0xF; part < 6)
                used[part] = true;
    int32 list[6], count = 0;
    for (int32 i = 0; i < parts && i < 6; ++i)
        if (!used[i])
            list[count++] = i;
    return count ? list[picks.below(count)] : -1;
}
}  // namespace

namespace mcsamp
{
namespace game
{
void vehicle_looks_begin(uint16_t id, int32_t model)
{
    CVehicleModelInfo *info = (CVehicleModelInfo *)CModelInfo::GetModelInfo(model);
    int8 first = -2, second = -2;
    if (const CVehicleModelInfo::CVehicleStructure *parts = info ? info->*member_of(Structure()) : NULL)
    {
        Picks picks(id * 2654435761u + (uint32)model);
        const uint32 one = info->m_compRules & 0xFFFF, two = info->m_compRules >> 16;
        first = (int8)(kind_of(one) ? one_of(one, picks) : spare(one, two, parts->m_numXtraAtomics, picks));
        second = (int8)(kind_of(two) ? one_of(two, picks) : kind_of(one) ? spare(one, two, parts->m_numXtraAtomics, picks) : -1);
    }
    CVehicleModelInfo::SetComponentsToUse(first, second);
}

void vehicle_looks_end(uint16_t id, CVehicle *v)
{
    CVehicleModelInfo::SetComponentsToUse(-2, -2);  // model tanpa bahagian tambahan tak membacanya: kereta seterusnya akan mendapatnya
    if (!v)
        return;
    Picks picks(id * 40503u);
    v->RandomSeed = (uint16)picks.next();
    CVehicleModelInfo *info = (CVehicleModelInfo *)CModelInfo::GetModelInfo(v->GetModelIndex());
    if (const int32 colours = info->GetNumPossibleColours())
    {
        const auto &all = info->*member_of(PossibleColours());
        const int32 which = picks.below(colours);
        v->m_colour3 = all[2][which];
        v->m_colour4 = all[3][which];
    }
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_CAR && (v->hFlagsLocal & HF_HYDRAULICS_INSTALLED))
        v->RemoveVehicleUpgrade(MI_HYDRAULICS);
}
}  // namespace game
}  // namespace mcsamp
