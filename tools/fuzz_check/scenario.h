// C++, tools/fuzz_check/scenario.h, Linux (tanpa GTA, tanpa server).
// Alat bersama untuk ujian turutan RPC (tools/spectate_check, tools/actor_check): teras SA-MP + game palsu + sambungan
// palsu ujian fuzz yang sudah spawn, jam palsu. Log + mesej mcui ("UI ...") = Lines, paket + RPC (1000 + nombor) yang
// dihantar = Sent.
#pragma once
#define MC_SCENARIO
#include "fuzz_check.cpp"

namespace
{
std::vector<std::string> Lines;
std::vector<SentData> Sent;
int Failed;

void check(const char *what, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}

void clear()
{
    Lines.clear();
    Sent.clear();
}

size_t logged(const char *part)
{
    size_t n = 0;
    for (const std::string &l : Lines)
        n += l.find(part) != std::string::npos;
    return n;
}

size_t sent(int number)
{
    size_t n = 0;
    for (const SentData &d : Sent)
        n += d.number == number;
    return n;
}

const std::string *last(int number)
{
    for (size_t i = Sent.size(); i-- > 0;)
        if (Sent[i].number == number)
            return &Sent[i].data;
    return nullptr;
}

template <typename T> T value(const std::string &d, size_t at)
{
    T v = T();
    if (at + sizeof(T) <= d.size())
        memcpy(&v, d.data() + at, sizeof(T));
    return v;
}

void frames(int n, unsigned ms = 16)
{
    for (int i = 0; i < n; i++)
        frame(ms);
}

template <typename... T> void call(int number, T... values)
{
    RakNet::BitStream bs;
    const int unused[] = {0, (bs.Write(values), 0)...};
    (void)unused;
    rpc(number, bs);
}

void remote_in(uint16_t id, float x, float y, float z)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint8_t)255);
    bs.Write((int32_t)7);
    for (float v : {x, y, z, 0.0f})
        bs.Write(v);
    bs.Write((uint32_t)0xFF8800FF);
    bs.Write((uint8_t)4);
    for (int i = 0; i < 11; i++)
        bs.Write((uint16_t)999);
    rpc(32, bs);
}

void vehicle_in(uint16_t id, float x, float y, float z)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((int32_t)411);
    for (float v : {x, y, z, 0.0f})
        bs.Write(v);
    bs.Write((uint8_t)1);
    bs.Write((uint8_t)1);
    bs.Write(1000.0f);
    bs.Write((uint8_t)0);
    for (int i = 0; i < 40; i++)
        bs.Write((uint8_t)0);
    rpc(164, bs);
}

void object_in(uint16_t id, int32_t model, float x, float y, float z)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write(model);
    for (float v : {x, y, z, 0.0f, 0.0f, 0.0f, 0.0f})
        bs.Write(v);
    bs.Write((uint8_t)0);
    bs.Write((uint16_t)0xFFFF);
    bs.Write((uint16_t)0xFFFF);
    bs.Write((uint8_t)0);
    rpc(44, bs);
}

// awal main()
void scenario_begin()
{
    LLVMFuzzerInitialize(nullptr, nullptr);
    LogSink = &Lines;
    SentSink = &Sent;
}
}  // namespace
