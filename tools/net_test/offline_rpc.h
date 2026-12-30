// C++, tools/net_test/offline_rpc.h, Linux (tanpa GTA, tanpa server).
// Asas ujian luar talian: RPC dibuat dalam ujian diberi terus kepada pengendali teras lewat RakClient palsu. Bawa sekali
// samp_test.cpp (fungsi platform + log) dan game palsu; satu #include dalam satu .cpp ujian sahaja.
#pragma once

#define main samp_test_main
#include "samp_test.cpp"
#undef main

#include "../../source/samp/core/network_internal.h"

#include <initializer_list>
#include <map>

namespace
{
// RakClient palsu: setiap fungsi maya ke register_rpc, jadi RegisterAsRemoteProcedureCall simpan pengendali di sini
std::map<int *, void (*)(RPCParameters *)> Handlers;

void register_rpc(void *, int *id, void (*handler)(RPCParameters *))
{
    Handlers[id] = handler;
}

RakClientInterface *fake_client()
{
    static void *table[256];
    static void *object[1] = {table};
    for (void *&f : table)
        f = (void *)&register_rpc;
    return (RakClientInterface *)object;
}

void receive(int *id, RakNet::BitStream &bs)
{
    RPCParameters p = RPCParameters();
    p.input = bs.GetData();
    p.numberOfBitsOfData = bs.GetNumberOfBitsUsed();
    Handlers.at(id)(&p);
}

void write_floats(RakNet::BitStream &bs, std::initializer_list<float> values)
{
    for (float v : values)
        bs.Write(v);
}

size_t count_log(const char *part)
{
    std::lock_guard<std::mutex> k(Lock);
    size_t n = 0;
    for (const std::string &line : Log)
        n += line.find(part) != std::string::npos;
    return n;
}

int Failed;

void check(const char *what, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}
}  // namespace
