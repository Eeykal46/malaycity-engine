// C++, tools/fuzz_check/raknet_fuzz.cpp, Linux (tanpa GTA, tanpa server).
// Ujian fuzz RakNet vendor (source/samp/vendor/raknet) dengan AddressSanitizer: datagram UDP rawak ke ReliabilityLayer (ack,
// susunan, paket yang dipecah) dan paket RPC rawak ke RakPeer. 22 Dis 2026: jumpa dan dibaiki gelung tak tamat (julat ack
// 0..65535), tulis luar penimbal (paket pecah yang bukan gandaan 8 bit) dan limpahan panjang data RPC.
//
// Input: [u8 cara] kemudian cara 0 = ulangan [u16 panjang + bit 15 hantar][data] datagram, cara 1 = satu paket RPC.
#include "GetTime.h"
#include "PacketEnumerations.h"
#include "PluginInterface.h"
#include "RakPeer.h"
#include "ReliabilityLayer.h"

#include <cstdint>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <vector>

extern "C" void mc_samp_trace_rpc(int)
{
}

namespace
{
volatile unsigned Sum;

struct Peer : RakPeer
{
    using RakPeer::HandleRPCPacket;
};

void rpc_handler(RPCParameters *p)
{
    // setiap bait yang dijanjikan mesti boleh dibaca
    const unsigned n = (p->numberOfBitsOfData + 7) / 8;
    for (unsigned i = 0; i < n; i++)
        Sum = Sum + p->input[i];
}

void rpc_packet(const uint8_t *data, size_t size)
{
    static int ids[256];
    static Peer *peer = nullptr;
    if (!peer)
    {
        peer = new Peer();
        for (int i = 0; i < 256; i++)
        {
            ids[i] = i;
            peer->RegisterAsRemoteProcedureCall(&ids[i], rpc_handler);
        }
    }
    if (!size)
        return;
    std::vector<char> d(data, data + size);
    d[0] = (char)ID_RPC;
    PlayerID who;
    who.binaryAddress = 0x0100007F;
    who.port = 7777;
    peer->HandleRPCPacket(d.data(), (int)size, who);
}

void datagrams(const uint8_t *data, size_t size)
{
    static const SOCKET socket_id = socket(AF_INET, SOCK_DGRAM, 0);
    ReliabilityLayer layer;
    DataStructures::List<PluginInterface *> plugins;
    PlayerID who;
    who.binaryAddress = 0x0100007F;
    who.port = 9;
    for (unsigned steps = 0; size >= 2 && steps < 64; steps++)
    {
        size_t n = (size_t)(data[0] | ((data[1] & 0x7F) << 8));
        const bool send = (data[1] & 0x80) != 0;
        data += 2;
        size -= 2;
        if (n > size)
            n = size;
        std::vector<char> d(data, data + n);
        if (send)
        {
            d.push_back('x');
            layer.Send(d.data(), (int)d.size() * 8, HIGH_PRIORITY, (PacketReliability)(UNRELIABLE + n % 5),
                       (unsigned char)(n % 32), true, 576, RakNet::GetTimeNS());
        }
        else
            layer.HandleSocketReceiveFromConnectedPlayer(d.data(), (int)n, who, plugins, 576);
        data += n;
        size -= n;
        unsigned char *out = nullptr;
        for (int bits; (bits = layer.Receive(&out)) > 0;)
        {
            Sum = Sum + out[(bits + 7) / 8 - 1];
            delete[] out;
        }
        layer.Update(socket_id, who, 576, RakNet::GetTimeNS(), plugins);
    }
}
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 2)
        return 0;
    if (data[0] & 1)
        rpc_packet(data + 1, size - 1);
    else
        datagrams(data + 1, size - 1);
    return 0;
}
