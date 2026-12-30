// C++, source/samp/game_mobile/player_object_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S12c jambatan objek pada tulang pemain (teras player_objects.cpp simpan slot). Ikut client Android lama
// (game/playerped.cpp AttachObject: CObject tanpa kolisi; ProcessAttach dalam CWorld::ProcessPedsAfterPreRender: ped
// UpdateRpHAnim, matriks tulang RpHAnimHierarchyGetMatrixArray[RpHAnimIDGetIndex], kedudukan = tulang x offset,
// RwMatrixRotate X / Y / Z PRECONCAT, skala paksi, Remove + matriks + Add) tetapi GTA dipanggil ikut nama dari pintu
// #44 (hujung CWorld::ProcessPedsAfterPreRender: tulang ped dah dikemas kini oleh CRenderer::PreRender frame ni, macam
// GTA letak CHandObject). Tiada hook. S12d: warna bahan 1 + 2 (material_gta.cpp, pintu render #45).
#include "../core/game.h"
#include "../core/network.h"
#include "../core/player_objects.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Core/Pools.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Objects/CutsceneObject.h"  // kolam objek GTA: CPool<CObject, CCutsceneObject>
#include "Code/Objects/Object.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/RwStuff/handy.h"
#include "RWMBR/SDK/plugin/hanim/rphanim.h"

#include <cmath>
#include <map>
#include <vector>

namespace
{
struct Live
{
    int32 handle = -1;     // handle kolam objek GTA, -1 = tiada
    uint32_t version = 0;  // versi slot teras yang objek ni ikut
    bool added = false;    // dalam dunia GTA (ped tersorok = dikeluarkan)
    bool seen = false;
};
std::map<uint32_t, Live> Lives;  // pemain x 16 + slot
std::vector<mcsamp::PlayerObjectRef> Refs;

CObject *object_of(const Live &l)
{
    return l.handle >= 0 ? CPools::GetObjectPool().GetAt(l.handle) : NULL;
}

void destroy(Live &l)
{
    CObject *o = object_of(l);
    if (o)
    {
        mcsamp::game::materials_clear(o);  // S12d warna bahan
        // arahan skrip DELETE_OBJECT
        CWorld::Remove(o);
        CWorld::RemoveReferencesToDeletedObject(o);
        delete o;
    }
    l.handle = -1;
    l.added = false;
}

void hide(Live &l)
{
    CObject *o = object_of(l);
    if (o && l.added)
        CWorld::Remove(o);
    l.added = false;
}

// badan CREATE_OBJECT tanpa kedudukan skrip; client lama: tiada kolisi (objek tak tolak ped / kenderaan). S12d: warna
// bahan 1 + 2 = bahan indeks 0 + 1 (R5 SetMaterial(-1, 0 / 1, tiada tekstur, warna) bila bukan 0)
bool create(Live &l, int32 model, const uint32_t color[2])
{
    if (CPools::GetObjectPool().GetNoOfFreeSpaces() <= 0 || mcsamp::game::object_model_kind(model) != 1)
        return false;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(model);
    mi->SetAlpha(255);
    CObject *o = CObject::Create(model, false);
    if (!o)
        return false;
    o->ObjectCreatedBy = MISSION_OBJECT;
    o->SetUsesCollision(false);
    for (int i = 0; i < 2; i++)
        if (color[i])
            mcsamp::game::materials_set(o, i, NULL, color[i]);
    l.handle = CPools::GetObjectPool().GetIndex(o);
    l.added = false;
    return true;
}

CPed *ped_of(uint16_t player)
{
    if (player == mcsamp::settings().my_id)
        return FindPlayerPed(-1);
    return mcsamp::game::remote_ped_of(player);
}

// Matriks tulang ped frame ni (RpHAnim), NULL = model belum dimuat / tag tiada
const RwMatrix *bone_matrix(CPed *ped, int gta_bone)
{
    RpClump *clump = (RpClump *)ped->GetRwObject();
    if (!clump)
        return NULL;
    ped->UpdateRpHAnim();
    RpHAnimHierarchy *h = GetAnimHierarchyFromSkinClump(clump);
    if (!h)
        return NULL;
    const RwInt32 index = RpHAnimIDGetIndex(h, gta_bone);
    return index < 0 ? NULL : &RpHAnimHierarchyGetMatrixArray(h)[index];
}

bool finite(const RwV3d &v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// matriks objek = tulang x offset, putar paksi tempatan X, Y, Z (darjah), skala paksi (client lama ProcessAttach)
bool place(Live &l, CPed *ped, const mcsamp::PlayerObject &p)
{
    CObject *o = object_of(l);
    const RwMatrix *bone = o && ped->GetIsVisible() ? bone_matrix(ped, p.gta_bone) : NULL;
    if (!bone)
        return false;
    RwMatrix m = *bone;
    const RwV3d pos = {m.pos.x + m.right.x * p.offset[0] + m.up.x * p.offset[1] + m.at.x * p.offset[2],
                       m.pos.y + m.right.y * p.offset[0] + m.up.y * p.offset[1] + m.at.y * p.offset[2],
                       m.pos.z + m.right.z * p.offset[0] + m.up.z * p.offset[1] + m.at.z * p.offset[2]};
    m.pos = pos;
    static const RwV3d Axis[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    for (int i = 0; i < 3; i++)
        if (p.rot[i] != 0.0f)
            RwMatrixRotate(&m, &Axis[i], p.rot[i], rwCOMBINEPRECONCAT);
    m.right.x *= p.scale[0];
    m.right.y *= p.scale[0];
    m.right.z *= p.scale[0];
    m.up.x *= p.scale[1];
    m.up.y *= p.scale[1];
    m.up.z *= p.scale[1];
    m.at.x *= p.scale[2];
    m.at.y *= p.scale[2];
    m.at.z *= p.scale[2];
    if (!finite(m.pos) || std::fabs(m.pos.x) >= 10000.0f || std::fabs(m.pos.y) >= 10000.0f ||
        std::fabs(m.pos.z) >= 10000.0f)
        return false;
    if (l.added)
        CWorld::Remove(o);
    o->GetMatrix() = CMatrix(&m, false);
    o->UpdateRwMatrix();
    o->UpdateRwFrame();
    CWorld::Add(o);
    l.added = true;
    return true;
}
}  // namespace

namespace mcsamp
{
namespace game
{
// slot ditukar / dibuang: player_objects_after_process bandingkan versi slot teras setiap frame (cipta semula / buang di situ)
void player_object_changed(uint16_t player, int slot)
{
    (void)player;
    (void)slot;
}

// Pintu #46 (hujung CGame::Process): SATU-SATUNYA tempat objek tulang dicipta dan dibuang. Lepas ni GTA susun senarai benda yang
// nampak (CRenderer::ConstructRenderList) dan melukis dari senarai penunjuk tu, jadi apa-apa yang dipadam selepas titik ni
// dilukis juga = crash (telefon 23 Dis 2026, server UIF: pemain dalam pandangan tukar aksesori; dulu dibuang dalam pintu #44).
void player_objects_after_process()
{
    if (Lives.empty() && player_objects_count() == 0)
        return;
    for (auto &e : Lives)
        e.second.seen = false;
    Refs.resize(player_objects_count());
    Refs.resize(player_objects_list(Refs.data(), Refs.size()));
    for (const PlayerObjectRef &r : Refs)
    {
        Live &l = Lives[(uint32_t)r.player * 16u + (uint32_t)r.slot];
        l.seen = true;
        if (l.version != r.object->version)
        {
            destroy(l);  // model / tulang baru: objek baru (R5 RemoveAttachedObject lalu cipta)
            l.version = r.object->version;
        }
        if (!ped_of(r.player))
        {
            destroy(l);  // ped keluar strim: objek dibuang, slot kekal sampai teras buang
            continue;
        }
        if (l.handle >= 0 && !object_of(l))
            l.handle = -1;  // GTA dah buang objek (tak patut untuk MISSION_OBJECT): cipta semula
        if (l.handle < 0)
            create(l, r.object->model, r.object->color);  // kolam objek penuh: cuba lagi frame seterusnya
    }
    for (auto it = Lives.begin(); it != Lives.end();)
    {
        if (!it->second.seen)
        {
            destroy(it->second);
            it = Lives.erase(it);
        }
        else
            ++it;
    }
}

// S13 EditAttachedObject: pemegang editor ikut tulang yang sama dengan objek
bool local_bone(int gta_bone, BonePose &b)
{
    CPed *ped = FindPlayerPed(-1);
    const RwMatrix *m = ped ? bone_matrix(ped, gta_bone) : NULL;
    if (!m || !finite(m->pos))
        return false;
    const RwV3d *const rows[3] = {&m->right, &m->up, &m->at};
    for (int i = 0; i < 3; i++)
    {
        b.axis[i][0] = rows[i]->x;
        b.axis[i][1] = rows[i]->y;
        b.axis[i][2] = rows[i]->z;
    }
    b.pos[0] = m->pos.x;
    b.pos[1] = m->pos.y;
    b.pos[2] = m->pos.z;
    return true;
}
}  // namespace game
}  // namespace mcsamp

// Pintu #44 (S12c). Hujung CWorld::ProcessPedsAfterPreRender: setiap objek tulang diletak di tulang ped pemain tu (tulang frame
// ni). Ped tiada / tersorok = objek dikeluarkan dari dunia. GTA sedang di tengah lukisan: jangan cipta atau padam apa-apa di sini.
extern "C" void mc_samp_peds_after_prerender(void)
{
    if (!mc_samp_active() || Lives.empty())
        return;
    for (auto &e : Lives)
    {
        Live &l = e.second;
        if (l.handle < 0)
            continue;
        const uint16_t player = (uint16_t)(e.first / 16u);
        const mcsamp::PlayerObject *p = mcsamp::player_object_slot(player, (int)(e.first % 16u));
        CPed *ped = p ? ped_of(player) : NULL;
        if (!ped || !place(l, ped, *p))
            hide(l);
    }
}
