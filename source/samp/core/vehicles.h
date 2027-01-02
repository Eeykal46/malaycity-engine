// C++, source/samp/core/vehicles.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S6a kenderaan: StreamIn / StreamOut (RPC 164 / 165), RPC kenderaan dari server (159 kedudukan, 160 sudut, 91 laju,
// 147 nyawa, 70 PutPlayerInVehicle, 71 RemovePlayerFromVehicle), pemain sendiri: masuk / keluar (RPC 26 / 154 ke
// server), sync pemandu 200 + penumpang 211. S6b pemain lain dalam kenderaan: terima 200 / 211 (ped duduk + kenderaan
// ikut sync), RPC 26 / 154 dari server = animasi masuk / keluar, sync on-foot 207 = keluar (client R5 CRemotePlayer).
// Tiada kod GTA (game.h). Thread game sahaja.
#pragma once

#include <cstdint>

class RakClientInterface;
struct Packet;

namespace mcsamp
{
struct OnFoot;
constexpr int MaxVehicles = 2000;  // MAX_VEHICLES 0.3.7
constexpr uint16_t NoVehicle = 0xFFFF;

void register_vehicle_rpcs(RakClientInterface *k);
void vehicles_connected();     // InitGame: keadaan pemain sendiri bermula semula
void vehicles_disconnected();  // putus / gmx: semua kenderaan dibuang
// Pemain sendiri setiap frame (Active): notis masuk / keluar; true = duduk dalam kenderaan (sync 200 / 211 dihantar di
// sini, on-foot 207 berhenti).
bool vehicles_local_process(uint32_t now);
void vehicles_local_last_sync(uint32_t now);  // mati sebagai pemandu: satu sync 200 terakhir sebelum RPC 53 (PC)
bool vehicles_local_app_left(uint32_t now);   // app ditinggalkan: sync 200 terakhir tanpa laju. false = bukan dalam kenderaan
bool vehicles_local_driver();
bool vehicles_local_driveby();  // S8d: drive-by penumpang pemain sendiri (aim 203 setiap 100 ms)  // pemain sendiri pemandu kenderaan server (untuk kadar aim 203)
uint32_t vehicles_local_send_rate();  // ms antara dua sync pemandu 200
bool vehicle_streamed(uint16_t id);
int vehicles_count(int &models);  // yang ada dalam dunia sekarang, dan berapa jenis modelnya
// RPC yang server ulang tanpa henti pada satu kenderaan (sudut, kerosakan, nyawa): 20 baris log pertama, kemudian setiap 50
bool vehicle_log_ok(uint16_t id);
// Kedudukan dalam paket 200 / 209 / 210 yang dihantar sebelum penghantarnya sendiri terima SetVehiclePos (159): paket tu
// diabaikan, kalau tidak kenderaan ditarik balik ke tempat lama sampai paket pertama dari tempat baru
bool vehicle_sync_outdated(uint16_t id, float x, float y, float z);

// ---- S7a (vehicle_state.cpp)
bool vehicle_created(uint16_t id);      // kenderaan GTA wujud (dalam strim + dicipta; keretapi + gerabak S8e)
uint16_t vehicles_local_driven();       // kenderaan server yang pemain sendiri pandu, NoVehicle kalau tiada
void vehicle_remove_wreck(uint16_t id);  // bangkai dibuang 15 s selepas musnah (R5: slot dipadam, macam StreamOut)

// ---- S7b (vehicle_sync.cpp)
int32_t vehicle_model(uint16_t id);  // model StreamIn (0 = tiada)
void vehicle_stream_position(uint16_t id, float pos[3]);  // S19b /dl: kedudukan dalam StreamIn (gerabak: lokomotif)
uint8_t vehicles_local_passenger_seat(uint16_t vehicle);   // kerusi pemain sendiri bila penumpang kenderaan ni, 0 = bukan
uint8_t vehicles_remote_passenger_seat(uint16_t vehicle);  // kerusi paling kecil penumpang pemain lain (sync 211), 0 = tiada
bool vehicles_remote_drives(uint16_t player_id, uint16_t vehicle);  // sync terakhir pemain tu: pemandu kenderaan ni
uint16_t vehicles_remote_trailer(uint16_t player_id, uint16_t &cab);  // treler dalam sync 200 terakhir (0 = tiada)

// ---- S6b pemain lain
bool vehicles_packet(Packet *p);  // 200 + 211 dari server; true = paket diurus di sini
// Sync on-foot 207 pemain lain sampai (remote_players.cpp): ped dalam kenderaan dikeluarkan (R5
// StoreOnFootFullSyncData) kecuali sedang masuk / keluar (aksi khas 3 / 4) atau animasi keluar RPC 154 masih jalan.
void vehicles_remote_onfoot(uint16_t id, const OnFoot &d);
bool vehicles_remote_in_vehicle(uint16_t id);  // sync terakhir pemain ni: pemandu / penumpang (bukan atas kaki)
// Setiap frame: dia sudah duduk di telefonnya, dan tiada paket lagi sejak itu (app di latar). Kerusinya dipakai bila masa animasi
// masuk habis, macam kalau paket seterusnya sampai; tanpa ni dia terus berjalan ke kereta
void vehicles_remote_seat_due(uint16_t id);
void vehicles_remote_reset(uint16_t id);       // StreamOut / keluar server / putus
void vehicles_remote_died(uint16_t id);        // RPC 166: dia tak memandu atau menumpang apa-apa lagi

// ---- S8e keretapi
// Pemain sendiri mula naik: RPC 26 ke server; bahagian keretapi = kamera belakang keretapi (client R5
// CLocalPlayer::EnterVehicle). Dipanggil bila task naik bermula, dan G / butang penumpang bila gerabak 570 diduduki terus.
void vehicles_local_enter_notify(uint16_t id, bool passenger);
// Bahagian keretapi dalam strim: lokomotif 537 / 538, gerabak 569 / 570 (id lokomotif + 1..3, dicipta client macam
// SA-MP 0.3.7), trem 449
bool vehicle_train_part(uint16_t id);
}  // namespace mcsamp
