// C++, source/samp/game_mobile/private_member.h, semua platform mobile (source GTA 2.10)
// Medan peribadi kelas GTA yang tiada setter. Peraturan C++ standard: semakan akses tak berlaku pada nama dalam
// instansiasi templat eksplisit ([temp.explicit]). Bukan hook: tiada alamat atau offset, pengkompil sendiri kira
// kedudukan medan dari header GTA. Ruang nama tanpa nama: setiap fail ada salinan sendiri, sama dengan tag dia.
//
//   struct Coords { typedef CVector CTaskSimpleUseGun::*type; friend type member_of(Coords); };
//   template struct Grant<Coords, &CTaskSimpleUseGun::m_vecCoords>;
//   gun->*member_of(Coords()) = point;
#pragma once

namespace
{
template <typename Tag, typename Tag::type Member>
struct Grant
{
    friend typename Tag::type member_of(Tag) { return Member; }
};
}  // namespace
