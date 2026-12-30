// C++, source/samp/game_mobile/building_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S12f RemoveBuildingForPlayer jambatan (game.h building_remove / buildings_restore). Client Android lama hook
// CEntity::Render (langkau lukis + matikan perlanggaran entiti peta dalam senarai, cache setiap entiti) + buang
// occluder 500 m (game/util.cpp RemoveOccludersInRadius, UJI35). Kita tanpa hook, guna bendera GTA sendiri:
// - CEntity bIsVisible = false: CRenderer::SetupEntityVisibility / SetupMapEntityVisibility pulang ENTITY_INVISIBLE
//   (model tak distream untuk entiti tu), CPopulation::ManageDummy tak tukar dummy yang tak nampak jadi objek.
// - bUsesCollision = false: CWorld line of sight + ProcessCollisionSectorList langkau entiti (pemain / kenderaan /
//   peluru / kamera tembus).
// Entiti tak dipadam (CIplStore / CPopulation urus sendiri). LOD bangunan kekal kalau model LOD tak dibuang (macam
// SA-MP PC: skrip buang model LOD sendiri). Dikemas kini hujung CGame::Process (pintu #46, lepas CStreaming::Update
// muat IPL + CPopulation tukar dummy, sebelum dunia dilukis): entiti baru dikesan ikut slot kolam (handle = indeks << 8
// | kiraan guna semula berubah = entiti baru, disemak sekali); entiti disorok ditulis semula setiap frame
// (CPopulation::ConvertToDummyObject set semula bIsVisible dummy). Objek server (MISSION_OBJECT) tak disentuh.
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Buildings/Building.h"
#include "Code/Core/Dummy.h"
#include "Code/Core/Pools.h"
#include "Code/Objects/CutsceneObject.h"  // kolam objek GTA: CPool<CObject, CCutsceneObject>
#include "Code/Objects/DummyObject.h"
#include "Code/Objects/Object.h"
#include "Code/Renderer/occlusion.h"

#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace
{
constexpr float OccluderRadius = 500.0f;  // client lama UJI35 (macam SA-MP PC)

enum PoolKind : uint8_t
{
    PoolBuilding,
    PoolDummy,
    PoolObject,
    PoolCount
};

struct Removal
{
    int32_t model;  // -1 = semua model
    CVector pos;
    float radius_sq;
};
std::vector<Removal> Removals;
std::unordered_map<int32_t, std::vector<uint32_t>> ByModel;  // model -> indeks Removals
std::vector<uint32_t> AnyModel;                              // entri model -1

struct Hidden
{
    int32 handle;  // CPool::GetIndex: entiti sama selagi sama
    bool visible, collision;  // bendera asal (dipulihkan bila putus)
};
std::unordered_map<uint64_t, Hidden> HiddenMap;  // (kolam << 32) | slot -> entiti disorok
std::vector<int32> Seen[PoolCount];              // handle terakhir setiap slot (-1 = kosong)

// occluder luar bangunan (COcclusion::aOccluders) yang dibuang: indeks -> nilai asal
struct SavedOccluder
{
    float z, length, width, height;
};
std::unordered_map<int32, SavedOccluder> Occluders;

uint64_t key_of(PoolKind pool, int32 slot)
{
    return (uint64_t)pool << 32 | (uint32_t)slot;
}

PoolKind pool_of(uint64_t key)
{
    return (PoolKind)(key >> 32);
}

int32 slot_of(uint64_t key)
{
    return (int32)(uint32_t)key;
}

bool near(const Removal &r, const CEntity *e)
{
    const CVector d = e->GetPosition() - r.pos;
    return d.x * d.x + d.y * d.y + d.z * d.z <= r.radius_sq;
}

// Entiti peta padan mana-mana entri (model sama atau -1, dalam jejari 3D dari kedudukan entiti, macam client lama)
bool matches(const CEntity *e)
{
    const auto it = ByModel.find((int32_t)e->GetModelIndex());
    if (it != ByModel.end())
        for (uint32_t i : it->second)
            if (near(Removals[i], e))
                return true;
    for (uint32_t i : AnyModel)
        if (near(Removals[i], e))
            return true;
    return false;
}

// Hanya objek peta (dari dummy, RANDOM_OBJECT): objek server (MISSION_OBJECT), objek tangan / projektil (GAME_OBJECT),
// serpihan (TEMP_OBJECT) tak disorok.
bool world_object(CObject *o)
{
    return o->ObjectCreatedBy == RANDOM_OBJECT;
}

CEntity *entity_at(PoolKind pool, int32 slot, int32 &handle)
{
    handle = -1;
    switch (pool)
    {
    case PoolBuilding:
    {
        CBuildingPool &p = CPools::GetBuildingPool();
        CBuilding *b = slot < p.GetSize() ? p.GetSlot(slot) : NULL;
        if (b)
            handle = p.GetIndex(b);
        return b;
    }
    case PoolDummy:
    {
        CDummyPool &p = CPools::GetDummyPool();
        CDummy *d = slot < p.GetSize() ? p.GetSlot(slot) : NULL;
        if (d)
            handle = p.GetIndex(d);
        return d;
    }
    case PoolObject:
    {
        CObjectPool &p = CPools::GetObjectPool();
        CObject *o = slot < p.GetSize() ? p.GetSlot(slot) : NULL;
        if (!o || !world_object(o))
            return NULL;
        handle = p.GetIndex(o);
        return o;
    }
    default:
        return NULL;
    }
}

int32 pool_size(PoolKind pool)
{
    return pool == PoolBuilding ? CPools::GetBuildingPool().GetSize()
           : pool == PoolDummy  ? CPools::GetDummyPool().GetSize()
                                : CPools::GetObjectPool().GetSize();
}

// true = baru disorok (bukan entiti yang memang dah disorok)
bool hide(PoolKind pool, int32 slot, int32 handle, CEntity *e)
{
    auto it = HiddenMap.find(key_of(pool, slot));
    const bool fresh = it == HiddenMap.end() || it->second.handle != handle;
    if (fresh)
        HiddenMap[key_of(pool, slot)] = {handle, e->m_nFlags.bIsVisible != 0, e->m_nFlags.bUsesCollision != 0};
    e->m_nFlags.bIsVisible = false;
    e->m_nFlags.bUsesCollision = false;
    return fresh;
}

// Satu entri baru: semua entiti sedia ada dalam kolam yang padan entri ni disorok
int hide_existing(const Removal &r)
{
    int n = 0;
    for (int k = 0; k < PoolCount; k++)
    {
        const PoolKind pool = (PoolKind)k;
        const int32 size = pool_size(pool);
        for (int32 i = 0; i < size; i++)
        {
            int32 handle = -1;
            CEntity *e = entity_at(pool, i, handle);
            if (!e || (r.model != -1 && (int32_t)e->GetModelIndex() != r.model) || !near(r, e))
                continue;
            n += hide(pool, i, handle, e) ? 1 : 0;
        }
    }
    return n;
}

// Occluder luar bangunan dalam 500 m (client lama: saiz 0 + tengah Z -8192, COccluder::NearCamera sentiasa palsu;
// senarai NearbyList / FarAwayList tak putus). Nilai asal disimpan untuk dipulihkan.
void remove_occluders(const CVector &pos)
{
    const int32 count = COcclusion::NumOccludersOnMap;
    for (int32 i = 0; i < count && i < NUM_OCCLUDERS; i++)
    {
        COccluder &o = COcclusion::aOccluders[i];
        if (Occluders.count(i))
            continue;
        if (o.GetLength() == 0.0f && o.GetWidth() == 0.0f && o.GetHeight() == 0.0f)
            continue;
        const float dx = o.GetCenterX() - pos.x, dy = o.GetCenterY() - pos.y, dz = o.GetCenterZ() - pos.z;
        if (dx * dx + dy * dy + dz * dz > OccluderRadius * OccluderRadius)
            continue;
        Occluders[i] = {o.GetCenterZ(), o.GetLength(), o.GetWidth(), o.GetHeight()};
        o.SetLength(0.0f);
        o.SetWidth(0.0f);
        o.SetHeight(0.0f);
        o.SetCenterZ(-8192.0f);
    }
}

void reset_seen()
{
    for (int k = 0; k < PoolCount; k++)
        Seen[k].clear();
}
}  // namespace

namespace mcsamp
{
namespace game
{
int building_remove(int32_t model, const float pos[3], float radius)
{
    Removal r;
    r.model = model;
    r.pos = CVector(pos[0], pos[1], pos[2]);
    r.radius_sq = radius * radius;
    const uint32_t index = (uint32_t)Removals.size();
    Removals.push_back(r);
    if (model == -1)
        AnyModel.push_back(index);
    else
        ByModel[model].push_back(index);
    const size_t occluders = Occluders.size();
    remove_occluders(r.pos);
    const int hidden = hide_existing(r);
    if (Occluders.size() != occluders)
        mc_samp_log("RemoveBuilding: %u occluders within %.0f m of (%.0f, %.0f) removed (%u in all)",
                    (unsigned)(Occluders.size() - occluders), (double)OccluderRadius, (double)pos[0],
                    (double)pos[1], (unsigned)Occluders.size());
    return hidden;
}

void buildings_restore()
{
    // dummy yang ada objek sebenar (CPopulation::ConvertToRealObject) kekal tak nampak: GTA sendiri yang set balik
    std::unordered_set<const CDummyObject *> converted;
    CObjectPool &objects = CPools::GetObjectPool();
    for (int32 i = 0; i < objects.GetSize(); i++)
    {
        CObject *o = objects.GetSlot(i);
        if (o && o->GetRelatedDummy())
            converted.insert(o->GetRelatedDummy());
    }
    unsigned restored = 0;
    for (const auto &it : HiddenMap)
    {
        int32 handle = -1;
        CEntity *e = entity_at(pool_of(it.first), slot_of(it.first), handle);
        if (!e || handle != it.second.handle)
            continue;  // entiti dah dibuang GTA (IPL keluar stream)
        e->m_nFlags.bIsVisible =
            pool_of(it.first) == PoolDummy ? !converted.count((const CDummyObject *)e) : it.second.visible;
        e->m_nFlags.bUsesCollision = it.second.collision;
        restored++;
    }
    for (const auto &it : Occluders)
    {
        COccluder &o = COcclusion::aOccluders[it.first];
        o.SetCenterZ(it.second.z);
        o.SetLength(it.second.length);
        o.SetWidth(it.second.width);
        o.SetHeight(it.second.height);
    }
    mc_samp_log("RemoveBuilding: %u world entities and %u occluders restored", restored, (unsigned)Occluders.size());
    Removals.clear();
    ByModel.clear();
    AnyModel.clear();
    HiddenMap.clear();
    Occluders.clear();
    reset_seen();
}

// Pintu #46 (hujung CGame::Process): entiti baru yang padan disorok, entiti disorok ditulis semula.
void buildings_process()
{
    if (Removals.empty())
        return;
    for (int k = 0; k < PoolCount; k++)
    {
        const PoolKind pool = (PoolKind)k;
        const int32 size = pool_size(pool);
        std::vector<int32> &seen = Seen[k];
        if ((int32)seen.size() != size)
            seen.assign((size_t)size, -1);
        for (int32 i = 0; i < size; i++)
        {
            int32 handle = -1;
            CEntity *e = entity_at(pool, i, handle);
            if (handle == seen[i])
                continue;
            seen[i] = handle;
            if (e && matches(e))
                hide(pool, i, handle, e);  // slot sama + entiti baru = rekod lama diganti
        }
    }
    for (auto it = HiddenMap.begin(); it != HiddenMap.end();)
    {
        int32 handle = -1;
        CEntity *e = entity_at(pool_of(it->first), slot_of(it->first), handle);
        if (!e || handle != it->second.handle)
        {
            it = HiddenMap.erase(it);  // entiti dah dibuang GTA (slot baru disemak ikut Seen)
            continue;
        }
        e->m_nFlags.bIsVisible = false;
        e->m_nFlags.bUsesCollision = false;
        ++it;
    }
}
}  // namespace game
}  // namespace mcsamp
