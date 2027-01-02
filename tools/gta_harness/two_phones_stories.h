// C++, tools/gta_harness/two_phones_stories.h, Linux x86_64. Babak two_phones.cpp: apa yang Ali (dan Bob) buat. Setiap skrip dipanggil
// sebelum setiap frame di kedua-dua telefon; ia menekan butang GTA (Hand), memandu kenderaan ikut laluan (guide) atau jadi server.
#pragma once

#include "tools/gta_harness/two_phones_more.h"

static std::vector<Story> stories()
{
    const float ground = FloorTop + 1.0f;
    const uint16_t car = 1, other_car = 2;
    // Ali di sebelah kereta, Bob di tepi jalan
    const auto beside_car = [=](const CVector &bob) {
        meet(CVector(1104.0f, 1013.0f, ground), bob);
        line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
    };
    const auto train = [=](float angle) {  // sudut StreamIn = arah atas landasan
        if (at(0))
        {
            meet(CVector(1104.0f, 1013.0f, ground), CVector(1094.0f, 1033.0f, ground));
            line::stream_vehicle(car, MODEL_STREAK, 1100.0f, 1016.0f, FloorTop + 1.0f, angle);
        }
        if (line::Me != Ali)
            return;
        if (at(1500))
            line::server(70, line::Bytes() << car << (uint8_t)0);  // PutPlayerInVehicle
        const CTrain *t = (CTrain *)FindPlayerPed(-1)->m_pMyVehicle;
        Hand.gas = between_ms(4000, 20000) ? 255 : 0;
        Hand.brake = between_ms(23000, 38000) && t && std::fabs(t->LinearSpeed) > 0.001f ? 255 : 0;
    };
    const auto burn = [=](int model) {
        if (at(0))
        {
            meet(CVector(1138.0f, 1013.0f, ground), CVector(1134.0f, 1020.0f, ground));
            line::stream_vehicle(car, model, 1142.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
        }
        if (line::Me != Ali)
            return;
        if (at(1500))
            line::server(70, line::Bytes() << car << (uint8_t)0);  // PutPlayerInVehicle
        Hand.brake_button = between_ms(4000, 10000);
        if (between_ms(5500, 7000))
            Hand.lr = -110;
        else if (between_ms(7500, 9000))
            Hand.lr = 110;
        if (between_ms(13000, 16000))  // kedua-dua pedal
            Hand.gas = Hand.brake = 255;
        if (between_ms(18000, 20000))
            Hand.gas = 255;
        if (line::Now > 20000)
            Hand.brake_button = true;  // brek tangan sambil bergerak, kemudian berhenti
        if (line::Now > 23000)
            Hand.brake_button = false;
    };
    std::vector<Story> all = {
        {"on foot", 20.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1013.0f, ground));
             if (line::Me != Ali)
                 return;
             if (between_ms(1000, 4000))
                 walk(0.0f, 0.45f);  // berjalan
             else if (between_ms(4000, 7000))
                 walk(1.57f);  // berlari ke barat
             else if (between_ms(7500, 11500))
                 walk(std::fmod(line::Now, 1600.0) < 800.0 ? -0.8f : -2.4f);  // zigzag
             else if (between_ms(12000, 14500))
                 walk(0.5f), Hand.sprint = std::fmod(line::Now, 300.0) < 150.0;  // pecut
             else if (between_ms(15000, 18000))
                 walk((float)(line::Now - 15000.0) / 600.0f);  // bulatan
         }},
        // kayu bedik ditolak sikit, separuh, hampir penuh, penuh, butang lari ditahan, butang lari diketuk laju; berhenti selepas setiap satu
        {"walks slowly, then faster and faster", 34.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1053.0f, ground));
             if (line::Me != Ali)
                 return;
             const double t = line::Now;
             if (t < 1000 || t > 30000)
                 return;
             const float push = t < 4000 ? 0.3f : t < 7000 ? 0.6f : t < 10000 ? 0.72f : t < 13000 ? 0.85f : t < 16000 ? 1.0f : t < 17500 ? 0.0f : t < 21000 ? 1.0f : t < 23500 ? 0.0f : t < 28000 ? 1.0f : 0.0f;
             if (push > 0.0f)
                 walk(t < 16000 ? 0.0f : 3.1416f, push);
             Hand.sprint = between_ms(18000, 21000) || (between_ms(24000, 28000) && std::fmod(t, 160.0) < 80.0);
         }},
        {"walks crouched", 26.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(300))
                 line::server(22, line::Bytes() << (uint32_t)24 << (uint32_t)100);
             Hand.crouch = at(2000) || at(18000);
             if (between_ms(4000, 7000))
                 walk(0.0f, 0.5f);
             else if (between_ms(8000, 11000))
                 walk(1.57f);
             else if (between_ms(12000, 14000))
                 walk(3.1f, 0.5f);
             else if (between_ms(20000, 23000))
                 walk(0.5f);
         }},
        {"carries guns like CJ", 40.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             const uint32_t guns[] = {30, 25, 35, 38, 5, 9, 24};
             const int k = (int)((line::Now - 2000.0) / 5000.0);
             if (line::Now < 2000.0 || k > 6)
                 return;
             if (at(2000.0 + 5000.0 * k))
                 line::server(22, line::Bytes() << guns[k] << (uint32_t)100);
             if (between_ms(3500.0 + 5000.0 * k, 5500.0 + 5000.0 * k))
                 walk(k & 1 ? 1.57f : -1.57f, k & 1 ? 0.45f : 1.0f);
         }, {}, 400.0f},
        {"jumps", 12.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1013.0f, ground));
             if (line::Me != Ali)
                 return;
             if (between_ms(1000, 9000))
                 walk(line::Now < 5000 ? 0.0f : 1.57f);
             Hand.jump = at(3000) || at(5500) || at(7500) || at(10000);
         }},
        {"drives a car", 36.0f, [=] {
             if (at(0))
                 beside_car(CVector(1124.0f, 1033.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 Hand.enter = true;
             const double t = line::Now - 6000.0;
             if (t < 0)
                 return;
             if (t < 4000)
                 Hand.gas = 255;
             else if (t < 7000)
                 Hand.gas = 180, Hand.lr = -90;
             else if (t < 9000)
                 Hand.gas = 255, Hand.horn = t < 8000;
             else if (t < 11000)
                 Hand.gas = 180, Hand.lr = 100;
             else if (t < 14000)
                 stop_car();
             else if (t < 16500)
                 Hand.brake = 255, Hand.lr = 60;  // undur
             else if (t < 18500)
                 Hand.gas = 255;
             else if (t < 19500)
                 Hand.hand = 255, Hand.lr = -128;
             else
                 stop_car();
             if (at(28500))
                 Hand.enter = true;
             if (between_ms(31500, 33000))
                 walk(0.0f);
         }},
        {"drives, Bob is the passenger", 26.0f, [=] {
             if (at(0))
                 beside_car(CVector(1112.0f, 1013.0f, ground));
             if (line::Me == Ali && at(1500))
                 Hand.enter = true;
             if (line::Me == Bob && at(5500))
                 game::local_enter_as_passenger(car);  // butang G
             if (line::Me == Ali && line::Now > 10000)
             {
                 const double t = line::Now - 10000.0;
                 Hand.gas = t < 5000 ? 255 : t < 8000 ? 150 : 0;
                 Hand.lr = t > 3000 && t < 5000 ? -90 : t > 5000 && t < 8000 ? 90 : 0;
                 if (t > 8000)
                     stop_car();
             }
             if (line::Me == Bob && at(22000))
                 Hand.enter = true;
         }},
        {"jumps out of the moving car", 20.0f, [=] {
             if (at(0))
                 beside_car(CVector(1124.0f, 1033.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(1500) || at(12000))
                 Hand.enter = true;
             if (between_ms(7000, 12000))
                 Hand.gas = 255;
         }, {}, 0.0f, {0.5f, 3.2f}},  // berguling: ped orang lain ikut fizik sendiri sampai berhenti
        {"pushes an empty car", 22.0f, [=] {
             if (at(0))
             {
                 beside_car(CVector(1124.0f, 1053.0f, ground));
                 line::stream_vehicle(other_car, MODEL_INFERNUS, 1108.5f, 1036.0f, FloorTop + 1.0f, 30.0f);
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 Hand.enter = true;
             if (between_ms(7000, 11000))
                 Hand.gas = 100;
             if (line::Now > 11000)
                 stop_car();
         }},
        {"leaves the car to Bob", 34.0f, [=] {
             if (at(0))
                 beside_car(CVector(1112.0f, 1019.0f, ground));
             if (line::Me == Ali)
             {
                 if (at(1500) || at(9500))
                     Hand.enter = true;
                 if (between_ms(7000, 7600))
                     Hand.gas = 255;
                 if (between_ms(7600, 9500))
                     stop_car();
                 if (between_ms(12500, 14500))
                     walk(1.57f);
             }
             else
             {
                 if (between_ms(13000, 16000) && !FindPlayerPed(-1)->m_nPedFlags.bInVehicle)
                     walk_to(game::vehicle_of(car)->GetPosition());
                 if (at(16000))
                     Hand.enter = true;
                 if (between_ms(22000, 26000))
                     Hand.gas = 255, Hand.lr = line::Now > 24000 ? 80 : 0;
                 if (line::Now > 26000)
                     stop_car();
             }
         }},
        {"has the car taken by Bob", 26.0f, [=] {
             if (at(0))
                 beside_car(CVector(1103.0f, 1022.0f, ground));
             if (line::Me == Ali && at(1500))
                 Hand.enter = true;
             if (line::Me == Bob)
             {
                 if (between_ms(7000, 8500))
                     walk_to(game::vehicle_of(car)->GetPosition() + CVector(-2.5f, 0.0f, 0.0f));
                 if (at(9000))
                     Hand.enter = true;  // rampas
                 if (between_ms(17000, 19500))
                     Hand.gas = 255;
                 if (line::Now > 19500)
                     stop_car();
             }
         }, {}, 400.0f},  // Bob nampak dulu apa yang dia buat, Ali sekejap lagi
        {"drives into Bob's car", 30.0f, [=] {
             if (at(0))
             {
                 beside_car(CVector(1104.0f, 1063.0f, ground));
                 line::stream_vehicle(other_car, MODEL_INFERNUS, 1108.0f, 1066.0f, FloorTop + 1.0f, 180.0f);
             }
             if (at(1500))
                 Hand.enter = true;
             if (line::Me == Ali)
             {
                 if (between_ms(7000, 11000))
                     Hand.gas = 255;
                 if (line::Now > 11000)
                     stop_car();
             }
             else if (line::Now > 14000)
                 stop_car();
         }},
        {"aims and shoots", 24.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)31 << (uint32_t)500);  // GivePlayerWeapon M4
             Hand.aim = between_ms(2000, 9000) || between_ms(11000, 14000) || between_ms(16000, 20000);
             Hand.fire = between_ms(4000, 5000) || between_ms(7000, 8000) || between_ms(12000, 13000) || between_ms(17000, 19000);
             if (between_ms(5000, 7500))
                 Finger = CVector2D(12.0f, 0.0f);  // pusing kamera
             if (between_ms(12000, 13500))
                 walk(FindPlayerPed(-1)->m_fCurrentHeading + 1.57f, 0.8f);  // bidik sambil bergerak ke sisi
             Hand.crouch = at(15500) || at(20500);
             if (between_ms(9500, 10800))
                 walk(0.0f);
         }},
        {"shoots Bob", 16.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1108.0f, 1028.0f, ground));
             if (at(400) && line::Me == Bob)
                 line::server(66, line::Bytes() << 60.0f);  // SetPlayerArmour
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)31 << (uint32_t)500);
             Hand.aim = between_ms(1500, 11000);
             if (Hand.aim)
                 aim_at(CVector(1108.0f, 1028.0f, ground + 0.2f));
             Hand.fire = between_ms(4000, 4600) || between_ms(7000, 7800);
         }},
        {"fights Bob", 14.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1013.9f, ground));
             if (line::Me == Ali)
                 Hand.fire = between_ms(2000, 2100) || between_ms(2600, 2700) || between_ms(3200, 3300) || between_ms(6000, 6100) || between_ms(6600, 6700);
         }},
        {"rolls and crawls while he aims crouched", 24.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(300))
                 line::server(22, line::Bytes() << (uint32_t)31 << (uint32_t)500);
             Hand.crouch = at(1500);
             Hand.aim = between_ms(2500, 18000);
             if (between_ms(5000, 7000))
                 walk(FindPlayerPed(-1)->m_fCurrentHeading + 1.57f);  // kiri
             else if (between_ms(8000, 10000))
                 walk(FindPlayerPed(-1)->m_fCurrentHeading - 1.57f);  // kanan
             else if (between_ms(11000, 13000))
                 walk(FindPlayerPed(-1)->m_fCurrentHeading);
             else if (between_ms(14000, 16000))
                 walk(FindPlayerPed(-1)->m_fCurrentHeading + 3.14f);
         }},
        {"stands in tear gas", 24.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1116.0f, 1013.0f, ground));
             if (line::Me == Bob && at(500))
                 line::server(22, line::Bytes() << (uint32_t)17 << (uint32_t)5);
             if (line::Me == Ali && at(600))
                 line::server(14, line::Bytes() << 1000.0f);
             if (line::Me == Bob)
             {
                 if (between_ms(900, 1200))
                     walk(1.57f, 0.3f);
                 Hand.fire = between_ms(2500, 2900);
             }
             if (line::Me == Ali && between_ms(12000, 14000))
                 walk(1.57f);  // dia cuba lari keluar dari asap
         }, {}, 400.0f},
        {"is sprayed by Bob", 24.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1106.5f, 1013.0f, ground));
             if (line::Me == Ali && at(600))
                 line::server(14, line::Bytes() << 1000.0f);
             if (line::Me != Bob)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)42 << (uint32_t)3000);  // pemadam api
             if (at(12000))
                 line::server(22, line::Bytes() << (uint32_t)41 << (uint32_t)3000);  // tin cat
             if (between_ms(900, 1200))
                 walk(1.57f, 0.3f);
             Hand.fire = between_ms(3000, 6000) || between_ms(14000, 17000);
         }, {}, 400.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 7.0f}},
        {"is thrown by an explosion", 20.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
             if (line::Me == Ali && at(600))
                 line::server(14, line::Bytes() << 1000.0f);
             if (at(3000))
                 line::server(79, line::Bytes() << 1106.0f << 1013.0f << ground << (uint32_t)0 << 5.0f);  // CreateExplosion
             if (at(10000))
                 line::server(79, line::Bytes() << 1104.0f << 1016.0f << ground << (uint32_t)6 << 5.0f);
         }, {}, 400.0f, {0.5f, 2.6f}},
        {"is run over by Bob", 24.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1043.0f, ground), CVector(1096.0f, 1013.0f, ground));
                 line::stream_vehicle(car, MODEL_INFERNUS, 1104.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
             if (at(600) && line::Me == Ali)
                 line::server(14, line::Bytes() << 1000.0f);
             if (at(1000 + (line::Me == Bob ? 0.0 : (double)line::net.lag)) && line::Me == Bob)
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             if (line::Me == Bob && between_ms(3000, 6300))
                 Hand.gas = 255;
             if (line::Me == Bob && line::Now > 6300)
                 stop_car();
         }, {}, 400.0f},
        {"is shot dead by Bob", 20.0f, [=] {
             if (at(0))
                 meet(CVector(1108.0f, 1028.0f, ground), CVector(1104.0f, 1013.0f, ground));
             if (line::Me != Bob)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)31 << (uint32_t)500);
             Hand.aim = between_ms(1500, 9000);
             if (Hand.aim)
                 aim_at(CVector(1108.0f, 1028.0f, ground + 0.2f));
             Hand.fire = between_ms(4000, 7000);
         }, {}, 400.0f},
        {"kicks while he runs, and kicks Bob on the ground", 20.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1023.0f, ground));
             if (line::Me == Bob && at(600))
                 line::server(14, line::Bytes() << 1000.0f);
             if (line::Me != Ali)
                 return;
             if (between_ms(1000, 2400))
                 walk(0.0f), Hand.sprint = std::fmod(line::Now, 300.0) < 150.0;
             Hand.fire = between_ms(2000, 2100) || between_ms(4500, 4600) || between_ms(5500, 5600) || between_ms(6500, 6600) || between_ms(7500, 7600);
         }, {}, 400.0f},
        {"puts on the goggles and takes a photo", 26.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1108.0f, 1028.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)44 << (uint32_t)1);
             if (at(12000))
                 line::server(22, line::Bytes() << (uint32_t)43 << (uint32_t)20);
             Hand.fire = between_ms(2500, 2600) || between_ms(7000, 7100) || between_ms(16000, 16100);
             if (between_ms(4500, 6000) || between_ms(20000, 22000))
                 walk(0.5f);
             Hand.aim = between_ms(14000, 18000);
         }, {}, 400.0f},
        {"lays a satchel and blows it up", 24.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)39 << (uint32_t)3);
             Hand.fire = between_ms(2500, 2800) || between_ms(9000, 9200);
             if (between_ms(4500, 7500))
                 walk(3.1f);
         }, {}, 400.0f},
        {"stabs Bob", 20.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1013.9f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)4 << (uint32_t)1);
             Hand.aim = between_ms(2000, 6000);
             Hand.fire = between_ms(3000, 3100);
         }, {}, 400.0f},
        {"stands in the fire of a molotov", 22.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1116.0f, 1013.0f, ground));
             if (line::Me == Bob && at(500))
                 line::server(22, line::Bytes() << (uint32_t)18 << (uint32_t)5);  // koktel molotov
             if (line::Me == Ali && at(600))
                 line::server(14, line::Bytes() << 1000.0f);  // dia mesti hidup sampai habis
             if (line::Me == Bob)
             {
                 if (between_ms(900, 1200))
                     walk(1.57f, 0.3f);  // muka ke arah Ali
                 Hand.fire = between_ms(2500, 2900);
             }
         }, {}, 400.0f},
        {"throws grenades", 20.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1116.0f, 1013.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)16 << (uint32_t)10);
             if (between_ms(1000, 1500))
                 walk(0.6f);  // muka ke barat laut
             Hand.fire = between_ms(3000, 3300) || between_ms(7000, 7450) || between_ms(11000, 11900);  // lama tekan = kuat baling
             if (between_ms(9500, 10000))
                 walk(-1.0f);
         }},
        {"fires rockets", 18.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1116.0f, 1013.0f, ground));
             if (at(0))
                 make_wall(1104.0f, 1070.0f, FloorTop);
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)35 << (uint32_t)10);
             Hand.aim = between_ms(1500, 12000);
             if (Hand.aim)
                 aim_at(CVector(line::Now < 6500 ? 1104.0f : 1108.0f, 1069.0f, ground + 0.6f));
             Hand.fire = between_ms(4000, 4100) || between_ms(9000, 9100);
         }},
        {"uses the heavy guns", 26.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1108.0f, 1028.0f, ground));
             if (at(300) && line::Me == Bob)
                 line::server(14, line::Bytes() << 1000.0f);  // SetPlayerHealth: semua kena Bob
             if (line::Me != Ali)
                 return;
             const uint32_t guns[] = {33, 34, 38, 24};
             for (int i = 0; i < 4; ++i)
             {
                 const double t = 6000.0 * i;
                 if (at(t + 500))
                     line::server(22, line::Bytes() << guns[i] << (uint32_t)100);
                 if (at(t + 5800))
                     line::server(21, line::Bytes());
                 if (between_ms(t + 1500, t + 5200))
                 {
                     Hand.aim = true;
                     aim_at(CVector(1108.0f, 1028.0f, ground + 0.2f));
                 }
                 Hand.fire = Hand.fire || between_ms(t + 3500, t + 3600) || between_ms(t + 4500, t + 4700);
             }
         }},
        {"sprays fire", 24.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)37 << (uint32_t)3000);  // penyembur api
             if (at(16000))
                 line::server(22, line::Bytes() << (uint32_t)41 << (uint32_t)3000);  // tin cat
             if (between_ms(1000, 1700))
                 walk(1.5f);  // muka ke barat, kamera kekal memandang ke utara
             Hand.fire = between_ms(3000, 5000) || between_ms(9000, 11000) || between_ms(18000, 20000);
             if (between_ms(6500, 7200))
                 walk(3.0f);
             if (between_ms(12000, 12700))
                 walk(-1.2f);
             Hand.aim = between_ms(13000, 15500);  // membidik: arah kamera
             if (Hand.aim)
                 aim_at(CVector(1110.0f, 1033.0f, ground));
             Hand.fire = Hand.fire || between_ms(14000, 15000);
         }, {}, 0.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 7.0f}},
        {"locks on Bob and shoots", 16.0f, [=] {
             FreeAim = false;  // tetapan lalai telefon: butang serang mengunci sasaran sendiri
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1106.0f, 1025.0f, ground));
             if (at(300) && line::Me == Bob)
                 line::server(14, line::Bytes() << 1000.0f);
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)31 << (uint32_t)500);
             Hand.fire = between_ms(3000, 3800) || between_ms(6000, 6100) || between_ms(9000, 10000);
         }, {}, 400.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 7.0f}},  // selepas jari diangkat tangan Ali turun bila animasi habis, tangan dia di skrin Bob terus
        {"shoots like a PC player who does not aim", 16.0f, [=] {
             line::HipFire = line::Me == Bob;
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1116.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)29 << (uint32_t)500);
             Hand.aim = between_ms(3000, 3100) || between_ms(4000, 5000) || between_ms(8000, 9000);  // permainan telefon perlu bidik; Bob tak nampak kekuncinya
             Hand.fire = between_ms(4000, 5000) || between_ms(8000, 9000);
         }, {}, 400.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 7.0f}},  // muncung lurus ke depan badan, bukan ke tanda sasaran
        {"walks like a PC player who holds the walk key", 14.0f, [=] {
             line::WalkKey = line::Me == Bob;
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1116.0f, 1023.0f, ground));
             if (line::Me == Ali && (between_ms(2000, 6000) || between_ms(8000, 11000)))
                 walk(line::Now < 7000.0 ? 0.0f : 1.57f, 0.46f);
         }},
        {"flies with the jetpack", 24.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(1000))
                 line::server(88, line::Bytes() << (uint8_t)2);  // SetPlayerSpecialAction jetpack
             Hand.gas = between_ms(3000, 6000) || between_ms(8000, 9500) ? 255 : 0;  // naik
             Hand.brake = between_ms(12000, 17000) ? 255 : 0;                       // turun
             if (between_ms(4000, 7500))
                 Hand.ud = -110;  // ke hadapan
             else if (between_ms(7500, 10000))
                 Hand.ud = -110, Hand.lr = 60;  // sambil membelok
             else if (between_ms(10000, 12000))
                 Hand.lr = -120;  // ke sisi
         }, {}, 0.0f, {0.6f, 2.0f}},
        // berjalan dan berlari di tanah dengan jetpack, naik, terapung di tempat, menembak dari udara, mendarat
        {"walks, hovers and shoots with the jetpack", 32.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)28 << (uint32_t)500);  // Uzi
             if (at(1000))
                 line::server(88, line::Bytes() << (uint8_t)2);
             if (between_ms(3000, 5500))
                 walk(0.0f, 0.4f);
             else if (between_ms(5500, 8000))
                 walk(1.57f);
             Hand.gas = between_ms(9000, 10500) ? 255 : 0;
             Hand.hover = between_ms(10500, 20000);
             Hand.aim = between_ms(13000, 19000);
             Hand.fire = between_ms(14000, 18000);
             if (between_ms(15500, 17000))
                 Finger = CVector2D(12.0f, 0.0f);
             Hand.brake = between_ms(21000, 26000) ? 255 : 0;
         }, {}, 0.0f, {0.6f, 2.0f}},
        {"hands up after the jetpack", 26.0f, [=] {  // urutan /s5b: jetpack dibuang di udara, 4 saat kemudian angkat tangan, telefon
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
             const double later = line::Me == Ali ? 7000.0 : 7000.0 + line::net.lag;
             if (at(later))
                 line::server(87, line::Bytes() << (uint16_t)Ali);  // ClearAnimations
             if (line::Me != Ali)
                 return;
             if (at(1000))
                 line::server(88, line::Bytes() << (uint8_t)2);
             Hand.gas = between_ms(3000, 5500) ? 255 : 0;
             if (between_ms(4000, 6000))
                 Hand.ud = -110;
             if (at(7000) || at(20000))
                 line::server(88, line::Bytes() << (uint8_t)0);
             if (at(13000))
                 line::server(88, line::Bytes() << (uint8_t)10);
             if (at(21000))
                 line::server(88, line::Bytes() << (uint8_t)11);
         }, {}, 0.0f, {0.6f, 2.0f}},
        {"hands up beside a car while somebody runs into him", 22.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1023.0f, ground));
                 line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1013.0f, FloorTop + 1.0f, 0.0f);
             }
             if (line::Me == Ali)
             {
                 for (const auto &order : {std::make_pair(1500.0, 10), std::make_pair(11000.0, 0), std::make_pair(12000.0, 11), std::make_pair(20000.0, 13)})
                     if (at(order.first))
                     {
                         line::server(88, line::Bytes() << (uint8_t)order.second);
                         note(order.second == 10 ? "hands up" : order.second == 11 ? "phone" : "nothing");
                     }
                 return;
             }
             // Bob berlari ke arahnya, undur, berlari lagi
             for (const double t : {3000.0, 7000.0, 14000.0})
             {
                 if (between_ms(t, t + 2200.0))
                     walk_to(CVector(1104.0f, 1012.0f, ground));
                 else if (between_ms(t + 2200.0, t + 3800.0))
                     walk_to(CVector(1104.0f, 1023.0f, ground));
             }
         }, {}, 0.0f, {1.5f, 3.5f}},
        {"ends up on the roof of his car", 20.0f, [=] {  // pintu dihalang semasa turun, atau dia terus naik ke bumbung
             if (at(0))
                 beside_car(CVector(1114.0f, 1013.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(1500) || at(7000))
                 Hand.enter = true;
             if (at(9500))
                 line::server(12, line::Bytes() << 1107.8f << 1016.2f << FloorTop + 2.5f);  // SetPlayerPos
         }, {{9500, 9900}}},
        {"rides a bicycle", 24.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                 line::stream_vehicle(car, MODEL_BMX, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);  // PutPlayerInVehicle
             const double t = line::Now - 4000.0;
             if (t > 0 && t < 8000)
                 Hand.gas = 255, Hand.sprint = std::fmod(t, 300.0) < 150.0, Hand.lr = t > 3000 && t < 5000 ? 70 : t > 5500 && t < 7000 ? -70 : 0;
             else if (t > 8000)
                 stop_car();
         }},
        {"has his car changed by the server", 30.0f, [=] {
             if (at(0))
                 beside_car(CVector(1098.0f, 1010.0f, ground));
             if (line::Me == Ali && at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);  // PutPlayerInVehicle
             if (line::Me == Ali && at(4000))
                 line::server(91, line::Bytes() << (uint8_t)0 << 0.0f << 0.35f << 0.15f);  // SetVehicleVelocity: pemandu sahaja
             if (at(7000))
                 line::server(147, line::Bytes() << car << 640.0f);  // SetVehicleHealth
             if (line::Me == Ali && between_ms(6500, 9000))
                 Hand.brake = FindPlayerPed(-1)->m_pMyVehicle && FindPlayerPed(-1)->m_pMyVehicle->m_vecMoveSpeed.Magnitude() > 0.04f ? 160 : 0;
             if (line::Me == Ali && at(9000))
                 line::server(71, line::Bytes());  // RemovePlayerFromVehicle, kereta masih bergerak perlahan
             if (line::Me == Bob && at(13000))
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             if (line::Me == Ali && at(13500))
                 line::server(70, line::Bytes() << car << (uint8_t)1);  // penumpang
             if (line::Me == Bob && between_ms(15000, 17000))
                 Hand.gas = 120;
             if (line::Me == Bob && between_ms(17000, 20000))
                 stop_car();
             if (at(21000))  // SetVehicleToRespawn: kenderaan dibuang dan dicipta semula di tempat asal, orang keluar
             {
                 line::server(165, line::Bytes() << car);
                 line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
         }, {{8990.0, 9300.0}, {20900.0, 21700.0}}, 300.0f},
        {"watches Bob drive", 26.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1124.0f, 1033.0f, ground), CVector(1104.0f, 1013.0f, ground));
                 line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
             if (line::Me == Ali)
             {
                 if (at(1000))
                     line::server(124, line::Bytes() << (uint32_t)1);  // TogglePlayerSpectating
                 if (at(1100))
                     line::server(126, line::Bytes() << (uint16_t)Bob << (uint8_t)1);  // PlayerSpectatePlayer
                 return;
             }
             if (at(1200))
                 line::server(163, line::Bytes() << (uint16_t)Ali);  // server tak tunjuk penonton kepada orang lain
             if (at(3000))
                 Hand.enter = true;
             const double t = line::Now - 9000.0;
             if (t > 0 && t < 9000)
                 Hand.gas = 200, Hand.lr = t > 3000 && t < 5000 ? 50 : 0;
             else if (t > 9000)
                 stop_car();
         }, {{1000.0, 1500.0}}},
        {"drives a train", 40.0f, [=] { train(0.0f); }},
        {"drives a train the other way", 40.0f, [=] { train(270.0f); }},
        {"does special actions", 44.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             const uint8_t actions[] = {5, 0, 10, 0, 11, 13, 20, 0, 21, 0, 24, 0, 25, 0, 68, 0, 2, 0};  // SetPlayerSpecialAction
             for (size_t i = 0; i < sizeof(actions); ++i)
                 if (at(1000.0 + 2000.0 * i))
                     line::server(88, line::Bytes() << actions[i]);
             if (at(38000))  // ApplyAnimation berulang, kemudian ClearAnimations
             {
                 line::apply_animation(Ali, "PED", "WALK_civi", 4.0f, true, false, false, false, 0);
             }
             if (at(41000))
                 line::server(87, line::Bytes() << (uint16_t)Ali);
         }},
        {"is shot and falls while he dances", 20.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1027.0f, ground));
             if (line::Me == Ali)
             {
                 if (at(1000))
                     line::apply_animation(Ali, "DANCING", "dnce_M_a", 4.0f, true, false, false, false, 0);
                 if (at(9000))
                     line::server(12, line::Bytes() << 1104.0f << 1016.0f << ground + 7.0f);
                 if (at(14000))
                     line::server(87, line::Bytes() << (uint16_t)Ali);  // ClearAnimations
                 return;
             }
             if (at(600))
                 line::server(22, line::Bytes() << (uint32_t)25 << (uint32_t)100);
             Hand.aim = between_ms(2000, 7000);
             if (Hand.aim)
                 aim_at(CVector(1104.0f, 1013.0f, ground + 0.2f));
             Hand.fire = between_ms(4000, 4100) || between_ms(6000, 6100);
         }, {{8990.0, 9400.0}}, 400.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 5.0f}},
        {"dances in the water", 18.0f, [=] {
             if (at(0))
                 meet(CVector(1500.0f, 1300.0f, 18.5f), CVector(1510.0f, 1300.0f, 18.5f));
             if (line::Me != Ali)
                 return;
             if (at(4000))
                 line::apply_animation(Ali, "DANCING", "dnce_M_a", 4.0f, true, false, false, false, 0);
             if (at(12000))
                 line::server(87, line::Bytes() << (uint16_t)Ali);
         }},
        {"changes weapons", 20.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             const uint32_t guns[] = {22, 25, 29, 31, 34, 4, 16, 41};
             for (int i = 0; i < 8; ++i)
                 if (at(1000.0 + 700.0 * i))
                     line::server(22, line::Bytes() << guns[i] << (uint32_t)100);
             for (int i = 0; i < 8; ++i)
                 if (at(8000.0 + 900.0 * i))
                     line::server(67, line::Bytes() << guns[i]);  // SetPlayerArmedWeapon
             if (at(16500))
                 line::server(21, line::Bytes());  // ResetPlayerWeapons
         }},
        {"walks while he is on the phone", 24.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)24 << (uint32_t)100);
             if (at(1000) || at(14000))
                 line::server(88, line::Bytes() << (uint8_t)11);
             if (at(9000) || at(20000))
                 line::server(88, line::Bytes() << (uint8_t)13);
             if (between_ms(3500, 6000) || between_ms(7000, 8500))
                 walk(0.5f, 0.45f);
             if (between_ms(9300, 12000))  // meletak telefon dan terus berlari
                 walk(1.5f);
         }},
        {"loses his gun while he aims", 17.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500) || at(8000))
                 line::server(22, line::Bytes() << (uint32_t)24 << (uint32_t)100);
             Hand.aim = between_ms(1500, 4000) || between_ms(9000, 11500);
             if (Hand.aim)
                 aim_at(CVector(1114.0f, 1023.0f, ground));
             if (at(3000))
                 line::server(88, line::Bytes() << (uint8_t)20);  // minuman: tangan kosong
             if (at(4500))
                 line::server(88, line::Bytes() << (uint8_t)0);
             if (at(10500))
                 line::server(21, line::Bytes());  // ResetPlayerWeapons
             if (between_ms(5000, 7000) || between_ms(12000, 14500))  // berlari dan melompat: butang bidik mesti sudah terangkat
                 walk(0.5f);
             Hand.jump = between_ms(5800, 5830) || between_ms(13000, 13030);
         }, {}, 0.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 7.5f}},  // bidikan pendek: sebahagian besarnya kamera masih berpusing
        {"gets orders while he aims", 22.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             const double later = line::Me == Ali ? 100.0 : 100.0 + line::net.lag;  // RPC ni sampai kepada semua orang; Bob melihat Ali lewat
             if (at(16500 + later))
                 line::apply_animation(Ali, "PED", "IDLE_chat", 4.0f, true, false, false, false, 0);
             if (at(20000 + later))
                 line::server(87, line::Bytes() << (uint16_t)Ali);  // ClearAnimations
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)24 << (uint32_t)100);
             Hand.aim = between_ms(1500, 6000) || between_ms(8000, 12000) || between_ms(15000, 19000);
             if (Hand.aim)
                 aim_at(CVector(1114.0f, 1023.0f, ground));
             if (at(3000))
                 line::server(88, line::Bytes() << (uint8_t)10);  // SetPlayerSpecialAction angkat tangan
             if (at(5000) || at(12500))
                 line::server(88, line::Bytes() << (uint8_t)0);
             if (at(9500))
                 line::server(88, line::Bytes() << (uint8_t)11);  // telefon
         }, {}, 0.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 6.5f}},
        {"punches", 14.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             Hand.fire = between_ms(2000, 2100) || between_ms(2700, 2800) || between_ms(3500, 3600) || between_ms(8000, 8100);
             if (between_ms(11500, 13000))  // selepas kuda-kuda tumbuk tamat (langkah bertumbuk tiada gerak dalam ujian ni)
                 walk(0.0f);
         }},
        {"gets orders while he punches", 34.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             const double later = line::Me == Ali ? 100.0 : 100.0 + line::net.lag;  // RPC ni sampai kepada semua orang; Bob melihat Ali lewat
             if (at(21300 + later))
                 line::apply_animation(Ali, "PED", "IDLE_chat", 4.0f, true, false, false, false, 0);
             if (at(26000 + later))
                 line::server(87, line::Bytes() << (uint16_t)Ali);  // ClearAnimations
             if (line::Me != Ali)
                 return;
             for (const double t : {2000.0, 11000.0, 20000.0})
                 Hand.fire = Hand.fire || between_ms(t, t + 100) || between_ms(t + 500, t + 600) || between_ms(t + 1000, t + 1100);
             if (at(3300) || at(12300))
                 line::server(88, line::Bytes() << (uint8_t)(line::Now < 9000.0 ? 10 : 11));  // angkat tangan, telefon
             if (at(8000) || at(16000))
                 line::server(88, line::Bytes() << (uint8_t)0);
         }},
        {"rides a motorbike", 26.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                 line::stream_vehicle(car, MODEL_NRG500, 1142.0f, 1016.0f, FloorTop + 1.0f, 0.0f);  // tengah kepingan lantai: garis roda di celah dua kepingan tak cecah apa-apa
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);  // PutPlayerInVehicle
             const double t = line::Now - 4000.0;
             if (t < 0)
                 return;
             if (t < 4000)
                 Hand.gas = 255;
             else if (t < 7000)
                 Hand.gas = 180, Hand.lr = -70;
             else if (t < 9000)
                 Hand.gas = 255;
             else if (t < 13000)
                 Hand.gas = 120, Hand.lr = 80;
             else
                 stop_car();
         }},
        // motosikal atau kereta yang berhenti, butang tayar ditekan: tayar berpusing di tempat, stereng memusingkan kenderaan
        {"burns the tyre of his motorbike", 26.0f, [=] { burn(MODEL_NRG500); }},
        {"burns the tyres of his car", 26.0f, [=] { burn(MODEL_INFERNUS); }},
        {"looks around while he rides", 22.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1142.0f, 1010.0f, ground), CVector(1134.0f, 1016.0f, ground));
                 line::stream_vehicle(car, MODEL_NRG500, 1142.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
             if (line::Me == Ali && at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             if (line::Me == Bob && at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)1);
             if (between_ms(4000, 6000) || between_ms(10000, 12000))
                 Finger = CVector2D(line::Me == Ali ? 25.0f : -25.0f, 0.0f);
             if (line::Me == Ali && between_ms(8000, 14000))
                 Hand.gas = 120;
         }},
        {"falls off his motorbike", 22.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1138.0f, 1013.0f, ground), CVector(1124.0f, 1040.0f, ground));
                 make_wall(1142.0f, 1075.0f, FloorTop);
                 line::stream_vehicle(car, MODEL_NRG500, 1142.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             const CPed *me = FindPlayerPed(-1);
             if (between_ms(4000, 12000) && me->m_nPedFlags.bInVehicle)
                 Hand.gas = 255;
         }, {}, 400.0f, {1.5f, 6.0f, 1.0f, 4.0f, 20.0f, 3.0f}},
        {"flies a helicopter", 26.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                 line::stream_vehicle(car, MODEL_POLMAV, 1150.0f, 1016.0f, FloorTop + 1.5f, 0.0f);
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             guide(car, [=](float t) {  // naik, kemudian bulatan 60 m sambil naik turun, berhenti di udara
                 const float up = std::min(t * 6.0f, 60.0f), s = std::min(std::max(t - 4.0f, 0.0f), 14.0f), turn = 22.0f * s / 60.0f;
                 Way w = {CVector(1150.0f - 60.0f * (1.0f - std::cos(turn)), 1016.0f + 60.0f * std::sin(turn), FloorTop + 1.5f + up + 5.0f * std::sin(s)), turn, 0.0f, 0.0f};
                 w.pitch = t > 4.0f && t < 18.0f ? -0.2f : 0.0f;
                 return w;
             }, 3000.0);
         }, {{1000.0, 4000.0}}},
        {"flies a plane", 30.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                 line::stream_vehicle(car, MODEL_STUNT, 1150.0f, 1016.0f, FloorTop + 1.5f, 0.0f);
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             Hand.gas = 255;
             guide(car, [=](float t) {  // 70 m/s: naik, belok tajam sambil condong, pusing badan (barrel roll) setiap 2 s
                 const float v = 70.0f, r = 220.0f, straight = std::min(t, 4.0f) * v, turn = v * std::max(t - 4.0f, 0.0f) / r;
                 Way w = {CVector(1150.0f - r * (1.0f - std::cos(turn)), 1016.0f + straight + r * std::sin(turn), FloorTop + 30.0f + std::min(t, 6.0f) * 10.0f), turn, 0.0f, 0.0f};
                 w.roll = t < 4.0f ? 0.0f : t < 14.0f ? -0.8f : 6.2831853f * (t - 14.0f) / 2.0f;
                 w.pitch = t < 6.0f ? 0.14f : 0.0f;
                 return w;
             }, 3000.0);
         }, {{1000.0, 4000.0}}, 0.0f, {0.5f, 2.0f, 2.6f, 3.6f, 8.0f}},  // 250 km/j: satu frame = 1-2 m
        {"taxis a plane", 24.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                 line::stream_vehicle(car, MODEL_STUNT, 1150.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             Hand.gas = between_ms(4000, 14000) ? 255 : 0;
             Hand.brake = between_ms(14000, 17000) ? 255 : 0;  // brek di landasan: rodanya berhenti berpusing
             const float height = at(3900) ? game::vehicle_of(car)->GetPosition().z : 0.0f;
             static float Stands;
             if (height > 0.0f)
                 Stands = height;
             const float from = Stands;
             guide(car, [=](float t) {  // 12 m/s di atas tanah, kemudian perlahan dan berhenti
                 const float s = t < 10.0f ? 12.0f * t : t < 13.0f ? 120.0f + 12.0f * (t - 10.0f) - 2.0f * (t - 10.0f) * (t - 10.0f) : 138.0f;
                 return Way{CVector(1150.0f, 1016.0f + s, from), 0.0f, 0.0f, 0.0f};
             }, 4000.0);
         }, {{1000.0, 4300.0}}, 0.0f, {0.5f, 2.0f, 1.0f, 2.0f, 3.0f}},
        {"sails a boat", 26.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1213.0f, ground), CVector(1124.0f, 1233.0f, ground));
                 line::stream_vehicle(car, MODEL_PREDATOR, 1500.0f, 1300.0f, 18.4f, 0.0f);
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             Hand.gas = 255;
             guide(car, [=](float t) {
                 const float turn = 20.0f * std::min(t, 18.0f) / 90.0f;
                 Way w = {CVector(1500.0f - 90.0f * (1.0f - std::cos(turn)), 1300.0f + 90.0f * std::sin(turn), 18.4f + 0.15f * std::sin(t * 4.0f)), turn, 0.05f * std::sin(t * 4.0f), 0.1f};
                 return w;
             }, 3000.0);
         }, {{1000.0, 4000.0}}},
        {"sails a boat over open water", 14.0f, [=] {  // fizik GTA sendiri: bot tu berada dalam air, jadi buihnya dikira
             if (at(0))
             {
                 meet(CVector(1104.0f, 1213.0f, ground), CVector(1124.0f, 1233.0f, ground));
                 line::stream_vehicle(car, MODEL_PREDATOR, 1500.0f, 1300.0f, 18.4f, 0.0f);
             }
             if (line::Me == Ali && at(1000))
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             if (line::Me == Ali && line::Now > 1500)
                 Hand.gas = 255;
         }, {}, 0.0f, {0.5f, 2.0f, 1.2f, 2.4f, 4.0f}},
        {"drives a truck with a trailer", 30.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                 line::stream_vehicle(car, MODEL_LINERUN, 1160.0f, 1040.0f, FloorTop + 1.5f, 0.0f);
                 line::stream_vehicle(other_car, MODEL_ARTICT1, 1168.0f, 1034.0f, FloorTop + 1.5f, 0.0f);
             }
             if (at(3000))
                 line::server(148, line::Bytes() << other_car << car);  // AttachTrailerToVehicle: semua yang nampak
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 line::server(70, line::Bytes() << car << (uint8_t)0);
             if (at(20000))
                 line::server(149, line::Bytes() << car);  // DetachTrailerFromVehicle (Bob ikut sync 200 Ali)
             guide(car, [=](float t) {  // lurus, selekoh jejari 60 m, berhenti pada saat ke-13, jalan lagi pada saat ke-18
                 const float way = 12.0f * (t < 1.0f ? 0.5f * t * t : t < 12.0f ? t - 0.5f : t < 13.0f ? 11.5f + (t - 12.0f) - 0.5f * (t - 12.0f) * (t - 12.0f) : t < 18.0f ? 12.0f : t < 22.0f ? t - 6.0f : 16.0f);
                 const float turn = std::max(way - 40.0f, 0.0f) / 60.0f;
                 Way w = {CVector(1160.0f + 60.0f * (1.0f - std::cos(turn)), 1040.0f + std::min(way, 40.0f) + 60.0f * std::sin(turn), 20.68f), -turn, 0.0f, 0.0f};
                 return w;
             }, 5000.0);
         }},
        {"crashes into a wall", 24.0f, [=] {
             if (at(0))
             {
                 beside_car(CVector(1124.0f, 1033.0f, ground));
                 make_wall(1108.0f, 1105.0f, FloorTop);
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 Hand.enter = true;
             if (between_ms(7000, 14000))
                 Hand.gas = 255;
             if (line::Now > 14000)
                 stop_car();
         }},
        {"dies and comes back", 26.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me == Ali)
             {
                 if (between_ms(1000, 4000))
                     walk(0.0f);
                 if (at(5000))
                     line::server(14, line::Bytes() << 0.0f);  // SetPlayerHealth 0
                 if (at(15000))
                     line::spawn_me(1130.0f, 1040.0f, ground, 0.0f);
                 if (between_ms(17000, 20000))
                     walk(1.57f);
             }
             else if (at(15060))  // open.mp: ped lama dibuang, pemain dihantar semula di tempat spawn
             {
                 line::server(163, line::Bytes() << (uint16_t)Ali);
                 line::stream_player(Ali, 1130.0f, 1040.0f, ground, 0.0f);
             }
         }, {{14900.0, 15600.0}}},
        {"swims", 26.0f, [=] {
             if (at(0))
                 meet(CVector(1500.0f, 1300.0f, 18.5f), CVector(1510.0f, 1300.0f, 18.5f));
             if (line::Me != Ali)
                 return;
             if (between_ms(4000, 14000))
                 walk(line::Now < 9000 ? 0.0f : 1.57f);
             if (between_ms(16000, 22000))
                 walk((float)(line::Now - 16000.0) / 1500.0f);
         }},
        // berenang, selam, kayuh di dalam air, meluncur tanpa butang, naik ke permukaan, pecut di permukaan
        {"dives", 44.0f, [=] {
             if (at(0))
                 meet(CVector(1500.0f, 1300.0f, 18.5f), CVector(1510.0f, 1310.0f, 18.5f));
             if (line::Me != Ali)
                 return;
             if (between_ms(4000, 7000))
                 walk(0.0f, 0.7f);
             Hand.dive = at(8000) || at(34000);
             Hand.swim = between_ms(10500, 14000) || between_ms(20000, 24000) || between_ms(27000, 31000);
             if (between_ms(11000, 11800))
                 Hand.ud = -128;  // muka ke bawah
             else if (between_ms(12500, 14500))
                 Hand.lr = 110;
             else if (between_ms(20000, 24000))
                 Hand.ud = 128;  // muka ke atas: naik ke permukaan
             else if (between_ms(27000, 31000))
                 walk(1.0f);
         }},
        {"gives up getting in", 16.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1098.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                 line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 Hand.enter = true;
             if (between_ms(2300, 6000))
                 walk(1.57f);  // berpusing dan lari ke arah lain
         }},
        {"goes out of Bob's sight and back", 20.0f, [=] {
             if (at(0))
                 beside_car(CVector(1124.0f, 1033.0f, ground));
             if (line::Me == Ali)
             {
                 if (at(1500))
                     Hand.enter = true;
                 if (between_ms(7000, 14000))
                     Hand.gas = line::Now < 9000 ? 140 : 40, Hand.lr = 15;
                 if (line::Now > 14000)
                     stop_car();
                 return;
             }
             if (at(8000))
             {
                 line::server(163, line::Bytes() << (uint16_t)Ali);  // StreamOut pemain, kemudian kenderaan
                 line::server(165, line::Bytes() << car);
             }
             if (at(11000))  // kenderaan dulu, kemudian pemain (open.mp)
             {
                 const View &a = view_at(Ali, line::Now - 200.0);
                 line::stream_vehicle(car, MODEL_INFERNUS, a.car[0].x, a.car[0].y, a.car[0].z, 0.0f);
                 line::stream_player(Ali, a.car[0].x, a.car[0].y, a.car[0].z, 0.0f);
             }
         }, {{7990.0, 11300.0}}},
        {"leaves the app while he runs", 18.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1013.0f, ground));
             if (line::Me != Ali)
                 return;
             if (between_ms(1000, 12000))
                 walk(0.0f);
             Paused = between_ms(4000, 8000);
         }},
        {"leaves the app while he drives", 24.0f, [=] {
             if (at(0))
                 beside_car(CVector(1124.0f, 1033.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 Hand.enter = true;
             if (between_ms(7000, 18000))
                 Hand.gas = 120;
             if (line::Now > 18000)
                 stop_car();
             Paused = between_ms(10000, 14000);
         }, {}, 0.0f, {0.5f, 2.0f, 0.6f, 3.2f}},
        {"shoots from Bob's car", 26.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1112.0f, 1013.0f, ground), CVector(1104.0f, 1013.0f, ground));
                 line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
             if (line::Me == Bob)
             {
                 if (at(1500))
                     Hand.enter = true;
                 if (between_ms(9000, 16000))
                     Hand.gas = 120;
                 if (line::Now > 16000)
                     stop_car();
                 return;
             }
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)29 << (uint32_t)500);  // MP5
             if (at(4500))
                 game::local_enter_as_passenger(car);
             if (at(11000) || at(18000))
                 mcsamp::key_press("h");  // drive-by hidup / mati
             Hand.fire = between_ms(12000, 16000);
         }},
        {"shoots to the side while he drives", 38.0f, [=] {
             if (at(0))
                 beside_car(CVector(1126.0f, 1050.0f, ground));
             if (at(300) && line::Me == Bob)
                 line::server(14, line::Bytes() << 1000.0f);
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)29 << (uint32_t)500);  // MP5
             if (at(1000))
                 game::local_enter_as_passenger(car);  // penumpang dulu: menembak dari kerusi, kemudian server keluarkan dia
             if (at(8000))
                 mcsamp::key_press("h");
             Hand.fire = between_ms(9000, 10000);
             if (at(10500))
                 line::server(71, line::Bytes());
             if (at(14000))
                 Hand.enter = true;
             Hand.gas = between_ms(20000, 23000) ? 90 : 0;
             if (between_ms(27000, 30000) || line::Now > 34000)
                 stop_car();
             Hand.shoot_left = between_ms(21000, 23000);
             Hand.shoot_right = between_ms(24000, 26000) || between_ms(31000, 31600);
         }, {}, 0.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 3.0f, 900.0f}},
        {"is taken out of the car by the server", 34.0f, [=] {
             if (at(0))
                 beside_car(CVector(1126.0f, 1050.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(1000) || at(16000))
                 Hand.enter = true;  // pemandu: dikeluarkan, kemudian terus menekan butang naik
             if (at(8000) || at(28000))
                 line::server(71, line::Bytes());  // RemovePlayerFromVehicle
             if (at(10500))
                 Hand.enter = true;
             if (at(15000))
                 line::server(71, line::Bytes());
             if (at(18500))
                 game::local_enter_as_passenger(car);
         }},
        {"gets out of the car and shoots", 30.0f, [=] {
             if (at(0))
                 beside_car(CVector(1126.0f, 1050.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(500))
                 line::server(22, line::Bytes() << (uint32_t)29 << (uint32_t)500);  // MP5: senjata sama sebelum, semasa dan selepas
             if (at(1500) || at(15000))
                 Hand.enter = true;
             Hand.gas = between_ms(7000, 9000) ? 90 : 0;
             if (between_ms(10000, 15000))
                 stop_car();
             Hand.aim = between_ms(20000, 28000);
             if (Hand.aim)
                 aim_at(CVector(1108.0f, 1080.0f, ground + 0.6f));
             Hand.fire = between_ms(23000, 25000);
         }},
        {"stands on Bob's moving car", 26.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1112.0f, 1013.0f, ground), CVector(1104.0f, 1013.0f, ground));
                 line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
             }
             if (line::Me == Bob)
             {
                 if (at(1500))
                     Hand.enter = true;
                 const double t = line::Now - 10000.0;
                 if (t > 0)
                     Hand.gas = t < 5000 ? 60 : 0, Hand.lr = t > 2500 && t < 4500 ? -25 : 0;
                 if (t > 6000)
                     stop_car();
                 return;
             }
             if (at(8000))
                 line::server(12, line::Bytes() << 1108.0f << 1015.6f << FloorTop + 2.6f);  // SetPlayerPos: atas bumbung
         }, {{7990.0, 8300.0}}, 0.0f, {1.2f, 5.0f}},  // Bob nampak kereta sendiri lebih awal; yang diukur ketat: tempat atas bumbung
        {"damages his car", 20.0f, [=] {
             if (at(0))
                 beside_car(CVector(1124.0f, 1033.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 Hand.enter = true;
             CAutomobile *c = (CAutomobile *)game::vehicle_of(car);
             if (at(7000))
                 c->Damage.SetWheelStatus(0, DT_WHEEL_BURST), c->Damage.SetWheelStatus(3, DT_WHEEL_BURST);
             if (at(9000))
                 c->Damage.SetPanelStatus(FRONT_BUMPER, DT_PANEL_BASHED), c->Damage.SetLightStatus(LEFT_HEADLIGHT, DT_LIGHT_SMASHED);
             if (at(11000))
                 c->Damage.SetDoorStatus(BONNET, DT_DOOR_BASHED);
             if (at(12000))
                 c->m_nHealth = 640.0f;
             if (at(14000))
                 line::server(66, line::Bytes() << 60.0f), line::server(14, line::Bytes() << 45.0f);  // SetPlayerArmour, SetPlayerHealth
             if (between_ms(7000, 9000))
                 Hand.gas = 100;
             if (line::Now > 9000)
                 stop_car();
         }},
        // setiap bahagian kereta dilanggar empat kali lewat kod rosak GTA sebenar: penyok, longgar, tercabut; kemudian server baiki
        {"wrecks his car bit by bit", 44.0f, [=] {
             if (at(0))
                 beside_car(CVector(1124.0f, 1033.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(1500))
                 Hand.enter = true;
             CAutomobile *c = (CAutomobile *)game::vehicle_of(car);
             const tComponent parts[] = {CT_PANEL_FRONT_BUMPER, CT_PANEL_WINDSCREEN, CT_DOOR_BONNET, CT_DOOR_BOOT, CT_DOOR_FRONT_LEFT, CT_DOOR_FRONT_RIGHT,
                                         CT_DOOR_REAR_LEFT, CT_DOOR_REAR_RIGHT, CT_PANEL_FRONT_LEFT, CT_PANEL_FRONT_RIGHT, CT_PANEL_REAR_BUMPER};
             const int step = (int)((line::Now - 7000.0) / 600.0), part = step / 4;
             if (c && step >= 0 && part < (int)(sizeof(parts) / sizeof(*parts)) && at(7000.0 + 600.0 * step))
                 for (int tries = 0; tries < (step % 4 == 3 ? 60 : 1); ++tries)  // langkah terakhir GTA rawak (1 dalam 8)
                     c->Damage.ApplyDamage(c, parts[part], 1000.0f, 1.0f);
             if (at(40000))
                 line::server(147, line::Bytes() << car << 1000.0f);
         }},
        {"falls from a height", 16.0f, [=] {
             if (at(0))
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(3000))
                 line::server(12, line::Bytes() << 1120.0f << 1030.0f << ground + 6.0f);
             if (at(7000))
                 line::server(12, line::Bytes() << 1130.0f << 1050.0f << ground + 9.0f);
             if (between_ms(6500, 8500))
                 walk(0.0f);
         }, {{2990.0, 3400.0}, {6990.0, 7400.0}}},  // server memindahkan dia
        {"rides a moving object", 26.0f, [=] {
             if (at(0))
             {
                 meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1023.0f, ground));
                 // CreateObject 5: id, model, tempat, putaran, jarak lukis, NoCameraCol, tiada lekatan, tiada bahan
                 line::server(44, line::Bytes() << (uint16_t)5 << (int32_t)3003 << 1120.0f << 1030.0f << FloorTop + 0.5f << 0.0f << 0.0f << 0.0f << 300.0f << (uint8_t)0 << (uint16_t)0xFFFF
                                                << (uint16_t)0xFFFF << (uint8_t)0);
             }
             if (at(3000) && line::Me == Ali)
                 line::server(12, line::Bytes() << 1120.0f << 1030.0f << FloorTop + 1.9f);
             if (at(6000) || at(13000))  // MoveObject: naik sambil ke sisi 4 m/s, kemudian balik
             {
                 const CVector low(1120.0f, 1030.0f, FloorTop + 0.5f), high(1135.0f, 1040.0f, FloorTop + 12.0f);
                 const CVector a = at(6000) ? low : high, b = at(6000) ? high : low;
                 line::server(99, line::Bytes() << (uint16_t)5 << a.x << a.y << a.z << b.x << b.y << b.z << 4.0f << 0.0f << 0.0f << 0.0f);
             }
             if (line::Me == Ali && between_ms(20000, 21000))
                 walk(0.0f, 0.5f);
         }, {{2990.0, 3400.0}}},
        {"is put on a platform", 14.0f, [=] {  // 1.6 m lebih tinggi, tepat di atas tempat dia berdiri, kemudian turun semula
             if (at(0))
                 meet(CVector(1120.0f, 1030.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (at(3000))
                 line::server(44, line::Bytes() << (uint16_t)5 << (int32_t)3003 << 1120.0f << 1030.0f << FloorTop + 1.2f << 0.0f << 0.0f << 0.0f << 300.0f << (uint8_t)0 << (uint16_t)0xFFFF
                                                << (uint16_t)0xFFFF << (uint8_t)0);
             if (line::Me != Ali)
                 return;
             if (at(3000))
                 line::server(12, line::Bytes() << 1120.0f << 1030.0f << FloorTop + 2.6f);
             if (between_ms(9000, 10500))
                 walk(0.0f);
         }, {{2990.0, 3600.0}}},
        {"stands on an object that is missing here", 16.0f, [=] {  // objek yang Bob tak terima: dia tetap berdiri dan berjalan setinggi tu
             if (at(0))
                 meet(CVector(1120.0f, 1030.0f, ground), CVector(1114.0f, 1023.0f, ground));
             if (line::Me != Ali)
                 return;
             if (at(3000))
             {
                 line::server(44, line::Bytes() << (uint16_t)5 << (int32_t)3003 << 1120.0f << 1030.0f << FloorTop + 1.2f << 0.0f << 0.0f << 0.0f << 300.0f << (uint8_t)0
                                                << (uint16_t)0xFFFF << (uint16_t)0xFFFF << (uint8_t)0);
                 line::server(12, line::Bytes() << 1120.0f << 1030.0f << FloorTop + 2.6f);
             }
             if (between_ms(7000, 7600) || between_ms(9000, 9600))
                 walk(line::Now < 8000 ? 0.0f : 3.1f, 0.45f);
             if (between_ms(11000, 12500))
                 walk(0.0f);
         }, {{2990.0, 3900.0}}},
        {"is moved by the server", 24.0f, [=] {
             if (at(0))
                 beside_car(CVector(1124.0f, 1033.0f, ground));
             if (line::Me == Ali)
             {
                 if (at(1500))
                     Hand.enter = true;
                 if (between_ms(7000, 13000))
                     Hand.gas = 120;
                 if (line::Now > 13000)
                     stop_car();
             }
             if (at(10000))  // SetVehiclePos + SetVehicleZAngle: semua yang nampak
             {
                 line::server(159, line::Bytes() << car << 1150.0f << 1150.0f << FloorTop + 1.0f);
                 line::server(160, line::Bytes() << car << 90.0f);
             }
             if (at(20000) && line::Me == Ali)  // SetPlayerPos: dikeluarkan dari kereta
                 line::server(12, line::Bytes() << 1130.0f << 1120.0f << ground);
         }, {{9990.0, 10200.0}}},
    };
    // Menekan butang naik, kemudian menolak kayu ke arah lain: sebelum sampai, semasa pintu dibuka, semasa pemandunya ditarik, sebelum duduk.
    // GTA: pintu yang sudah dibuka ditinggalkan terbuka
    struct Regret
    {
        const char *name;
        int vehicle, after;  // ms selepas butang ditekan
        bool passenger, taken;  // sebagai penumpang; Bob yang memandu
    };
    static const Regret regrets[] = {
        {"walks away before he reaches the car", MODEL_INFERNUS, 500, false, false},
        {"walks away when he reaches the car", MODEL_INFERNUS, 1300, false, false},
        {"walks away while he opens the door", MODEL_INFERNUS, 2000, false, false},
        {"walks away from the open door", MODEL_INFERNUS, 2700, false, false},
        {"walks away while he gets in", MODEL_INFERNUS, 3400, false, false},
        {"walks away while he closes the door", MODEL_INFERNUS, 4400, false, false},
        {"walks away as a passenger while he opens the door", MODEL_INFERNUS, 2000, true, false},
        {"walks away as a passenger from the open door", MODEL_INFERNUS, 2700, true, false},
        {"walks away while he pulls Bob out", MODEL_INFERNUS, 2700, false, true},
        {"walks away after he pulled Bob out", MODEL_INFERNUS, 3700, false, true},
        {"walks away from a motorbike", MODEL_NRG500, 2000, false, false},
        {"walks away from the open door of a truck", MODEL_LINERUN, 2700, false, false},
        {"walks away from the open door of a helicopter", MODEL_POLMAV, 2700, false, false},
        {"walks away from the open door of a plane", MODEL_STUNT, 2700, false, false},
    };
    for (const Regret &r : regrets)
        all.push_back({r.name, 18.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(r.passenger ? 1112.0f : 1104.0f, 1013.0f, ground), r.taken ? CVector(1104.0f, 1018.0f, ground) : CVector(1124.0f, 1033.0f, ground));
                               line::stream_vehicle(car, r.vehicle, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                           }
                           if (r.taken && at(1000 + (line::Me == Bob ? 0.0 : (double)line::net.lag)) && line::Me == Bob)
                               line::server(70, line::Bytes() << car << (uint8_t)0);  // PutPlayerInVehicle
                           if (line::Me != Ali)
                               return;
                           if (at(3000) && !r.passenger)
                               Hand.enter = true;
                           if (at(3000) && r.passenger)
                               game::local_enter_as_passenger(car);
                           if (between_ms(3000 + r.after, 3000 + r.after + 3000))
                               walk(r.passenger ? -1.57f : 1.57f);
                       }, {}, r.taken ? 200.0f : 60.0f});  // Bob ditarik di telefon Ali dahulu, kemudian di telefonnya sendiri
    // Keluar: GTA meninggalkan pintu terbuka kalau kayu ditolak atau enjinnya terbakar
    struct Exit
    {
        const char *name;
        int walks;  // ms selepas butang ditekan, -1 = berdiri sahaja
        bool passenger, burning;
        int again;  // ms selepas butang ditekan: butang naik ditekan lagi, 0 = tidak
    };
    static const Exit exits[] = {
        {"gets out and walks away at once", 0, false, false, 0},
        {"gets out and walks away while he closes the door", 1700, false, false, 0},
        {"gets out as a passenger and walks away at once", 0, true, false, 0},
        {"gets out of a burning car", -1, false, true, 0},
        {"gets out and in again", -1, false, false, 3200},
    };
    for (const Exit &e : exits)
        all.push_back({e.name, 18.0f, [=] {
                           if (at(0))
                               beside_car(CVector(1124.0f, 1033.0f, ground));
                           const bool sits = line::Me == (e.passenger ? Bob : Ali);
                           if (at(1000 + (sits ? 0.0 : (double)line::net.lag)) && sits)
                               line::server(70, line::Bytes() << car << (uint8_t)0);  // PutPlayerInVehicle
                           if (at(1300) && e.passenger && line::Me == Ali)
                               line::server(70, line::Bytes() << car << (uint8_t)1);
                           if (at(3000) && e.burning && line::Me == Ali)
                               line::server(147, line::Bytes() << car << 240.0f);  // SetVehicleHealth
                           if (line::Me != Ali)
                               return;
                           if (at(5000) || (e.again && at(5000 + e.again)))
                               Hand.enter = true;
                           if (e.walks >= 0 && between_ms(5000 + e.walks, 9000))
                               walk(1.57f);
                       }, {}, 60.0f, {0.5f, e.burning ? 3.0f : 2.0f}});  // terpelanting oleh letupan
    all.push_back({"gets in with his foot on the pedal", 22.0f, [=] {
                       if (at(0))
                           beside_car(CVector(1124.0f, 1033.0f, ground));
                       if (line::Me != Ali)
                           return;
                       if (at(1500))
                           Hand.enter = true;
                       if (between_ms(2500, 11000))
                           Hand.gas = 255;
                       if (line::Now > 11000)
                           stop_car();
                   }});
    // Dimulakan, kemudian sesuatu menghentikannya di tengah jalan
    const auto opens_then = [=](float seconds, const std::function<void()> &then) {
        return [=] {
            if (at(0))
                beside_car(CVector(1124.0f, 1033.0f, ground));
            if (at(1500) && line::Me == Ali)
                Hand.enter = true;
            then();
        };
    };
    all.push_back({"opens the door, the server freezes him", 16.0f, opens_then(16.0f, [=] {
                       if (line::Me == Ali && (at(4300) || at(9000)))
                           line::server(15, line::Bytes() << (uint8_t)(line::Now > 8000 ? 1 : 0));  // TogglePlayerControllable
                       if (line::Me == Ali && between_ms(9500, 12000))
                           walk(1.57f);
                   })});
    all.push_back({"opens the door, the server clears his animations", 16.0f, opens_then(16.0f, [=] {
                       if (at(4300))
                           line::server(87, line::Bytes() << (uint16_t)Ali);
                       if (line::Me == Ali && between_ms(6500, 9000))
                           walk(1.57f);
                   })});
    all.push_back({"opens the door, the server moves him", 16.0f, opens_then(16.0f, [=] {
                       if (line::Me == Ali && at(4300))
                           line::server(12, line::Bytes() << 1120.0f << 1020.0f << ground);
                       if (line::Me == Ali && between_ms(6500, 9000))
                           walk(1.57f);
                   }), {{4290.0, 5000.0}}});
    all.push_back({"reaches for Bob's car and Bob drives off", 20.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1018.0f, ground));
                           line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       if (at(1000 + (line::Me == Bob ? 0.0 : (double)line::net.lag)) && line::Me == Bob)
                           line::server(70, line::Bytes() << car << (uint8_t)0);
                       if (line::Me == Ali && at(3000))
                           Hand.enter = true;
                       if (line::Me == Bob && between_ms(4300, 8000))
                           Hand.gas = 255;
                       if (line::Me == Bob && line::Now > 8000)
                           stop_car();
                       // ditarik keluar, Bob berdiri di bumbung kereta yang masih bergerak (1.1 m = lewat talian pada 19 km/h). Talian yang
                       // tersekat: di skrin Ali kereta tu belum pergi, jadi dia sempat menarik Bob
                   }, {}, 300.0f, {1.1f, 2.0f, 0.6f, 1.6f, 2.0f, 3.0f, 900.0f, 2000.0f}});
    // Naik, duduk sekejap dan turun: setiap jenis kenderaan ada pintu, tangga atau pelana sendiri
    struct Kind
    {
        const char *name;
        int vehicle;
    };
    static const Kind kinds[] = {
        {"gets in and out of a truck", MODEL_LINERUN}, {"gets in and out of a helicopter", MODEL_POLMAV}, {"gets in and out of a plane", MODEL_STUNT},
        {"gets on and off a motorbike", MODEL_NRG500}, {"gets on and off a bicycle", MODEL_BMX},
    };
    for (const Kind &k : kinds)
        all.push_back({k.name, 22.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                               line::stream_vehicle(car, k.vehicle, 1110.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                           }
                           if (line::Me == Ali && (at(2000) || at(11000)))
                               Hand.enter = true;
                       }, {}, 60.0f});
    // Dikunci bagi seorang sahaja (SetVehicleParamsForPlayer, RPC 161: id, objektif, kunci): yang menentukan ialah kuncinya di telefon dia
    for (const int shut : {Bob, Ali})
        all.push_back({shut == Bob ? "opens a car that is locked for Bob" : "tries a car that is locked for him only", 14.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1020.0f, ground));
                               line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                           }
                           if (at(500) && line::Me == shut)
                               line::server(161, line::Bytes() << car << (uint8_t)0 << (uint8_t)1);
                           if (line::Me == Ali && at(2000))
                               Hand.enter = true;
                       }, {}, 60.0f});
    all.push_back({"wants the same door as Bob", 20.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1012.0f, ground), CVector(1104.0f, 1020.0f, ground));
                           line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       if (at(2000 + (line::Me == Bob ? 300.0 : 0.0)))
                           Hand.enter = true;
                   }, {}, 200.0f});
    all.push_back({"picks up a fallen motorbike", 20.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                           line::stream_vehicle(car, MODEL_NRG500, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       if (at(500))  // terbaring di sisi kirinya
                           if (CVehicle *v = game::vehicle_of(car))
                           {
                               ((CBike *)v)->m_nBikeFlags.bOnSideStand = false;
                               v->SetPosition(CVector(1108.0f, 1016.0f, FloorTop + 0.35f));
                               v->SetOrientation(0.0f, -1.45f, 0.0f);
                               v->SetMoveSpeed(0.0f, 0.0f, 0.0f), v->SetTurnSpeed(0.0f, 0.0f, 0.0f), v->SetIsStatic(false);
                           }
                       if (line::Me == Ali && at(4000))
                           Hand.enter = true;
                       if (line::Me == Ali && between_ms(12000, 15000))
                           Hand.gas = 120;
                   }});
    all.push_back({"taps the aim button", 14.0f, [=] {
                       if (at(0))
                           meet(CVector(1100.0f, 1016.0f, ground), CVector(1112.0f, 1026.0f, ground));
                       if (line::Me != Ali)
                           return;
                       if (at(500))
                           line::server(22, line::Bytes() << (uint32_t)31 << (uint32_t)500);  // M4
                       for (const double t : {2000.0, 3000.0, 3600.0, 5000.0, 7000.0, 9000.0})
                           if (between_ms(t, t + 250))
                               Hand.aim = true;
                       if (between_ms(6000, 9500))
                           walk(1.57f);
                   }, {}, 0.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 7.0f}});  // kamera belum sempat ke bahunya: arah kamera bukan arah laras
    for (const int model : {MODEL_RHINO, MODEL_FIRETRUK, MODEL_SWATVAN})
        all.push_back({model == MODEL_RHINO ? "drives a tank and fires" : model == MODEL_FIRETRUK ? "shoots water from a fire truck" : "shoots water from a SWAT tank", 24.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1124.0f, 1033.0f, ground), CVector(1154.0f, 1073.0f, ground));
                               line::stream_vehicle(car, model, 1120.0f, 1026.0f, FloorTop + 1.5f, 0.0f);
                           }
                           if (line::Me != Ali)
                               return;
                           if (at(1500))
                               line::server(70, line::Bytes() << car << (uint8_t)0);
                           if (between_ms(4000, 6000))  // kamera (dan meriam) ke kanan, kemudian ke kiri dan ke atas
                               Finger = CVector2D(40.0f, 0.0f);
                           else if (between_ms(9000, 13000))
                               Finger = CVector2D(-40.0f, 6.0f);
                           Hand.gas = between_ms(13000, 16000) ? 200 : 0;
                           if (line::Now > 16000.0)
                               stop_car();
                           Hand.gun = model == MODEL_RHINO ? between_ms(7000, 7100) || between_ms(8500, 8600) || between_ms(18000, 18100) : between_ms(7000, 12000) || between_ms(18000, 20000);
                       }, {{1000.0, 3000.0}}});
    for (const int model : {MODEL_HUNTER, MODEL_HYDRA})
        all.push_back({model == MODEL_HUNTER ? "fires rockets and the gun of a Hunter" : "fires rockets and turns the jets of a Hydra", 26.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1124.0f, 1033.0f, ground), CVector(1150.0f, 1030.0f, ground));
                               line::stream_vehicle(car, model, 1130.0f, 1016.0f, FloorTop + 2.0f, 0.0f);
                           }
                           if (line::Me != Ali)
                               return;
                           if (at(1500))
                               line::server(70, line::Bytes() << car << (uint8_t)0);
                           guide(car, [=](float t) { return Way{CVector(1130.0f, 1016.0f + std::max(t - 3.0f, 0.0f) * 2.0f, FloorTop + 2.0f + std::min(t * 5.0f, 12.0f)), 0.0f, t > 3.0f ? -0.25f : 0.0f, 0.0f}; }, 3000.0);
                           Hand.rocket = between_ms(8000, 8100) || between_ms(11000, 11100) || between_ms(14000, 14100);
                           if (model == MODEL_HUNTER)
                               Hand.gun = between_ms(17000, 19000);
                       }, {{1000.0, 4000.0}}});
    all.push_back({"lowers and lifts the ramp of a Packer", 30.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1053.0f, ground));
                           line::stream_vehicle(car, MODEL_PACKER, 1108.0f, 1016.0f, FloorTop + 1.5f, 0.0f);
                       }
                       if (line::Me != Ali)
                           return;
                       if (at(1500))
                           line::server(70, line::Bytes() << car << (uint8_t)0);
                       // sikit demi sikit, kemudian sampai habis
                       const double t = line::Now;
                       Hand.arm = (t > 4000 && t < 8000 && std::fmod(t, 700.0) < 300.0) ? -128 : t > 10000 && t < 11000 ? 128 : t > 13000 && t < 20000 ? -128 : t > 22000 && t < 23500 ? 128 : 0;
                   }, {{1000.0, 3000.0}}});
    all.push_back({"flies with smoke, Bob comes back while it is on", 30.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                           line::stream_vehicle(car, MODEL_STUNT, 1150.0f, 1016.0f, FloorTop + 1.5f, 0.0f);
                       }
                       if (line::Me == Bob)
                       {
                           if (at(10000))  // kapal terbangnya keluar dari strim Bob, dan masuk semula selepas 3 saat
                               line::server(165, line::Bytes() << car);
                           if (at(13000))
                               line::stream_vehicle(car, MODEL_STUNT, 1150.0f, 1300.0f, FloorTop + 60.0f, 0.0f);
                           return;
                       }
                       if (at(1500))
                           line::server(70, line::Bytes() << car << (uint8_t)0);
                       Hand.gas = 255;
                       guide(car, [=](float t) { return Way{CVector(1150.0f, 1016.0f + t * 30.0f, FloorTop + 30.0f + std::min(t, 6.0f) * 5.0f), 0.0f, 0.0f, 0.0f}; }, 3000.0);
                       CVehicle *v = game::vehicle_of(car);
                       if (v && v->pDriver && (at(5000) || at(8000) || at(9000) || at(18000) || at(21000)))  // suis asap
                           ((CPlane *)v)->m_fxActive = !((CPlane *)v)->m_fxActive;
                   }, {{1000.0, 4000.0}, {9900.0, 14500.0}}, 0.0f, {0.5f, 2.0f, 1.0f, 2.4f}});  // 30 m/s: satu frame 30 FPS = 1 m
    for (const bool nitro : {true, false})
        all.push_back({nitro ? "uses nitro" : "plays with hydraulics", 26.0f, [=] {
                           if (at(0))
                               beside_car(CVector(1124.0f, 1053.0f, ground));
                           if (CVehicle *v = at(1000) ? game::vehicle_of(car) : NULL)  // macam AddVehicleComponent 1010 dan 1087
                           {
                               CAutomobile *a = (CAutomobile *)v;
                               a->hFlagsLocal |= nitro ? HF_NOS_INSTALLED : HF_HYDRAULICS_INSTALLED;
                               if (nitro)
                                   a->m_nNitroBoosts = 10, a->m_fTyreTemp = 1.0f;
                           }
                           if (line::Me != Ali)
                               return;
                           if (at(1500))
                               line::server(70, line::Bytes() << car << (uint8_t)0);
                           if (nitro)
                           {
                               Hand.gas = between_ms(3000, 9000) ? 255 : 0;
                               Hand.gun = between_ms(4000, 4200) || between_ms(16000, 16200);
                               if (line::Now > 9000.0)
                                   stop_car();
                               return;
                           }
                           for (double t = 4000.0; t < 24000.0; t += 2500.0)
                               Hand.horn = Hand.horn || between_ms(t, t + 60.0);
                       }, {{1000.0, 3000.0}}});
    for (const float speed : {0.0f, 20.0f})
        all.push_back({speed > 0.0f ? "jumps out of a flying helicopter" : "steps out of a hovering helicopter", 22.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1124.0f, 1033.0f, ground), CVector(1134.0f, 1053.0f, ground));
                               line::stream_vehicle(car, MODEL_POLMAV, 1120.0f, 1016.0f, FloorTop + 1.5f, 0.0f);
                           }
                           if (line::Me != Ali)
                               return;
                           if (at(600))
                               line::server(14, line::Bytes() << 1000.0f);
                           if (at(1500))
                               line::server(70, line::Bytes() << car << (uint8_t)0);
                           if (line::Now < 9000.0)
                               guide(car, [=](float t) { return Way{CVector(1120.0f, 1016.0f + std::max(t - 4.0f, 0.0f) * speed, FloorTop + 1.5f + std::min(t * 7.0f, 25.0f)), 0.0f, 0.0f, 0.0f}; }, 3000.0);
                           Hand.enter = at(8800);
                       }, {{1000.0, 4000.0}}, 0.0f, {0.5f, 3.0f}});
    for (const float height : {1.1f, 1.9f, 2.5f})
        all.push_back({height < 1.5f ? "vaults a low wall" : height < 2.2f ? "climbs a wall" : "climbs a high wall", 16.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1104.0f, 1020.0f, ground), CVector(1112.0f, 1020.0f, ground));
                               CBuilding *b = new CBuilding();  // kotak 20 x 20 x 1 m
                               b->SetModelIndexNoCreate(3001);
                               b->SetPosition(CVector(1104.0f, 1036.0f, FloorTop + height - 0.5f));
                               CWorld::Add(b);
                           }
                           if (line::Me != Ali)
                               return;
                           if (between_ms(2000, 9000) && FindPlayerPed(-1)->GetPosition().z < FloorTop + height + 0.7f)
                               walk(0.0f);
                           for (double t = 2800; t < 9000; t += 800)  // ketukan, bukan ditahan
                               Hand.jump = Hand.jump || (at(t) && FindPlayerPed(-1)->GetPosition().z < FloorTop + height + 0.7f);
                       }});
    if (Chutes)
        all.push_back({"jumps with a parachute", 46.0f, [=] {
                           if (at(0))
                               meet(CVector(1160.0f, 1040.0f, ground), CVector(1180.0f, 1100.0f, ground));
                           if (line::Me != Ali)
                               return;
                           const float height = FindPlayerPed(-1)->GetPosition().z - ground;
                           if (at(500))
                           {
                               line::server(22, line::Bytes() << (uint32_t)46 << (uint32_t)1);
                               start_parachute_script(FindPlayerPed(-1));
                           }
                           if (at(5000))
                               line::server(12, line::Bytes() << 1160.0f << 1040.0f << ground + 330.0f);
                           if (line::Now < 5500.0)
                               return;
                           // jatuh bebas: menyelam ke depan, condong ke kanan, ke kiri; payung: kanan, kiri, brek
                           Hand.chute = height < 125.0f && height > 112.0f;
                           const auto above = [height](float low, float high) { return height > low && height < high; };
                           Hand.ud = above(200.0f, 240.0f) ? -128 : above(25.0f, 40.0f) ? 128 : 0;
                           Hand.lr = above(165.0f, 195.0f) || above(75.0f, 92.0f) ? 128 : above(130.0f, 160.0f) || above(50.0f, 70.0f) ? -128 : 0;
                       }, {{4990.0, 7000.0}}, 0.0f, {0.5f, 5.0f}});
    more_stories(all);
    return all;
}
