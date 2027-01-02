// C++, tools/gta_harness/two_phones_random.h, Linux x86_64. Permainan rawak two_phones.cpp: Ali dan Bob masing-masing berbuat apa sahaja
// (jalan, lompat, duduk, tembak, tumbuk, naik turun dua kereta, memandu, menembak dari kereta, minum, tinggalkan app ...) dan server
// mencelah. Tiada skrip boleh meneka semua gabungan; di sini dicari yang membuat seorang nampak perkara yang salah berpanjangan.
//   two_phones random [benih pertama] [bilangan] [ms: garis masa benih pertama]
#pragma once
#include <random>

namespace randomly
{
constexpr float Seconds = 60.0f, Calm = 47000.0f;  // selepas Calm: dua-dua berhenti, keadaan akhir mesti sama
constexpr float Middle[2] = {1150.0f, 1090.0f};

struct Player
{
    std::mt19937 dice;
    const char *deed = "";
    double until = 0.0, since = 0.0;
    int kind = -1;
    float a = 0.0f, b = 0.0f;
    bool armed = false;
};
static Player Me;
static unsigned Seed;

static float roll(float lo, float hi)
{
    return lo + (hi - lo) * (float)(Me.dice() % 10000) / 10000.0f;
}
static void begin(const char *deed, float ms)
{
    Me.deed = deed;
    Me.since = line::Now;
    Me.until = line::Now + ms;
    Me.a = roll(-3.14f, 3.14f);
    Me.b = roll(0.0f, 1.0f);
    note(deed);
}
static bool first()  // frame pertama perbuatan ni
{
    return Me.since == line::Now;
}
static bool is(const char *deed)
{
    return !strcmp(Me.deed, deed);
}
static CVehicle *nearest(float limit)
{
    CVehicle *best = NULL;
    for (uint16_t id = 1; id <= 2; ++id)
        if (CVehicle *v = game::vehicle_of(id))
            if ((v->GetPosition() - FindPlayerPed(-1)->GetPosition()).Magnitude() < limit)
                best = v, limit = (v->GetPosition() - FindPlayerPed(-1)->GetPosition()).Magnitude();
    return best;
}

static void choose()
{
    static const char *const OnFoot[] = {"walk", "run", "run", "sprint", "jump", "stand", "crouch", "crouch walk", "shoot", "shoot", "tap fire", "punch", "drive", "drive", "ride", "ride",
                                         "new gun", "other gun", "drink", "phone", "hands up", "moved", "app left", "walk to him"};
    static const char *const Driving[] = {"gas", "gas", "gas", "brake", "reverse", "slide", "shoot left", "shoot right", "horn", "get out", "get out", "jump out", "removed", "app left", "wait"};
    static const char *const Riding[] = {"wait", "shoot from the seat", "shoot from the seat", "get out", "get out", "removed", "app left"};
    const CPlayerPed *p = FindPlayerPed(-1);
    const bool inside = p->m_nPedFlags.bInVehicle && p->m_pMyVehicle;
    const char *deed = !inside                              ? OnFoot[Me.dice() % (sizeof(OnFoot) / sizeof(*OnFoot))]
                       : p->m_pMyVehicle->pDriver == p ? Driving[Me.dice() % (sizeof(Driving) / sizeof(*Driving))]
                                                            : Riding[Me.dice() % (sizeof(Riding) / sizeof(*Riding))];
    if (p->m_nPedFlags.bIsDucking && (!strcmp(deed, "drive") || !strcmp(deed, "ride")))
        deed = "crouch";  // bangun dulu: berjalan sambil duduk tiada animasi di sini, dia tak akan sampai ke pintu
    float ms = roll(800.0f, 3000.0f);
    if (!strcmp(deed, "drive") || !strcmp(deed, "ride"))
        ms = 7000.0f;  // sampai duduk (di bawah)
    if (!strcmp(deed, "get out") || !strcmp(deed, "jump out") || !strcmp(deed, "removed"))
        ms = 3500.0f;
    if (!strcmp(deed, "tap fire") || !strcmp(deed, "jump") || !strcmp(deed, "new gun") || !strcmp(deed, "other gun"))
        ms = 900.0f;
    begin(deed, ms);
}

// arah ke tengah kalau sudah hampir ke tepi lantai
static bool astray(const CVector &at)
{
    return std::fabs(at.x - Middle[0]) > 90.0f || std::fabs(at.y - Middle[1]) > 60.0f;
}
static float homewards(const CVector &at)
{
    return std::atan2(-(Middle[0] - at.x), Middle[1] - at.y);
}

static void act()
{
    CPlayerPed *p = FindPlayerPed(-1);
    CPed *other = body_of(1 - line::Me);
    CVehicle *v = p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
    const bool driver = v && v->pDriver == p;
    const float speed = v ? DotProduct(v->m_vecMoveSpeed, v->GetMatrix().GetForward()) : 0.0f;
    const float way = astray(p->GetPosition()) ? homewards(p->GetPosition()) : Me.a;
    const double t = line::Now - Me.since;
    if (!v)
    {
        if (is("walk"))
            walk(way, 0.45f);
        else if (is("run") || is("jump"))
            walk(way);
        else if (is("sprint"))
            walk(way), Hand.sprint = std::fmod(line::Now, 300.0) < 150.0;
        else if (is("walk to him") && other && (other->GetPosition() - p->GetPosition()).Magnitude() > 2.0f)
            walk_to(other->GetPosition());
        else if (is("crouch walk") && t > 300.0)
            walk(way, 0.6f);
        Hand.jump = is("jump") && t > 300.0 && t < 330.0;
        Hand.crouch = first() && (is("crouch") || is("crouch walk"));
        if (is("shoot") && Me.armed && other)
        {
            Hand.aim = line::Now < Me.until - 300.0;
            if (Hand.aim)
                aim_at(other->GetPosition() + CVector(0.0f, 0.0f, 0.3f));
            Hand.fire = t > 700.0 && std::fmod(t, 700.0) < 100.0 + 500.0 * Me.b && Hand.aim;
        }
        Hand.fire = Hand.fire || (is("tap fire") && t < 60.0) || (is("punch") && std::fmod(t, 700.0) < 80.0);
        if (is("punch") && first())
            line::server(67, line::Bytes() << (uint32_t)0);  // SetPlayerArmedWeapon tangan
        if ((is("drive") || is("ride")) && first() && nearest(25.0f))
        {
            if (is("drive"))
                Hand.enter = nearest(8.0f) != NULL;
            else
                game::local_enter_as_passenger(game::vehicle_id_of(nearest(25.0f)));
        }
        if (is("drink") && first())
            line::server(88, line::Bytes() << (uint8_t)20);
        if (is("phone") && first())
            line::server(88, line::Bytes() << (uint8_t)11);
        if (is("hands up") && first())
            line::server(88, line::Bytes() << (uint8_t)10);
        if (is("moved") && first())
            line::server(12, line::Bytes() << Middle[0] + 40.0f * std::sin(Me.a) << Middle[1] + 40.0f * std::cos(Me.a) << 21.0f);
        if (is("new gun") && first())
        {
            static const uint32_t Guns[] = {22, 24, 25, 28, 29, 30, 31, 4, 5};
            line::server(22, line::Bytes() << Guns[(int)(Me.b * 8.99f)] << (uint32_t)300);
            Me.armed = true;
        }
        if (is("other gun") && first())
        {
            for (int slot = (int)(Me.b * 7.0f), i = 0; i < 8; ++i)
            {
                const CWeapon &w = p->m_WeaponSlots[(slot + i) % 8];
                if (w.m_eWeaponType != WEAPONTYPE_UNARMED && w.m_nAmmoTotal > 0)
                {
                    line::server(67, line::Bytes() << (uint32_t)w.m_eWeaponType);
                    break;
                }
            }
        }
        if (line::Now + 20.0 >= Me.until && (is("drink") || is("phone") || is("hands up")))
            line::server(88, line::Bytes() << (uint8_t)(is("phone") ? 13 : 0));
        if (t > 200.0 && (is("get out") || is("removed") || is("jump out")) && t > 600.0)
            Me.until = line::Now;  // sudah di luar
    }
    else if (driver)
    {
        const float off = CGeneral::LimitRadianAngle(way - v->GetHeading());
        const int steer = astray(p->GetPosition()) ? (int)std::min(std::max(off * -150.0f, -128.0f), 127.0f) : (int)((Me.b - 0.5f) * 200.0f);
        const bool edge = astray(p->GetPosition());  // di hujung lantai: perlahan dan pusing balik, bukan jatuh dari dunia
        if (edge && std::fabs(speed) > 0.12f)
            stop_car();
        else if (is("gas"))
            Hand.gas = std::fabs(speed) < (edge ? 0.1f : 0.4f) ? 200 : 0, Hand.lr = steer;
        else if (is("reverse"))
            Hand.brake = 200, Hand.lr = steer;
        else if (is("slide"))
            Hand.hand = 255, Hand.lr = steer;
        else if (is("shoot left"))
            Hand.shoot_left = true, Hand.gas = t < 700.0 ? 120 : 0;
        else if (is("shoot right"))
            Hand.shoot_right = true, Hand.gas = t < 700.0 ? 120 : 0;
        else if (is("horn"))
            Hand.horn = true;
        else if (!is("jump out"))
            stop_car();
        if (is("get out"))
            Hand.enter = std::fabs(speed) < 0.02f && t > 300.0 && std::fmod(t, 1500.0) < 40.0;
        if (is("jump out"))
            Hand.enter = t > 20.0 && std::fmod(t, 1500.0) < 40.0;
        if (is("drive") && t > 300.0)
            Me.until = line::Now;
    }
    else
    {
        if (is("shoot from the seat"))
        {
            if (first() || line::Now + 20.0 >= Me.until)
                mcsamp::key_press("h");
            Hand.fire = t > 600.0 && line::Now + 300.0 < Me.until;
        }
        if (is("get out"))
            Hand.enter = t > 200.0 && std::fmod(t, 1500.0) < 40.0;
        if (is("ride") && t > 300.0)
            Me.until = line::Now;
    }
    if (v && is("removed") && first())
        line::server(71, line::Bytes());
    Paused = is("app left");
}

static void script()
{
    const float ground = FloorTop + 1.0f;
    if (at(0))
    {
        Me = Player();
        Me.dice.seed(Seed * 2 + line::Me);
        FreeAim = true;
        meet(CVector(1144.0f, 1083.0f, ground), CVector(1154.0f, 1083.0f, ground));
        line::stream_vehicle(1, MODEL_INFERNUS, 1140.0f, 1090.0f, ground, 0.0f);
        line::stream_vehicle(2, MODEL_INFERNUS, 1158.0f, 1090.0f, ground, 90.0f);
        line::server(14, line::Bytes() << 1000.0f);
    }
    AfterPhysics = [](int ms) {  // tayar kereta tanpa pemandu: tiada geseran dalam ujian ni, ia meluncur keluar dari dunia
        for (uint16_t id = 1; id <= 2; ++id)
            if (CVehicle *v = game::vehicle_of(id))
                if (!v->pDriver)
                    v->SetMoveSpeed(std::pow(0.93f, ms / 20.0f) * v->m_vecMoveSpeed);
    };
    if (line::Now >= 5000.0 && (int)(line::Now / 5000.0) != (int)(Before / 5000.0))
        for (uint16_t id = 1; id <= 2; ++id)
            line::server(147, line::Bytes() << id << 1000.0f);  // kereta tak terbakar
    if (line::Now < 1500.0)
        return;
    if (line::Now >= Calm)
    {
        if (at(Calm))
        {
            begin("the end", 1e6f);
            line::server(88, line::Bytes() << (uint8_t)0);
        }
        stop_car();
        if (between_ms(Calm + 200.0, Calm + 240.0) && FindPlayerPed(-1)->m_nPedFlags.bIsDucking)
            Hand.crouch = true;
        return;
    }
    if (line::Now >= Me.until)
        choose();
    act();
}

static void deeds_before(double when)
{
    for (int who = 0; who < 2; ++who)
    {
        const Deeds &d = Shared->deeds[who];
        int last = 0;
        while (last < d.count && d.all[last].t <= when + 300.0)
            ++last;
        printf("       %s:", who ? "Bob" : "Ali");
        for (int i = std::max(last - (Table ? 60 : 7), 0); i < last; ++i)
            printf(" %.1f %s,", d.all[i].t / 1000.0, d.all[i].what);
        printf("\n");
    }
}

// Sync 207 bawa satu aksi khas sahaja: masa duduk atau naik kenderaan, botol di tangannya tak sampai kepada orang lain (PC sama)
static bool hidden(const Body &b)
{
    return b.ducks || b.enters || b.exits;
}
// Angkat tangan / bertelefon: task tumbuknya tersimpan di telefonnya sendiri, tapi tak nampak
static bool busy(const Body &b)
{
    for (size_t k = 0; k < sizeof(Specials) / sizeof(*Specials); ++k)
        if ((b.special >> k & 1) && (Specials[k].action == 10 || Specials[k].action == 11))
            return true;
    return false;
}

static int judge(const Run &run)
{
    const float lag = run.net.lag, slack = 700.0f + run.net.stall;
    int bad = 0;
    for (int who = 0; who < 2; ++who)
        for (int i = 0; i < Shared->film[who].count.load(); ++i)
            for (int k = 0; k < 2; ++k)
            {
                const View &v = Shared->film[who].views[i];
                if ((v.body[k].there && v.body[k].z < FloorTop - 5.0f) || (v.car[k].there && v.car[k].z < FloorTop - 5.0f))
                    return 0;  // terkeluar dari lantai ujian (keretanya meluncur melepasi tepi): selepas tu tiada apa yang bermakna
            }
    const auto tell = [&](double when, const char *format, auto... values) {
        printf("FAIL random game %u, %s, %d / %d FPS: ", Seed, run.net.name, 1000 / run.ali, 1000 / run.bob);
        printf(format, values...);
        printf("\n");
        deeds_before(when);
        ++bad;
    };
    for (int who = 0; who < 2; ++who)
    {
        const int eye = 1 - who;
        const auto state = [&](const char *name, float allowed, const std::function<int(const Body &)> &value, bool entering_counts = true, double after_pause = 0.0) {
            const Film &g = Shared->film[who];
            const Stretch s = longest(eye, [&](const View &v) {
                if (!v.body[who].there)
                    return false;
                if (busy(v.body[who]) && !strcmp(name, "weapon"))
                    return false;  // telefon masih di tangannya: GTA memegang senjata selepas animasi menyimpannya habis
                const int seen = value(v.body[who]);
                int k = 0;
                view_at(who, v.t - lag + 200.0, &k);
                if (v.t - lag - g.views[k].t > 100.0)
                    return false;  // app dia di latar: permainannya sendiri terhenti di tengah-tengah
                if (g.views[k].body[who].down)
                    return false;  // kekuncinya masih dihantar tapi GTA di telefonnya tak mengikutnya (PC sama)
                if (!entering_counts && (g.views[k].body[who].enters || g.views[k].body[who].exits))
                    return false;  // dia masih di pintu keretanya; di sini animasi naik / turun sudah habis
                bool same = value(g.views[k].body[who]) == seen;
                for (--k; k >= 0 && g.views[k].t >= v.t - lag - slack && !same; --k)
                    same = value(g.views[k].body[who]) == seen;
                return !same;
            }, after_pause);
            if (s.ms > allowed + 2.0f * run.net.stall)
                tell(s.at, "%s's %s stays wrong on %s's phone for %.0f ms from %.0f", Names[who], name, Names[eye], s.ms, s.at);
        };
        state("seat", 1700.0f, [](const Body &b) { return b.vehicle * 16 + b.seat; }, false);
        state("weapon", 1700.0f, [](const Body &b) { return b.vehicle >= 0 || b.exits ? 0 : (int)b.weapon; }, false);  // tak nampak dari luar kereta
        state("aiming", 1200.0f, [](const Body &b) { return b.enters || b.exits ? 0 : (int)b.aims; });  // task senjatanya masih ada semasa dia naik, tetapi tangannya di pintu
        state("crouching", 1200.0f, [](const Body &b) { return (int)b.ducks; });
        state("bottle", 1500.0f, [](const Body &b) { return hidden(b) ? 0 : (int)b.holds; });
        state("fighting", 4000.0f, [](const Body &b) { return busy(b) || b.vehicle >= 0 || b.enters || b.exits ? 0 : (int)b.fights; }, true, 5000.0);  // tumbukan semasa latar dimain sekarang
        for (size_t k = 0; k < sizeof(Specials) / sizeof(*Specials); ++k)
            // telefon: animasi mengangkat mesti habis dulu, kemudian animasi menyimpan; SetPlayerPos di telefonnya sendiri memotong semuanya
            state(Specials[k].name, Specials[k].action == 11 ? 3700.0f : 1500.0f, [k](const Body &b) { return hidden(b) ? 0 : (int)(b.special >> k & 1); });
        double wrong_at = 0.0;
        std::string plays;
        const float wrong = looks_stuck(who, eye, lag, run.net.stall, wrong_at, plays);
        if (wrong > 4000.0f + 2.0f * run.net.stall)
            tell(wrong_at, "%s plays another animation on %s's phone for %.0f ms from %.0f: %s", Names[who], Names[eye], wrong, wrong_at, plays.c_str());
        const Stretch apart = longest(eye, [&](const View &v) {
            const Body &real = view_at(who, v.t - lag).body[who], &seen = v.body[who];
            if (seen.seat > 0)
                return false;  // penumpang: di telefonnya kereta pemandu sudah lewat sekali, dan app di latar = kereta berjalan tanpa dia
            return seen.there && (CVector(real.x, real.y, real.z) - CVector(seen.x, seen.y, seen.z)).Magnitude() > (run.net.stall >= 500 ? 6.0f : 3.0f);
        });
        if (apart.ms > 1500.0f + 2.0f * run.net.stall)
            tell(apart.at, "%s is in the wrong place on %s's phone for %.0f ms from %.0f", Names[who], Names[eye], apart.ms, apart.at);
        const Stretch turned = longest(eye, [&](const View &v) {
            const auto free = [](const Body &b) { return b.there && b.vehicle < 0 && !b.enters && !b.exits; };
            const Film &g = Shared->film[who];
            const Body &seen = v.body[who];
            int k = 0;
            view_at(who, v.t - lag + 100.0, &k);
            if (!free(seen) || v.t - lag - g.views[k].t > 100.0)  // app dia di latar
                return false;
            for (; k >= 0 && g.views[k].t >= v.t - lag - slack; --k)
                if (!free(g.views[k].body[who]) || degrees_between(g.views[k].body[who].at, seen.at) < 30.0f)
                    return false;
            return true;
        });
        if (turned.ms > 900.0f + 2.0f * run.net.stall)
            tell(turned.at, "%s faces another way on %s's phone for %.0f ms from %.0f", Names[who], Names[eye], turned.ms, turned.at);
        int real = Shared->film[who].views[Shared->film[who].count - 1].body[who].shots;
        const int seen = Shared->film[eye].views[Shared->film[eye].count - 1].body[who].shots;
        for (int i = 1; i < Shared->film[eye].count.load(); ++i)
        {
            const double before = Shared->film[eye].views[i - 1].t, now = Shared->film[eye].views[i].t;
            if (now - before > 200.0)  // app orang yang melihat di latar: dia tak nampak tembakan masa tu
                real -= view_at(who, now - lag).body[who].shots - view_at(who, before - lag).body[who].shots;
        }
        if (std::abs(real - seen) > 8 + real / 3)
            tell(1e9, "%s fired %d shots, %s saw %d", Names[who], real, Names[eye], seen);
    }
    own_orders(run, [&](double when, const std::string &text) { tell(when, "%s", text.c_str()); });
    const View &a = Shared->film[Ali].views[Shared->film[Ali].count - 1], &b = Shared->film[Bob].views[Shared->film[Bob].count - 1];
    if (const char *wish = getenv("LOOKS_CARS"))  // "<dari ms> <sampai ms>": di mana kereta di kedua-dua telefon
        for (double t = atof(wish), to = strchr(wish, ' ') ? atof(strchr(wish, ' ')) : 1e9; t < std::min(to, std::min(a.t, b.t)); t += 200.0)
            for (int i = 0; i < 2; ++i)
            {
                const Car &p = view_at(Ali, t).car[i], &q = view_at(Bob, t).car[i];
                printf("CAR %d at %.0f: Ali %.2f %.2f %.2f driver %d | Bob %.2f %.2f %.2f driver %d | %.2f m, %.0f degrees\n", i + 1, t, p.x, p.y, p.z, p.driver, q.x, q.y, q.z, q.driver,
                       (CVector(p.x, p.y, p.z) - CVector(q.x, q.y, q.z)).Magnitude(), degrees_between(p.at, q.at));
            }
    bool getting_in = false;
    for (int who = 0; who < 2; ++who)
    {
        const Body &p = a.body[who], &q = b.body[who];
        const float gap = (CVector(p.x, p.y, p.z) - CVector(q.x, q.y, q.z)).Magnitude();
        if (Shared->film[who].views[Shared->film[who].count - 1].body[who].enters)
        {
            getting_in = true;  // masih di pintu kereta (dihalang orang sampai hujung ujian): keadaannya belum berakhir
            continue;
        }
        if (gap > 0.5f || (p.vehicle < 0 && std::fabs(p.z - q.z) > 0.15f) || p.vehicle != q.vehicle || p.seat != q.seat || (p.vehicle < 0 && p.weapon != q.weapon) || p.ducks != q.ducks || p.aims != q.aims || p.special != q.special)
            tell(1e9, "in the end %s: %.2f m apart (%.2f m in height), vehicle %d.%d / %d.%d, weapon %d / %d, ducks %d / %d, aims %d / %d, special %x / %x", Names[who], gap, p.z - q.z, p.vehicle, p.seat, q.vehicle, q.seat,
                 p.weapon, q.weapon, p.ducks, q.ducks, p.aims, q.aims, p.special, q.special);
    }
    for (int i = 0; i < 2; ++i)
    {
        const Car &p = a.car[i], &q = b.car[i];
        const float gap = (CVector(p.x, p.y, p.z) - CVector(q.x, q.y, q.z)).Magnitude();
        if (p.there != q.there || (p.driver != q.driver && !getting_in) || gap > 0.5f || degrees_between(p.at, q.at) > 12.0f)
            tell(1e9, "in the end car %d: %.2f m, %.0f degrees apart, driver %d / %d, there %d / %d", i + 1, gap, degrees_between(p.at, q.at), p.driver, q.driver, p.there, q.there);
    }
    return bad;
}
}  // namespace randomly
