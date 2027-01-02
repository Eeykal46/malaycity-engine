// C++, tools/gta_harness/two_phones_more.h, Linux x86_64. Babak two_phones.cpp yang kedua (disertakan oleh two_phones_stories.h): dua orang atas
// satu kenderaan, kenderaan dalam air, mati dalam kenderaan, kenderaan orang ditembak, kenderaan khas, kemahiran senjata dan gaya bertumbuk.
#pragma once

static void more_stories(std::vector<Story> &all)
{
    const float ground = FloorTop + 1.0f;
    const uint16_t car = 1, other_car = 2;
    // Seorang dimasukkan ke dalam kenderaan oleh server: orang lain nampak dari sync, jadi masanya selepas lengah talian
    const auto put = [=](int who, double when, uint8_t seat) {
        if (line::Me == who && at(when))
            line::server(70, line::Bytes() << car << seat);
    };
    const auto health = [](int who, float amount) {
        if (line::Me == who && at(600))
            line::server(14, line::Bytes() << amount);
    };

    // Perintah server yang sampai semasa dia di udara: GTA membuatnya menyimpan telefon itu, dan mengeluarkannya semula
    all.push_back({"takes out his phone in the air", 34.0f, [=] {
                       if (at(0))
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1114.0f, 1013.0f, ground));
                       if (line::Me != Ali)
                           return;
                       if (between_ms(1000, 4400) || between_ms(18000, 21400))
                           walk(line::Now < 9000 ? 0.0f : 1.57f);
                       Hand.jump = at(3000) || at(20000);
                       if (at(4450) || at(21300))
                           line::server(88, line::Bytes() << (uint8_t)11);
                       if (at(11000) || at(28000))
                           line::server(88, line::Bytes() << (uint8_t)13);
                   }});
    // Penumpang dengan senjata satu peluru: GTA memulakan animasinya semula dari awal selepas setiap tembakan
    for (const int gun : {25, 33})
        all.push_back({gun == 25 ? "shoots a shotgun from the window" : "shoots a country rifle from the window", 20.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1033.0f, ground));
                               line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                           }
                           put(Ali, 1500, 1);
                           if (line::Me != Ali)
                               return;
                           if (at(500))
                               line::server(22, line::Bytes() << (uint32_t)gun << (uint32_t)100);
                           if (at(3000) || at(17000))
                               mcsamp::key_press("h");
                           Hand.fire = between_ms(5000, 15000);
                       }, {}, 400.0f});
    // Senapang patah: peletnya lain di setiap telefon, dan setiap satu menolak kereta kosong itu. Bob yang paling dekat dengannya
    all.push_back({"shoots the parked car beside Bob", 22.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1025.0f, ground));
                           line::stream_vehicle(car, MODEL_INFERNUS, 1104.5f, 1028.0f, FloorTop + 1.0f, 90.0f);
                       }
                       health(Ali, 1000.0f), health(Bob, 1000.0f);
                       if (line::Me != Ali)
                           return;
                       if (at(500))
                           line::server(22, line::Bytes() << (uint32_t)25 << (uint32_t)100);
                       Hand.aim = between_ms(2500, 14000);
                       if (line::Now < 14000.0)
                           aim_at(CVector(1106.3f, 1027.0f, ground - 0.3f));
                       Hand.fire = between_ms(4000, 13000);
                   }, {}, 400.0f});
    all.push_back({"is punched while he crouches", 16.0f, [=] {
                       if (at(0))
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1016.0f, ground));
                       health(Ali, 1000.0f);
                       if (line::Me == Ali)
                       {
                           Hand.crouch = at(5000) || at(12000);
                           return;
                       }
                       const CVector goal(1104.0f, 1013.0f, ground);
                       if (between_ms(1500, 6000) && (goal - FindPlayerPed(-1)->GetPosition()).Magnitude2D() > 1.0f)
                           walk_to(goal, 0.45f);
                       for (const double t : {7000.0, 7800.0, 8600.0, 9400.0})
                           Hand.fire = Hand.fire || between_ms(t, t + 100);
                   }});
    all.push_back({"falls off his motorbike with Bob on the back", 24.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1138.0f, 1013.0f, ground), CVector(1138.0f, 1019.0f, ground));
                           make_wall(1142.0f, 1075.0f, FloorTop);
                           line::stream_vehicle(car, MODEL_NRG500, 1142.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       health(Ali, 1000.0f), health(Bob, 1000.0f);
                       put(Ali, 1500, 0), put(Bob, 1800, 1);
                       if (line::Me == Ali && between_ms(4000, 12000) && FindPlayerPed(-1)->m_nPedFlags.bInVehicle)
                           Hand.gas = 255;
                   }, {}, 400.0f, {1.5f, 6.0f, 1.0f, 4.0f, 20.0f, 3.0f}});
    for (const int model : {MODEL_NRG500, MODEL_BMX})
        all.push_back({model == MODEL_NRG500 ? "jumps off his moving motorbike" : "jumps off his moving bicycle", 20.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1138.0f, 1013.0f, ground), CVector(1124.0f, 1040.0f, ground));
                               line::stream_vehicle(car, model, 1142.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                           }
                           put(Ali, 1500, 0);
                           if (line::Me != Ali)
                               return;
                           if (between_ms(4000, 8000))
                               Hand.gas = 200, Hand.sprint = std::fmod(line::Now, 300.0) < 150.0;
                           Hand.enter = at(8000);
                       }, {}, 0.0f, {0.5f, 3.2f}});
    all.push_back({"jumps out of Bob's moving car", 22.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1112.0f, 1013.0f, ground), CVector(1104.0f, 1013.0f, ground));
                           line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       put(Bob, 1500, 0), put(Ali, 1800, 1);
                       if (line::Me == Bob)
                       {
                           Hand.gas = between_ms(4000, 9000) ? 200 : 0;
                           if (line::Now > 11000.0)
                               stop_car();
                       }
                       else
                           Hand.enter = at(8000);
                   }, {}, 0.0f, {0.5f, 3.2f}});
    all.push_back({"lifts the front wheel, then the back wheel", 24.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1138.0f, 1013.0f, ground), CVector(1124.0f, 1060.0f, ground));
                           line::stream_vehicle(car, MODEL_NRG500, 1142.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       put(Ali, 1500, 0);
                       if (line::Me != Ali)
                           return;
                       Hand.gas = between_ms(4000, 11000) ? 255 : 0;
                       Hand.ud = between_ms(5000, 9000) ? 128 : between_ms(11000, 15000) ? -128 : 0;
                       Hand.brake = between_ms(11500, 15000) && FindPlayerVehicle(-1, false) && FindPlayerVehicle(-1, false)->m_vecMoveSpeed.Magnitude() > 0.05f ? 255 : 0;
                       if (line::Now > 15000.0)
                           stop_car();
                   }, {}, 0.0f, {0.5f, 2.0f, 0.6f, 1.6f, 4.0f}});
    all.push_back({"pulls Bob off his motorbike", 22.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1020.0f, ground));
                           line::stream_vehicle(car, MODEL_NRG500, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       put(Bob, 1500, 0);
                       if (line::Me != Ali)
                           return;
                       Hand.enter = at(4000);
                       Hand.gas = between_ms(12000, 14000) ? 120 : 0;
                       if (line::Now > 14000.0)
                           stop_car();
                   }, {}, 200.0f});
    all.push_back({"gets in beside Bob and drives", 30.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1112.0f, 1013.0f, ground));
                           line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       if (line::Me == Bob && at(1500))
                           game::local_enter_as_passenger(car);  // kereta kosong, dia duduk seorang di tempat penumpang
                       if (line::Me == Bob && at(20000))
                           Hand.enter = true;
                       if (line::Me != Ali)
                           return;
                       Hand.enter = at(7000) || at(22000);
                       Hand.gas = between_ms(12000, 15000) ? 150 : 0;
                       if (line::Now > 15000.0)
                           stop_car();
                   }, {}, 0.0f, {0.5f, 2.0f, 0.6f, 1.6f, 2.0f, 3.0f, 1200.0f}});  // pintu dipakai enam kali
    for (const bool room : {false, true})  // dua-dua duduk di kerusi yang sama: yang nombornya lebih besar mengalah
        all.push_back({room ? "gets in with Bob through the same back door" : "wants the same passenger seat as Bob", 24.0f, [=] {
                           if (at(0))
                           {
                               const float y = room ? 1013.0f : 1020.0f;
                               meet(CVector(1113.0f, y, ground), CVector(1111.5f, room ? y - 1.5f : y + 1.5f, ground));
                               line::stream_vehicle(car, room ? MODEL_INFERNUS : MODEL_FIRETRUK, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                           }
                           if (at(2000))
                               game::local_enter_as_passenger(car);
                       }, {}, 1700.0f, {0.9f, 3.2f}});
    for (const bool drives : {true, false})  // menukar fikiran dalam perjalanan ke pintu
        all.push_back({drives ? "goes for the passenger seat, then drives" : "goes for the wheel, then sits beside", 20.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1116.0f, 1008.0f, ground), CVector(1121.0f, 1020.0f, ground));
                               line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                           }
                           if (line::Me != Ali)
                               return;
                           if (at(drives ? 2000 : 2900))
                               game::local_enter_as_passenger(car);
                           Hand.enter = at(drives ? 2900 : 2000);
                       }});
    all.push_back({"gets in from the other side", 20.0f, [=] {  // dinding di sebelah pintu pemandu: dia masuk dari pintu penumpang dan beralih
                       if (at(0))
                       {
                           meet(CVector(1108.0f, 1021.0f, ground), CVector(1124.0f, 1033.0f, ground));
                           make_wall(1108.0f, 1014.1f, FloorTop);
                           line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 90.0f);
                       }
                       if (line::Me == Ali)
                           Hand.enter = at(2000) || at(12000);
                   }, {}, 60.0f});
    // Permukaan air 18 m, lantai 20 m berakhir pada x = 1310
    all.push_back({"drives into the water and swims out", 30.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1280.0f, 1303.0f, ground), CVector(1300.0f, 1320.0f, ground));
                           line::stream_vehicle(car, MODEL_INFERNUS, 1284.0f, 1300.0f, FloorTop + 1.0f, 270.0f);
                       }
                       health(Ali, 1000.0f);
                       put(Ali, 1500, 0);
                       if (line::Me != Ali)
                           return;
                       Hand.gas = between_ms(4000, 7000) ? 255 : 0;
                       Hand.enter = at(9500);
                       Hand.swim = between_ms(12000, 15000);
                       if (between_ms(12000, 15000))
                           Hand.ud = 128;
                       if (between_ms(17000, 24000))
                           walk(1.57f);
                   }, {}, 0.0f, {0.6f, 3.2f, 0.8f, 2.4f, 6.0f}});
    all.push_back({"gets into a boat from the water and out again", 30.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1496.0f, 1300.0f, 18.5f), CVector(1510.0f, 1310.0f, 18.5f));
                           line::stream_vehicle(car, MODEL_PREDATOR, 1500.0f, 1300.0f, 18.4f, 0.0f);
                       }
                       if (line::Me != Ali)
                           return;
                       Hand.enter = at(3000) || at(18000);
                       Hand.gas = between_ms(10000, 14000) ? 200 : 0;
                   }, {}, 100.0f, {0.7f, 3.0f, 1.2f, 2.4f, 4.0f}});
    all.push_back({"is shot dead on his motorbike by Bob", 22.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1026.0f, ground), CVector(1100.0f, 1013.0f, ground));
                           line::stream_vehicle(car, MODEL_NRG500, 1108.0f, 1028.0f, FloorTop + 1.0f, 90.0f);
                       }
                       put(Ali, 1500, 0);
                       if (line::Me != Bob)
                           return;
                       if (at(500))
                           line::server(22, line::Bytes() << (uint32_t)31 << (uint32_t)500);
                       Hand.aim = between_ms(3000, 11000);
                       if (Hand.aim)
                           aim_at(CVector(1108.0f, 1028.0f, ground + 0.3f));
                       Hand.fire = between_ms(5000, 9000);
                   }, {}, 400.0f});
    all.push_back({"dies in his car and comes back", 28.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1053.0f, ground));
                           line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       put(Ali, 1500, 0);
                       if (line::Me == Ali)
                       {
                           Hand.gas = between_ms(4000, 7000) ? 120 : 0;
                           if (at(7000))
                               line::server(14, line::Bytes() << 0.0f);
                           if (at(17000))
                               line::spawn_me(1130.0f, 1040.0f, ground, 0.0f);
                           if (between_ms(19000, 22000))
                               walk(1.57f);
                       }
                       else if (at(17060))
                       {
                           line::server(163, line::Bytes() << (uint16_t)Ali);
                           line::stream_player(Ali, 1130.0f, 1040.0f, ground, 0.0f);
                       }
                   }, {{16900.0, 17600.0}}, 400.0f});
    for (const bool slow : {false, true})
        all.push_back({slow ? "dies in his car, Bob takes it" : "dies beside Bob in the moving car", 30.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1020.0f, ground));
                               line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                           }
                           if (slow)
                               put(Ali, 1500, 0);
                           else
                               put(Bob, 1500, 0), put(Ali, 1800, 1);
                           if (line::Me == Ali && at(6000))
                               line::server(14, line::Bytes() << 0.0f);
                           if (line::Me != Bob)
                               return;
                           if (slow)
                               Hand.enter = at(11000);
                           Hand.gas = (slow ? between_ms(20000, 22000) : between_ms(3000, 10000)) ? 160 : 0;
                           if (line::Now > (slow ? 22000.0 : 10000.0))
                               stop_car();
                       }, {}, 400.0f});
    // Mati di atas kaki: cara jatuhnya dipilih GTA ikut sebabnya
    struct Death
    {
        const char *name;
        int cause;  // 0 letupan, 1 jatuh, 2 dilanggar, 3 lemas, 4 terbakar
    };
    static const Death deaths[] = {{"is killed by an explosion", 0}, {"falls to his death", 1}, {"is run over and killed by Bob", 2}, {"drowns", 3}, {"burns to death", 4}};
    for (const Death &d : deaths)
        all.push_back({d.name, 22.0f, [=] {
                           if (at(0))
                           {
                               if (d.cause == 3)
                                   meet(CVector(1500.0f, 1300.0f, 18.5f), CVector(1510.0f, 1310.0f, 18.5f));
                               else
                                   meet(CVector(1104.0f, 1043.0f, ground), CVector(d.cause == 4 ? 1116.0f : 1096.0f, d.cause == 4 ? 1043.0f : 1013.0f, ground));
                               if (d.cause == 2)
                                   line::stream_vehicle(car, MODEL_INFERNUS, 1104.0f, 1010.0f, FloorTop + 1.0f, 0.0f);
                           }
                           health(Ali, d.cause == 2 ? 5.0f : 20.0f);
                           if (d.cause == 0 && at(4000))
                               line::server(79, line::Bytes() << 1104.8f << 1041.5f << ground << (uint32_t)0 << 8.0f);
                           if (line::Me == Ali)
                           {
                               if (d.cause == 1 && at(4000))
                                   line::server(12, line::Bytes() << 1104.0f << 1043.0f << ground + 32.0f);
                               if (d.cause == 3)
                               {
                                   Hand.dive = at(4000);
                                   if (at(7000))
                                       FindPlayerPed(-1)->GetPlayerData()->m_fBreath = 0.0f;
                               }
                               return;
                           }
                           if (d.cause == 2)
                           {
                               put(Bob, 1000, 0);
                               Hand.gas = between_ms(3000, 7200) ? 255 : 0;
                               if (line::Now > 7200.0)
                                   stop_car();
                           }
                           if (d.cause == 4)
                           {
                               if (at(500))
                                   line::server(22, line::Bytes() << (uint32_t)18 << (uint32_t)5);
                               if (between_ms(900, 1200))
                                   walk(1.57f, 0.3f);
                               Hand.fire = between_ms(2500, 2900);
                           }
                       }, d.cause == 1 ? std::vector<std::pair<double, double>>{{3990.0, 4400.0}} : std::vector<std::pair<double, double>>{}, 400.0f, {0.8f, 5.0f}});
    all.push_back({"blows up with his car", 24.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1053.0f, ground));
                           line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       put(Ali, 1500, 0);
                       if (line::Me == Ali && at(4000))
                           line::server(147, line::Bytes() << car << 240.0f);
                   }, {}, 600.0f});
    for (const bool empty : {false, true})
        all.push_back({empty ? "shoots at an empty car" : "shoots at Bob's car", 26.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1100.0f, 1006.0f, ground), CVector(1104.0f, 1018.0f, ground));
                               line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 90.0f);
                           }
                           if (!empty)
                               put(Bob, 1500, 0);
                           if (line::Me != Ali)
                               return;
                           if (at(500))
                               line::server(22, line::Bytes() << (uint32_t)31 << (uint32_t)500);
                           Hand.aim = between_ms(3000, 20000);
                           if (Hand.aim)  // badan kereta, tayar belakang, kaca depan
                               aim_at(line::Now < 9000.0 ? CVector(1108.0f, 1015.0f, FloorTop + 0.9f) : line::Now < 14000.0 ? CVector(1109.4f, 1015.0f, FloorTop + 0.3f) : CVector(1107.0f, 1015.2f, FloorTop + 1.3f));
                           Hand.fire = between_ms(5000, 8000) || between_ms(11000, 13000) || between_ms(16000, 18000);
                       }, {}, 400.0f});
    for (const bool empty : {false, true})
        all.push_back({empty ? "blows a grenade up beside an empty car" : "blows a grenade up beside Bob's car", 20.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1108.0f, 1001.0f, ground), CVector(1104.0f, 1018.0f, ground));
                               line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 90.0f);
                           }
                           if (!empty)
                               put(Bob, 1500, 0);
                           health(Bob, 1000.0f);
                           if (line::Me != Ali)
                               return;
                           if (at(500))
                               line::server(22, line::Bytes() << (uint32_t)16 << (uint32_t)10);
                           Hand.fire = between_ms(3000, 3250);
                       }, {}, 400.0f});
    for (const bool empty : {false, true})
        all.push_back({empty ? "looks at an empty car on its roof" : "turns his car over and gets out", 26.0f, [=] {
                           if (at(0))
                           {
                               meet(CVector(1104.0f, 1013.0f, ground), CVector(1118.0f, 1023.0f, ground));
                               line::stream_vehicle(car, MODEL_INFERNUS, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                           }
                           if (!empty)
                               put(Ali, 1500, 0);
                           if (at(4000) && (empty || line::Me == Ali))
                               if (CVehicle *v = game::vehicle_of(car))
                               {
                                   v->SetPosition(CVector(1108.0f, 1016.0f, FloorTop + 1.1f));
                                   v->SetOrientation(0.0f, 3.1f, 0.0f);
                                   v->SetIsStatic(false);
                               }
                           if (line::Me == Ali && !empty)
                               Hand.enter = at(5500);
                       }, {}, 200.0f, {0.5f, 3.2f, 0.6f, 1.6f, 10.0f}});
    all.push_back({"crashes his helicopter", 26.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1124.0f, 1033.0f, ground), CVector(1134.0f, 1053.0f, ground));
                           make_wall(1120.0f, 1120.0f, FloorTop);
                           line::stream_vehicle(car, MODEL_POLMAV, 1120.0f, 1016.0f, FloorTop + 1.5f, 0.0f);
                       }
                       health(Ali, 1000.0f);
                       put(Ali, 1500, 0);
                       if (line::Me == Ali && line::Now < 9200.0)
                           guide(car, [=](float t) { return Way{CVector(1120.0f, 1016.0f + std::max(t - 2.0f, 0.0f) * 22.0f, FloorTop + 1.5f + std::min(t * 2.0f, 1.5f)), 0.0f, -0.1f, 0.0f}; }, 3000.0);
                   }, {{1000.0, 4000.0}}, 400.0f, {0.6f, 3.0f, 1.0f, 4.5f, 12.0f}});
    all.push_back({"shoots with two guns", 32.0f, [=] {
                       if (at(0))
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1108.0f, 1028.0f, ground));
                       if (at(300))  // SetPlayerSkillLevel: server beritahu semua orang
                           for (const uint32_t skill : {0u, 4u, 6u})
                               line::server(34, line::Bytes() << (uint16_t)Ali << skill << (uint16_t)999);
                       health(Bob, 1000.0f);
                       if (line::Me != Ali)
                           return;
                       const uint32_t guns[] = {22, 26, 28, 32};
                       for (int i = 0; i < 4; ++i)
                       {
                           const double t = 7500.0 * i;
                           if (at(t + 700))
                               line::server(22, line::Bytes() << guns[i] << (uint32_t)100);
                           if (at(t + 7400))
                               line::server(21, line::Bytes());
                           if (between_ms(t + 1500, t + 6500))
                           {
                               Hand.aim = true;
                               aim_at(CVector(1108.0f, 1028.0f, ground + 0.2f));
                           }
                           Hand.fire = Hand.fire || between_ms(t + 3500, t + 4500);
                           if (between_ms(t + 5000, t + 6200))
                               walk(FindPlayerPed(-1)->m_fCurrentHeading + 1.57f, 0.7f);
                       }
                   }, {}, 300.0f});
    for (const int style : {5, 6, 7, 15, 16})
        all.push_back({style == 5 ? "boxes" : style == 6 ? "fights with kung fu" : style == 7 ? "fights with his knees" : style == 15 ? "grabs and kicks" : "fights with his elbows", 20.0f, [=] {
                           if (at(0))
                               meet(CVector(1104.0f, 1013.0f, ground), CVector(1104.0f, 1013.9f, ground));
                           if (at(500))  // SetPlayerFightingStyle: semua orang diberitahu
                               line::server(89, line::Bytes() << (uint16_t)Ali << (uint8_t)style);
                           health(Bob, 1000.0f);
                           if (line::Me != Ali)
                               return;
                           for (const double t : {2000.0, 9000.0})
                               Hand.fire = Hand.fire || between_ms(t, t + 100) || between_ms(t + 600, t + 700) || between_ms(t + 1200, t + 1300);
                       }, {}, 400.0f});
    all.push_back({"drives a toy car", 24.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1112.0f, 1033.0f, ground));
                           line::stream_vehicle(car, MODEL_RCBANDIT, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       put(Ali, 1500, 0);
                       if (line::Me != Ali)
                           return;
                       Hand.gas = between_ms(4000, 9000) ? 160 : 0;
                       Hand.lr = between_ms(6000, 8000) ? 60 : 0;
                       if (line::Now > 9000.0)
                           stop_car();
                       if (at(16000))
                           line::server(71, line::Bytes());
                   }});
    all.push_back({"switches the siren of a police car", 22.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1104.0f, 1013.0f, ground), CVector(1124.0f, 1053.0f, ground));
                           line::stream_vehicle(car, MODEL_COPCARLA, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f);
                       }
                       put(Ali, 1500, 0);
                       if (line::Me == Bob)  // kereta tu keluar dari strim Bob dan balik semasa siren hidup
                       {
                           if (at(10000))
                               line::server(163, line::Bytes() << (uint16_t)Ali), line::server(165, line::Bytes() << car);
                           if (at(11000))
                               line::stream_vehicle(car, MODEL_COPCARLA, 1108.0f, 1016.0f, FloorTop + 1.0f, 0.0f), line::stream_player(Ali, 1108.0f, 1016.0f, ground, 0.0f);
                           return;
                       }
                       // butang hon GTA mengira lama ketukan dari susunan butang (tiada di sini): ketukan = siren bertukar
                       for (const double t : {4000.0, 7000.0, 15000.0, 18000.0})
                       {
                           Hand.horn = Hand.horn || between_ms(t, t + 60.0);
                           if (at(t + 60.0))
                               if (CVehicle *v = FindPlayerVehicle(-1, false))
                                   v->m_nVehicleFlags.bSirenOrAlarm = !v->m_nVehicleFlags.bSirenOrAlarm;
                       }
                   }, {{9900.0, 13000.0}}});
    all.push_back({"tows a car", 34.0f, [=] {
                       if (at(0))
                       {
                           meet(CVector(1150.0f, 1030.0f, ground), CVector(1170.0f, 1073.0f, ground));
                           line::stream_vehicle(car, MODEL_TOWTRUCK, 1154.0f, 1046.0f, FloorTop + 1.5f, 0.0f);
                           line::stream_vehicle(other_car, MODEL_INFERNUS, 1154.0f, 1039.6f, FloorTop + 1.0f, 0.0f);
                       }
                       put(Ali, 1500, 0);
                       if (line::Me != Ali)
                           return;
                       Hand.arm = between_ms(4000, 7000) ? -128 : between_ms(7500, 10000) ? 128 : between_ms(26000, 29000) ? -128 : 0;
                       Hand.brake = between_ms(5000, 6500) ? 60 : 0;
                       Hand.gas = between_ms(12000, 18000) ? 120 : 0;
                       if (line::Now > 18000.0)
                           stop_car();
                   }, {{1000.0, 3000.0}}});
}
