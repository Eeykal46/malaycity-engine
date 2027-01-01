// C++, tools/gta_harness/line.h, Linux x86_64. Talian antara dua telefon ujian (two_phones.cpp): RakClient palsu setiap telefon,
// ingatan kongsi, dan server tiruan yang menukar paket client jadi paket server macam open.mp (Shared/NetCode). Tiada kod GTA.
#pragma once
#include <atomic>
#include <cstdint>
#include <vector>

namespace line
{
struct Letter
{
    double sent, arrives;
    uint16_t number;
    bool rpc;
    int size;
    uint8_t data[720];
};
constexpr int Letters = 1 << 14;
struct Box
{
    std::atomic<uint32_t> written;
    Letter letters[Letters];
};
struct Shared
{
    std::atomic<double> clock[2];  // ms yang telefon tu sudah habis simulasi
    std::atomic<int> gone[2];
    Box box[2];  // dihantar oleh telefon ni
};
struct Net  // satu arah, client ke client
{
    const char *name;
    float lag;               // ms, paling cepat
    float noise;             // ms, purata lambat tambahan
    int stall_every, stall;  // ms: talian tersekat setiap berapa lama, dan selama mana (semua sampai serentak lepas tu)
    float loss;              // bahagian paket sync yang hilang (0..1)
    int players;             // pemain lain dalam strim: SA-MP hantar lebih jarang bila ramai (ms tambahan)
};
extern Shared *shared;
extern int Me;        // telefon ni: 0 atau 1 = id pemain
extern Net net;
extern double Now;    // ms sejak babak bermula, telefon ni
extern int Sent[256];  // paket yang telefon ni hantar, ikut nombor
extern bool WalkKey;   // telefon lain bertukar jadi pemain PC yang menahan kekunci jalan: kayu penuh + KEY_WALK
extern bool HipFire;   // telefon lain bertukar jadi pemain PC yang menembak tanpa butang bidik: 207 tanpa KEY_AIM, 203 kamera biasa
extern uint32_t PcAnimation;  // bukan 0: telefon ni menyebut animasinya dalam 207 macam SA-MP PC (animasi terakhir yang dimulakan)
extern bool CjWalk;    // UsePlayerPedAnims: semua orang berjalan macam CJ, senjata dipegang ikut jenisnya
extern int Unknown;    // RPC telefon lain yang server tiruan tak kenal
struct Damage          // RPC 115 yang telefon ni hantar
{
    int count = 0;
    float total = 0.0f;
};
extern Damage Given, Taken;

void start(int me, const char *name, bool lag_compensation);  // InitGame, pemain lain masuk server
void deliver();                                               // semua yang sudah sampai diberi kepada teras

struct Bytes  // data RPC: nombor disusun terus
{
    std::vector<uint8_t> data;
    template <typename T> Bytes &operator<<(T v)
    {
        const uint8_t *p = (const uint8_t *)&v;
        data.insert(data.end(), p, p + sizeof(v));
        return *this;
    }
    Bytes &text(const char *t);  // u8 panjang + teks
};
void server(int number, const Bytes &b);  // server -> telefon ni sahaja
void spawn_me(float x, float y, float z, float angle);
void stream_player(int id, float x, float y, float z, float angle);
void stream_vehicle(uint16_t id, int32_t model, float x, float y, float z, float angle);
void apply_animation(int id, const char *lib, const char *name, float delta, bool loop, bool lock_x, bool lock_y, bool freeze, int32_t time);
}  // namespace line
