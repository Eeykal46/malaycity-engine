// C++, mc/samp/core/pemain_saya.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Pemain sendiri SA-MP 0.3.7, fasa S2 (docs/SAMP_FASA.md). Ditulis semula dari client Android lama
// (net/localplayer.cpp: Process, ProcessClassSelection, HandleClassSelection, Spawn, SendNext/PrevClass, SendSpawn,
// SendWastedNotification, UpdateRemoteInterior; net/netrpc.cpp: RequestClass, RequestSpawn; net/scriptrpc.cpp:
// ScrSetSpawnInfo, ScrSetPlayerPos/PosFindZ/FacingAngle/Skin/Interior/Health/Armour, ScrTogglePlayerControllable,
// ScrSetCameraPos/LookAt/BehindPlayer, ScrForceSpawnSelection), tanpa kod GTA: kerja dalam game lewat game.h.
// Format paket disemak dengan open.mp (Shared/NetCode/class.hpp + core.hpp) dan pengendali server (player_pool.hpp,
// Components/Classes): RequestClass dan RequestSpawn tak dijawab server bila pemain dah spawn dan belum mati, jadi
// mati asas (RPC 53) masuk S2 supaya ForceClassSelection dan spawn semula boleh jalan. Pembunuh + kill feed: S9.
#include "pemain_saya.h"

#include "game.h"
#include "mc_samp.h"
#include "rangkaian.h"
#include "rangkaian_dalam.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>

namespace
{
using namespace mcsamp;

constexpr uint16_t TiadaPemain = 0xFFFF;         // INVALID_PLAYER_ID
constexpr uint32_t TungguLepasMati = 1000;       // ms: animasi mati mesti bermula dulu sebelum semak "dah hidup"
constexpr uint32_t HadAliranMati = 6000;         // ms: aliran mati GTA tak bermula langsung -> hidupkan terus
constexpr int BunyiSeterus = 1052, BunyiSebelum = 1053;  // client lama SendNextClass / SendPrevClass

uint32_t ms_sekarang()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

InfoSpawn Info;
bool AdaInfo;          // m_bHasSpawnInfo
int Kelas;             // m_iSelectedClass
int SkinPapar = -1;    // skin kelas terpilih (jawapan RequestClass), -1 = belum ada: info pulau skrin pilih kelas
bool BolehSpawn;       // m_bClearedToSpawn: jawapan RequestClass "boleh"
bool TungguSpawn;      // m_bWaitingForSpawnRequestReply
bool Skrin;            // m_bSpawnDialogShowed: skrin pilih kelas mcui terbuka
bool Aktif;            // m_bIsActive: dah spawn dan hidup
bool Mati;             // m_bIsWasted
bool MahuKelasLain;    // m_bWantsAnotherClass (ForceClassSelection)
bool Pertama = true;   // bFirstSpawn: spawn pertama tak panggil SetInitialState (client lama: sekali setiap app)
bool SkrinMuat;        // skrin muat (kamera atas LS) sudah disedia untuk tempoh tak tersambung ni
bool HidupPaksa;       // aliran mati GTA tak bermula: health dipulihkan terus (sekali setiap kematian)
uint8_t Interior;      // m_byteCurInterior: interior terakhir dilapor ke server (RPC 118)
uint32_t MasaMati;
unsigned BilSpawn, BilMati, BilSkrin;
std::string UiTerakhir;  // JSON "spawn" terakhir ke mcui (elak hantar berulang)
char Status[48];

// had log RPC skrip: sesetengah gamemode panggil SetPlayerPos / SetPlayerHealth kerap
unsigned BilLogSkrip;
bool log_skrip()
{
    ++BilLogSkrip;
    return BilLogSkrip <= 80 || BilLogSkrip % 100 == 0;
}

bool sah(float a)
{
    return std::isfinite(a) && std::fabs(a) < 100000.0f;
}

int bilangan_kelas()
{
    const int n = tetapan().spawn_ada;
    return n > 0 ? n : 1;
}

// ---------------------------------------------------------------- UI mcui

// "spawn": {"v":1,"c":<kelas 1..n>,"n":<bilangan kelas server>,"s":<skin, -1 belum tahu>} atau {"v":0}
void ui_spawn()
{
    char j[96];
    if (Skrin)
        snprintf(j, sizeof(j), "{\"v\":1,\"c\":%d,\"n\":%d,\"s\":%d}", Kelas + 1, (int)tetapan().spawn_ada, SkinPapar);
    else
        snprintf(j, sizeof(j), "{\"v\":0}");
    if (UiTerakhir == j)
        return;
    UiTerakhir = j;
    mc_ui_hantar("spawn", j);
}

// Notis pulau sekejap (gaya launcher, English; notis lain, chat lain): note_srv mcui terima rentetan JSON.
void notis_ralat(const char *teks)
{
    char j[160];
    snprintf(j, sizeof(j), "\"{\\\"k\\\":\\\"err\\\",\\\"t\\\":\\\"%s\\\",\\\"ms\\\":3000}\"", teks);
    mc_ui_hantar("note_srv", j);
}

void buka_skrin()
{
    if (Skrin)
        return;
    Skrin = true;
    BilSkrin++;
    mc_samp_log("skrin pilih kelas dibuka #%u (kelas %d/%d)", BilSkrin, Kelas + 1, bilangan_kelas());
    ui_spawn();
}

void tutup_skrin()
{
    if (!Skrin)
        return;
    Skrin = false;
    ui_spawn();
}

// ---------------------------------------------------------------- client -> server

void minta_kelas(int k)
{
    RakNet::BitStream bs;
    bs.Write((int32_t)k);  // int32 macam client lama (open.mp baca uint16: bait rendah sama)
    hantar_rpc(&RPC_RequestClass, bs, RELIABLE);
    mc_samp_log("RequestClass kelas %d dihantar", k);
}

void minta_spawn()
{
    RakNet::BitStream bs;
    hantar_rpc(&RPC_RequestSpawn, bs, RELIABLE);
    mc_samp_log("RequestSpawn dihantar (kelas %d)", Kelas);
}

// client lama HandleClassSelection
void pilih_kelas()
{
    BolehSpawn = false;
    game::pilih_kelas();
}

// client lama CLocalPlayer::Spawn
bool spawn()
{
    if (!AdaInfo)
    {
        mc_samp_log("spawn diabaikan: tiada info spawn (jawapan RequestClass / SetSpawnInfo belum diterima)");
        return false;
    }
    if (!game::ped_ada())
    {
        mc_samp_log("spawn diabaikan: ped pemain belum wujud");
        return false;
    }
    tutup_skrin();
    const bool pertama = Pertama;
    Pertama = false;
    game::spawn(Info, pertama);
    Mati = false;
    Aktif = true;
    TungguSpawn = false;
    HidupPaksa = false;

    RakNet::BitStream bs;
    hantar_rpc(&RPC_Spawn, bs, RELIABLE_ORDERED);
    BilSpawn++;
    mc_samp_log("Spawn #%u: skin %d di (%.2f, %.2f, %.2f) sudut %.1f, pasukan %u, senjata %d/%d/%d%s; RPC 52 dihantar",
                BilSpawn, (int)Info.skin, Info.x, Info.y, Info.z, Info.sudut, (unsigned)Info.pasukan,
                (int)Info.senjata[0], (int)Info.senjata[1], (int)Info.senjata[2], pertama ? " (pertama)" : "");
    return true;
}

// client lama: kesan mati dalam CLocalPlayer::Process + SendWastedNotification
void mati(uint32_t sekarang)
{
    const uint8_t sebab = game::sebab_mati();
    RakNet::BitStream bs;
    bs.Write(sebab);
    bs.Write(TiadaPemain);
    hantar_rpc(&RPC_Death, bs, RELIABLE_ORDERED);
    Aktif = false;
    Mati = true;
    MasaMati = sekarang;
    HidupPaksa = false;
    BilMati++;
    game::kawal(true);  // client lama: TogglePlayerControllable(true) sebelum aliran mati GTA
    game::bunuh();
    mc_samp_log("mati #%u: RPC 53 dihantar (sebab %u, pembunuh tiada), %s", BilMati, (unsigned)sebab,
                MahuKelasLain ? "lepas hidup semula: pilih kelas (ForceClassSelection)"
                              : (BolehSpawn ? "lepas hidup semula: spawn semula" : "lepas hidup semula: pilih kelas"));
}

// ---------------------------------------------------------------- RPC server -> client

// PLAYER_SPAWN_INFO 0.3.7 (open.mp SetSpawnInfo / PlayerRequestClassResponse tanpa DL)
bool baca_info(RakNet::BitStream &bs, InfoSpawn &s)
{
    bs.Read(s.pasukan);
    bs.Read(s.skin);
    bs.Read(s.lain);
    bs.Read(s.x);
    bs.Read(s.y);
    bs.Read(s.z);
    bs.Read(s.sudut);
    for (int i = 0; i < 3; i++)
        bs.Read(s.senjata[i]);
    bool ok = true;
    for (int i = 0; i < 3; i++)
        ok = bs.Read(s.peluru[i]) && ok;
    return ok && sah(s.x) && sah(s.y) && sah(s.z) && sah(s.sudut);
}

// RPC 128 jawapan: u8 boleh + PLAYER_SPAWN_INFO (client lama RequestClass + HandleClassSelectionOutcome)
void rpc_request_class(RPCParameters *r)
{
    BACA_RPC(r);
    uint8_t boleh = 0;
    InfoSpawn s;
    bs.Read(boleh);
    const bool cukup = baca_info(bs, s);
    if (boleh && cukup)
    {
        Info = s;
        AdaInfo = true;
        BolehSpawn = true;
        SkinPapar = s.skin;
        game::kosong_senjata();
        game::skin(s.skin);
    }
    mc_samp_log("RequestClass kelas %d: boleh %u, skin %d, pos (%.2f, %.2f, %.2f) sudut %.1f, senjata %d/%d/%d%s", Kelas,
                (unsigned)boleh, (int)s.skin, s.x, s.y, s.z, s.sudut, (int)s.senjata[0], (int)s.senjata[1],
                (int)s.senjata[2], cukup ? "" : " (PENDEK / tak sah, diabaikan)");
    ui_spawn();
}

// RPC 129: jawapan RequestSpawn (0 tolak, 1 boleh) atau SpawnPlayer server (2). open.mp tulis uint32: bait pertama
// sama dengan uint8 client lama.
void rpc_request_spawn(RPCParameters *r)
{
    BACA_RPC(r);
    uint8_t hasil = 0;
    bs.Read(hasil);
    if (hasil == 2 || (hasil && TungguSpawn))
    {
        mc_samp_log("RequestSpawn: jawapan %u (%s), spawn", (unsigned)hasil, hasil == 2 ? "SpawnPlayer server" : "boleh");
        spawn();
        return;
    }
    const bool menunggu = TungguSpawn;
    TungguSpawn = false;
    mc_samp_log("RequestSpawn ditolak: jawapan %u%s", (unsigned)hasil, menunggu ? "" : " (tak menunggu)");
    if (Skrin && hasil == 0)
        notis_ralat("Spawn denied");
}

// RPC 68
void rpc_set_spawn_info(RPCParameters *r)
{
    BACA_RPC(r);
    InfoSpawn s;
    if (!baca_info(bs, s))
    {
        mc_samp_log("SetSpawnInfo pendek / tak sah, diabaikan");
        return;
    }
    Info = s;
    AdaInfo = true;
    mc_samp_log("SetSpawnInfo: skin %d, pos (%.2f, %.2f, %.2f) sudut %.1f, pasukan %u, senjata %d/%d/%d", (int)s.skin,
                s.x, s.y, s.z, s.sudut, (unsigned)s.pasukan, (int)s.senjata[0], (int)s.senjata[1], (int)s.senjata[2]);
}

// RPC 74: tiada data. Berkesan bila pemain hidup semula lepas mati (SA-MP: "sehingga spawn seterusnya").
void rpc_force_class(RPCParameters *r)
{
    (void)r;
    MahuKelasLain = true;
    mc_samp_log("ForceClassSelection: pilih kelas selepas mati / spawn seterusnya");
}

bool baca_vec(RPCParameters *r, float &x, float &y, float &z)
{
    BACA_RPC(r);
    return bs.Read(x) && bs.Read(y) && bs.Read(z) && sah(x) && sah(y) && sah(z);
}

void rpc_pos(RPCParameters *r)  // 12
{
    float x, y, z;
    if (!baca_vec(r, x, y, z))
        return;
    if (log_skrip())
        mc_samp_log("SetPlayerPos (%.2f, %.2f, %.2f)", x, y, z);
    game::kedudukan(x, y, z);
}

void rpc_pos_cari_z(RPCParameters *r)  // 13
{
    float x, y, z;
    if (!baca_vec(r, x, y, z))
        return;
    if (log_skrip())
        mc_samp_log("SetPlayerPosFindZ (%.2f, %.2f, %.2f)", x, y, z);
    game::kedudukan_cari_z(x, y, z);
}

void rpc_sudut(RPCParameters *r)  // 19
{
    BACA_RPC(r);
    float a = 0.0f;
    if (!bs.Read(a) || !sah(a))
        return;
    if (log_skrip())
        mc_samp_log("SetPlayerFacingAngle %.1f", a);
    game::sudut(a);
}

void rpc_skin(RPCParameters *r)  // 153: u32 id pemain + u32 skin (0.3.7)
{
    BACA_RPC(r);
    uint32_t id = 0, skin = 0;
    if (!bs.Read(id) || !bs.Read(skin))
        return;
    if (id != tetapan().id_saya)
    {
        if (log_skrip())
            mc_samp_log("SetPlayerSkin id %u skin %u: pemain lain (fasa S3), diabaikan", (unsigned)id, (unsigned)skin);
        return;
    }
    if (log_skrip())
        mc_samp_log("SetPlayerSkin (saya) %u", (unsigned)skin);
    game::skin((int32_t)skin);
}

void rpc_interior(RPCParameters *r)  // 156
{
    BACA_RPC(r);
    uint8_t i = 0;
    if (!bs.Read(i))
        return;
    if (log_skrip())
        mc_samp_log("SetPlayerInterior %u", (unsigned)i);
    game::interior(i);
}

void rpc_kawal(RPCParameters *r)  // 15
{
    BACA_RPC(r);
    uint8_t boleh = 1;
    if (!bs.Read(boleh))
        return;
    if (log_skrip())
        mc_samp_log("TogglePlayerControllable %u", (unsigned)boleh);
    game::kawal(boleh != 0);
}

void rpc_health(RPCParameters *r)  // 14
{
    BACA_RPC(r);
    float h = 0.0f;
    if (!bs.Read(h) || !sah(h))
        return;
    if (log_skrip())
        mc_samp_log("SetPlayerHealth %.1f", h);
    game::health(h);
}

void rpc_armour(RPCParameters *r)  // 66
{
    BACA_RPC(r);
    float a = 0.0f;
    if (!bs.Read(a) || !sah(a))
        return;
    if (log_skrip())
        mc_samp_log("SetPlayerArmour %.1f", a);
    game::armour(a);
}

void rpc_kamera_pos(RPCParameters *r)  // 157
{
    float x, y, z;
    if (!baca_vec(r, x, y, z))
        return;
    if (log_skrip())
        mc_samp_log("SetPlayerCameraPos (%.2f, %.2f, %.2f)", x, y, z);
    game::kamera_kedudukan(x, y, z);
}

void rpc_kamera_pandang(RPCParameters *r)  // 158: vec3 + u8 jenis (1 gerak, 2 potong)
{
    BACA_RPC(r);
    float x = 0.0f, y = 0.0f, z = 0.0f;
    uint8_t jenis = 2;
    if (!bs.Read(x) || !bs.Read(y) || !bs.Read(z) || !sah(x) || !sah(y) || !sah(z))
        return;
    bs.Read(jenis);
    if (jenis < 1 || jenis > 2)
        jenis = 2;  // client lama
    if (log_skrip())
        mc_samp_log("SetPlayerCameraLookAt (%.2f, %.2f, %.2f) jenis %u", x, y, z, (unsigned)jenis);
    game::kamera_pandang(x, y, z, jenis);
}

void rpc_kamera_belakang(RPCParameters *r)  // 162
{
    (void)r;
    if (log_skrip())
        mc_samp_log("SetCameraBehindPlayer");
    game::kamera_belakang();
}
}  // namespace

namespace mcsamp
{
void daftar_rpc_pemain(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_RequestClass, rpc_request_class);
    k->RegisterAsRemoteProcedureCall(&RPC_RequestSpawn, rpc_request_spawn);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetSpawnInfo, rpc_set_spawn_info);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrForceSpawnSelection, rpc_force_class);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerPos, rpc_pos);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerPosFindZ, rpc_pos_cari_z);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerFacingAngle, rpc_sudut);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerSkin, rpc_skin);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetInterior, rpc_interior);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrTogglePlayerControllable, rpc_kawal);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerHealth, rpc_health);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerArmour, rpc_armour);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetCameraPos, rpc_kamera_pos);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetCameraLookAt, rpc_kamera_pandang);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetCameraBehindPlayer, rpc_kamera_belakang);
}

void pemain_saya_proses()
{
    if (keadaan() != Keadaan::Tersambung)
    {
        // client lama ProcessLoadingScreen: setiap frame selagi belum / tak tersambung (cari server, menyambung,
        // gmx, putus)
        if (!SkrinMuat)
            SkrinMuat = game::skrin_muat_mula();
        game::skrin_muat();
        return;
    }
    SkrinMuat = false;
    game::proses();
    if (!game::ped_ada())
        return;
    const uint32_t sekarang = ms_sekarang();

    if (Aktif)
    {
        if (game::ped_mati())
        {
            mati(sekarang);
            return;
        }
        const uint8_t i = game::interior();
        if (i != Interior)
        {
            // client lama UpdateRemoteInterior -> OnPlayerInteriorChange di server
            const uint8_t lama = Interior;
            Interior = i;
            RakNet::BitStream bs;
            bs.Write(i);
            hantar_rpc(&RPC_SetInteriorId, bs, RELIABLE);
            mc_samp_log("interior berubah %u -> %u: RPC 118 dihantar", (unsigned)lama, (unsigned)i);
        }
        return;
    }

    if (Mati)
    {
        if (sekarang - MasaMati < TungguLepasMati)
            return;
        if (game::ped_sedang_mati())
            return;
        if (game::ped_health() <= 0.0f)
        {
            // health 0 tapi GTA tak mulakan aliran mati (ped tak masuk animasi mati): jangan tersangkut
            if (!HidupPaksa && sekarang - MasaMati >= HadAliranMati)
            {
                HidupPaksa = true;
                mc_samp_log("aliran mati GTA tak bermula dalam %u ms: health dipulihkan terus", HadAliranMati);
                game::health(100.0f);
            }
            if (BolehSpawn && !MahuKelasLain)
                return;  // client lama: Spawn hanya bila health > 0
        }
        if (BolehSpawn && !MahuKelasLain)
        {
            mc_samp_log("hidup semula: spawn semula");
            spawn();
        }
        else
        {
            mc_samp_log("hidup semula: pilih kelas%s", MahuKelasLain ? " (ForceClassSelection)" : "");
            Mati = false;
            pilih_kelas();
            MahuKelasLain = false;
        }
        return;
    }

    // client lama ProcessClassSelection: skrin + minta kelas sekali bila belum spawn
    if (!Skrin && !game::ped_sedang_mati())
    {
        buka_skrin();
        minta_kelas(Kelas);
    }
}

void pemain_saya_tersambung()
{
    mc_samp_log("pemain sendiri: tersambung, pilih kelas (%d kelas di server)", (int)tetapan().spawn_ada);
    pilih_kelas();
}

void pemain_saya_putus()
{
    tutup_skrin();
    Aktif = false;
    Mati = false;
    Kelas = 0;
    SkinPapar = -1;
    AdaInfo = false;
    BolehSpawn = false;
    TungguSpawn = false;
    MahuKelasLain = false;
    HidupPaksa = false;
    Interior = 0;
    SkrinMuat = false;
    mc_samp_log("pemain sendiri: reset (tak tersambung), skrin muat");
}

void pemain_saya_butang(ButangSpawn b)
{
    if (keadaan() != Keadaan::Tersambung || !Skrin)
        return;
    const int n = bilangan_kelas();
    switch (b)
    {
    case ButangSpawn::Seterus:
    case ButangSpawn::Sebelum:
        BolehSpawn = false;
        Kelas = b == ButangSpawn::Seterus ? (Kelas + 1) % n : (Kelas + n - 1) % n;
        SkinPapar = -1;
        game::bunyi(b == ButangSpawn::Seterus ? BunyiSeterus : BunyiSebelum);
        minta_kelas(Kelas);
        ui_spawn();
        break;
    case ButangSpawn::Spawn:
        minta_spawn();
        TungguSpawn = true;
        break;
    }
}

void pemain_saya_ui_semula()
{
    UiTerakhir.clear();
    ui_spawn();
}

const char *pemain_saya_status()
{
    if (keadaan() != Keadaan::Tersambung)
        Status[0] = 0;
    else if (Aktif)
        snprintf(Status, sizeof(Status), "spawn #%u", BilSpawn);
    else if (Mati)
        snprintf(Status, sizeof(Status), "mati");
    else if (Skrin)
        snprintf(Status, sizeof(Status), "pilih kelas %d/%d", Kelas + 1, bilangan_kelas());
    else
        Status[0] = 0;
    return Status;
}
}  // namespace mcsamp
