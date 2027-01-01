// C++, tools/gta_harness/line.cpp, Linux x86_64. Lihat line.h.
#include "tools/gta_harness/line.h"

#include "mc_samp.h"

#include "source/samp/core/network.h"
#include "source/samp/core/samp_core.h"

#include "BitStream.h"
#include "NetworkTypes.h"
#include "PacketEnumerations.h"
#include "RakClientInterface.h"
#include "RakNetworkFactory.h"
#include "StringCompressor.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <initializer_list>
#include <map>
#include <vector>

namespace line
{
Shared *shared;
int Me;
Net net;
double Now;
int Sent[256];
int Unknown;
bool HipFire;
bool WalkKey;
uint32_t PcAnimation;
bool CjWalk;
Damage Given, Taken;
}  // namespace line

namespace
{
using namespace line;

std::map<int, void (*)(RPCParameters *)> Handlers;
std::deque<Packet *> Incoming;
uint32_t Seed;
uint32_t Read;            // surat telefon lain yang sudah diproses
double LastArrival;

float random01()
{
    Seed = Seed * 1103515245u + 12345u;
    return (float)((Seed >> 16) & 0x7FFF) / 32768.0f;
}

template <typename F> size_t slot_of(F member)
{
    size_t v[2] = {0, 0};
    memcpy(v, &member, sizeof(member));
    return (v[0] - 1) / sizeof(void *);
}
intptr_t ignore_call(void *)
{
    return 0;
}
RakNetStatisticsStruct Stats;
RakNetStatisticsStruct *stats_call(void *)
{
    return &Stats;
}
void ping_call(void *)
{
    ++Stats.messagesReceived;
}
bool connect_call(void *, const char *, unsigned short, unsigned short, unsigned, int)
{
    return true;
}

void post(int number, bool is_rpc, const uint8_t *data, int size, bool may_be_lost)
{
    if (size > (int)sizeof(Letter::data))
        return;
    Box &box = shared->box[Me];
    double a = Now + net.lag - std::log(1.0f - random01()) * net.noise;
    if (net.stall_every)
    {
        const double phase = std::fmod(Now + net.lag, (double)net.stall_every);
        if (phase < net.stall)
            a = std::fmax(a, Now + net.lag - phase + net.stall);
    }
    if (may_be_lost && random01() < net.loss)
        return;
    a = LastArrival = std::fmax(a, LastArrival);  // ikut turutan
    const uint32_t n = box.written.load(std::memory_order_relaxed);
    Letter &l = box.letters[n % Letters];
    l.sent = Now;
    l.arrives = a;
    l.number = (uint16_t)number;
    l.rpc = is_rpc;
    l.size = size;
    if (size)
        memcpy(l.data, data, (size_t)size);
    box.written.store(n + 1, std::memory_order_release);
}

bool send_packet(void *, RakNet::BitStream *bs, PacketPriority, PacketReliability reliability, char)
{
    const uint8_t *d = bs->GetData();
    const int size = bs->GetNumberOfBytesUsed();
    if (size < 1)
        return false;
    ++Sent[d[0]];
    uint8_t copy[68];  // 207: bait 64 - 67 = animasi, bit 31 = animasi asli GTA
    if (d[0] == ID_PLAYER_SYNC && size == 69 && PcAnimation && (d[68] & 0x80))
    {
        memcpy(copy, d + 1, 64);
        memcpy(copy + 64, &PcAnimation, 4);
        post(d[0], false, copy, 68, true);
        return true;
    }
    post(d[0], false, d + 1, size - 1, reliability == UNRELIABLE || reliability == UNRELIABLE_SEQUENCED);
    return true;
}
bool send_rpc(void *, int *id, RakNet::BitStream *bs)
{
    if (*id == 115)  // [bit kena][u16 pemain][f32][u32 senjata][u32 bahagian badan]
    {
        RakNet::BitStream in(bs->GetData(), (unsigned)bs->GetNumberOfBytesUsed(), false);
        bool taking = false;
        uint16_t other = 0;
        float amount = 0.0f;
        uint32_t weapon = 0;
        in.Read(taking);
        in.Read(other);
        in.Read(amount);
        in.Read(weapon);
        Damage &d = taking ? Taken : Given;
        if (other != 0xFFFF && weapon != 37 && weapon != 17 && weapon != 49)  // api, gas, dilanggar: mangsa sahaja yang melapor (macam PC)
            ++d.count, d.total += amount;
    }
    post(*id, true, bs ? bs->GetData() : nullptr, bs ? bs->GetNumberOfBytesUsed() : 0, false);
    return true;
}
void register_rpc(void *, int *id, void (*handler)(RPCParameters *))
{
    Handlers[*id] = handler;
}
Packet *receive_packet(void *)
{
    if (Incoming.empty())
        return nullptr;
    Packet *p = Incoming.front();
    Incoming.pop_front();
    return p;
}
void free_packet(void *, Packet *p)
{
    free(p->data);
    delete p;
}

void packet(const RakNet::BitStream &bs)
{
    Packet *p = new Packet();
    p->length = (unsigned)bs.GetNumberOfBytesUsed();
    p->bitSize = (unsigned)bs.GetNumberOfBitsUsed();
    p->data = (unsigned char *)malloc(p->length);
    memcpy(p->data, bs.GetData(), p->length);
    Incoming.push_back(p);
}
// open.mp writeCompressedPercentPair
uint8_t percent_pair(uint8_t health, uint8_t armour)
{
    const auto part = [](uint8_t v) { return (uint8_t)(v >= 100 ? 0xF : v / 7); };
    return (uint8_t)(part(health) << 4 | part(armour));
}

// ---- server tiruan: apa yang telefon lain hantar -> apa yang kita terima (open.mp Shared/NetCode write())
void relay_onfoot(uint16_t from, RakNet::BitStream &in)
{
    uint16_t lr = 0, ud = 0, keys = 0, surf = 0;
    float x, y, z, qw, qx, qy, qz, vx, vy, vz, sx, sy, sz;
    uint8_t health = 0, armour = 0, weapon = 0, action = 0;
    uint32_t animation = 0;
    in.Read(lr);
    in.Read(ud);
    in.Read(keys);
    in.Read(x);
    in.Read(y);
    in.Read(z);
    in.Read(qw);
    in.Read(qx);
    in.Read(qy);
    in.Read(qz);
    in.Read(health);
    in.Read(armour);
    in.Read(weapon);
    in.Read(action);
    in.Read(vx);
    in.Read(vy);
    in.Read(vz);
    in.Read(sx);
    in.Read(sy);
    in.Read(sz);
    in.Read(surf);
    if (!in.Read(animation))
        return;
    if (HipFire)
        keys &= (uint16_t)~128;
    const float push = std::hypot((float)(int16_t)lr, (float)(int16_t)ud);
    if (WalkKey && push > 0.0f)
    {
        keys |= 1024;
        lr = (uint16_t)(int16_t)((int16_t)lr * 128.0f / push);
        ud = (uint16_t)(int16_t)((int16_t)ud * 128.0f / push);
    }
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_PLAYER_SYNC);
    bs.Write(from);
    bs.Write(lr > 0);
    if (lr)
        bs.Write(lr);
    bs.Write(ud > 0);
    if (ud)
        bs.Write(ud);
    bs.Write(keys);
    bs.Write(x);
    bs.Write(y);
    bs.Write(z);
    bs.WriteNormQuat(qw, qx, qy, qz);
    bs.Write(percent_pair(health, armour));
    bs.Write(weapon);
    bs.Write(action);
    bs.WriteVector(vx, vy, vz);
    bs.Write(surf > 0);
    if (surf)
    {
        bs.Write(surf);
        bs.Write(sx);
        bs.Write(sy);
        bs.Write(sz);
    }
    bs.Write((animation & 0xFFFF) > 0);
    if (animation & 0xFFFF)
        bs.Write(animation);
    packet(bs);
}

void relay_incar(uint16_t from, RakNet::BitStream &in)
{
    uint16_t vehicle = 0, lr = 0, ud = 0, keys = 0, trailer = 0;
    float qw, qx, qy, qz, x, y, z, vx, vy, vz, health = 0;
    uint8_t hp = 0, armour = 0, weapon = 0, siren = 0, gear = 0;
    uint32_t extra = 0;
    in.Read(vehicle);
    in.Read(lr);
    in.Read(ud);
    in.Read(keys);
    in.Read(qw);
    in.Read(qx);
    in.Read(qy);
    in.Read(qz);
    in.Read(x);
    in.Read(y);
    in.Read(z);
    in.Read(vx);
    in.Read(vy);
    in.Read(vz);
    in.Read(health);
    in.Read(hp);
    in.Read(armour);
    in.Read(weapon);
    in.Read(siren);
    in.Read(gear);
    in.Read(trailer);
    if (!in.Read(extra))
        return;
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_VEHICLE_SYNC);
    bs.Write(from);
    bs.Write(vehicle);
    bs.Write(lr);
    bs.Write(ud);
    bs.Write(keys);
    bs.WriteNormQuat(qw, qx, qy, qz);
    bs.Write(x);
    bs.Write(y);
    bs.Write(z);
    bs.WriteVector(vx, vy, vz);
    bs.Write((uint16_t)health);
    bs.Write(percent_pair(hp, armour));
    bs.Write(weapon);
    bs.Write(siren != 0);
    bs.Write(gear != 0);
    bs.Write(extra > 0);
    if (extra)
        bs.Write(extra);
    bs.Write(trailer > 0);
    if (trailer)
        bs.Write(trailer);
    packet(bs);
}

void relay(const Letter &l)
{
    const uint16_t from = (uint16_t)(1 - Me);
    RakNet::BitStream in((unsigned char *)l.data, (unsigned)l.size, false);
    if (l.rpc)
    {
        Bytes b;
        switch (l.number)
        {
        case 26:   // naik kenderaan: [u16 pemain] + sama
        case 154:  // keluar
        case 96:   // SCM event (mod, cat, warna)
            b << from;
            b.data.insert(b.data.end(), l.data, l.data + l.size);
            server(l.number, b);
            break;
        case 106:  // kerosakan kenderaan: sama
            b.data.assign(l.data, l.data + l.size);
            server(l.number, b);
            break;
        case 53:  // mati -> 166
            b << from;
            server(166, b);
            break;
        case 25:   // ClientJoin
        case 52:   // spawn
        case 118:  // interior
        case 115:  // kena / beri rosak
        case 136:  // kenderaan musnah
        case 155:  // skor + ping
        case 103:  // ClientCheck
            break;
        default:
            ++Unknown;
            break;
        }
        return;
    }
    switch (l.number)
    {
    case ID_PLAYER_SYNC:
        relay_onfoot(from, in);
        break;
    case ID_VEHICLE_SYNC:
        relay_incar(from, in);
        break;
    case ID_PASSENGER_SYNC:
    case ID_UNOCCUPIED_SYNC:
    case ID_TRAILER_SYNC:
    case ID_AIM_SYNC:
    case ID_BULLET_SYNC:
    {
        RakNet::BitStream bs;  // [id paket][u16 pemain][sama]
        bs.Write((uint8_t)l.number);
        bs.Write(from);
        const bool camera = HipFire && l.number == ID_AIM_SYNC;
        if (camera)
            bs.Write((uint8_t)4);
        bs.Write((const char *)l.data + camera, l.size - camera);
        packet(bs);
        break;
    }
    default:
        break;
    }
}
}  // namespace

RakClientInterface *RakNetworkFactory::GetRakClientInterface(void)
{
    static void *table[128];
    static void *object[1] = {table + 2};
    for (void *&f : table)
        f = (void *)&ignore_call;
    void **m = table + 2;
    typedef RakClientInterface K;
    m[slot_of(&K::RegisterAsRemoteProcedureCall)] = (void *)&register_rpc;
    m[slot_of(&K::Receive)] = (void *)&receive_packet;
    m[slot_of(&K::DeallocatePacket)] = (void *)&free_packet;
    m[slot_of(&K::Connect)] = (void *)&connect_call;
    m[slot_of(&K::GetStatistics)] = (void *)&stats_call;
    m[slot_of(static_cast<void (K::*)(void)>(&K::PingServer))] = (void *)&ping_call;
    m[slot_of(static_cast<bool (K::*)(RakNet::BitStream *, PacketPriority, PacketReliability, char)>(&K::Send))] = (void *)&send_packet;
    m[slot_of(static_cast<bool (K::*)(int *, RakNet::BitStream *, PacketPriority, PacketReliability, char, bool, NetworkID, RakNet::BitStream *)>(&K::RPC))] =
        (void *)&send_rpc;
    return (RakClientInterface *)object;
}

namespace line
{
Bytes &Bytes::text(const char *t)
{
    const size_t n = strlen(t);
    *this << (uint8_t)n;
    data.insert(data.end(), t, t + n);
    return *this;
}

static void call(int number, const uint8_t *data, int size)
{
    const auto h = Handlers.find(number);
    if (h == Handlers.end())
    {
        printf("no handler for RPC %d\n", number);
        return;
    }
    std::vector<uint8_t> copy(data, data + size);
    copy.push_back(0);
    RPCParameters p = RPCParameters();
    p.input = copy.data();
    p.numberOfBitsOfData = (unsigned)size * 8;
    h->second(&p);
}

void server(int number, const Bytes &b)
{
    call(number, b.data.data(), (int)b.data.size());
}

void start(int me, const char *name, bool lag_compensation)
{
    Me = me;
    Seed = 77u + (uint32_t)me * 1000u;
    Read = 0;
    LastArrival = 0.0;
    memset(Sent, 0, sizeof(Sent));
    Unknown = 0;
    Given = Taken = Damage();
    StringCompressor::AddReference();
    mc_samp_setup(1, name);
    mc_samp_server("127.0.0.1", 7777, "", "0.3.7");
    RakNet::BitStream bs;  // InitGame: nilai lalai server SA-MP
    for (bool b : {true, CjWalk, false, false})
        bs.WriteCompressed(b);
    bs.Write(200.0f);
    bs.WriteCompressed(false);
    bs.Write(70.0f);
    for (bool b : {false, true, false})
        bs.WriteCompressed(b);
    bs.Write((int32_t)3);
    bs.Write((uint16_t)me);
    bs.WriteCompressed(true);
    bs.Write((int32_t)1);
    bs.Write((uint8_t)12);
    bs.Write((uint8_t)10);
    bs.Write(0.008f);
    bs.WriteCompressed(false);
    bs.Write((int32_t)0);
    bs.WriteCompressed(false);
    for (int32_t v : {40 + net.players, 40 + net.players, 40, 10, lag_compensation ? 1 : 0})  // onfoot_rate, incar_rate, weapon_rate
        bs.Write(v);
    bs.Write((uint8_t)4);
    bs.Write("Test", 4);
    const std::vector<char> models(212, 0);
    bs.Write(models.data(), 212);
    bs.Write((int32_t)0);
    call(139, bs.GetData(), bs.GetNumberOfBytesUsed());
    server(137, (Bytes() << (uint16_t)(1 - me) << (uint32_t)0xFF8800FF << (uint8_t)0).text(me ? "Ali" : "Bob"));
}

static void spawn_info(Bytes &b, float x, float y, float z, float angle)
{
    b << (uint8_t)255 << (int32_t)7 << (uint8_t)0 << x << y << z << angle;
    for (int i = 0; i < 6; i++)
        b << (int32_t)0;
}

void spawn_me(float x, float y, float z, float angle)
{
    Bytes b;
    b << (uint8_t)1;
    spawn_info(b, x, y, z, angle);
    server(128, b);
    server(129, Bytes() << (uint8_t)2);  // SpawnPlayer
}

void stream_player(int id, float x, float y, float z, float angle)
{
    Bytes b;
    b << (uint16_t)id << (uint8_t)255 << (int32_t)7 << x << y << z << angle << (uint32_t)0xFF8800FF << (uint8_t)4;
    for (int i = 0; i < 11; i++)
        b << (uint16_t)999;
    server(32, b);
}

void stream_vehicle(uint16_t id, int32_t model, float x, float y, float z, float angle)
{
    Bytes b;
    b << id << model << x << y << z << angle << (uint8_t)1 << (uint8_t)1 << 1000.0f << (uint8_t)0;
    for (int i = 0; i < 40; i++)  // kerosakan, siren, komponen, warna badan
        b << (uint8_t)0;
    server(164, b);
}

void apply_animation(int id, const char *lib, const char *name, float delta, bool loop, bool lock_x, bool lock_y, bool freeze, int32_t time)
{
    RakNet::BitStream bs;
    bs.Write((uint16_t)id);
    for (const char *t : {lib, name})
    {
        bs.Write((uint8_t)strlen(t));
        bs.Write(t, (int)strlen(t));
    }
    bs.Write(delta);
    for (bool b : {loop, lock_x, lock_y, freeze})
        bs.Write(b);
    bs.Write(time);
    call(86, bs.GetData(), bs.GetNumberOfBytesUsed());
}

void deliver()
{
    Box &box = shared->box[1 - Me];
    while (Read < box.written.load(std::memory_order_acquire) && box.letters[Read % Letters].arrives <= Now)
        relay(box.letters[Read++ % Letters]);
}
}  // namespace line
