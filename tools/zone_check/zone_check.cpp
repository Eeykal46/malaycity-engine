// C++14, tools/zone_check/zone_check.cpp, Linux x86_64 (clang, header source GTA; bina + jalan: run.sh).
// Jambatan zon geng SEBENAR (source/samp/game_mobile/gang_zone_gta.cpp, pintu #138) dijalankan di mesin pembangun: beberapa
// fungsi GTA yang dia panggil (ruang radar, titik skrin, SetVertices, lukisan segi tiga) ditulis semula di sini macam
// source GTA, segi tiga diisi dalam gambar, lepas tu setiap piksel dibanding dengan rujukan (piksel -> kedudukan dunia ->
// zon yang mengandunginya, ikut turutan id). Cara ni boleh ditiru untuk jambatan lain yang kecil.
//
//   zone_check                 4 babak rawak (radar berpusing, radar pudar, zon sebesar dunia, 1024 zon pada peta jeda)
//   zone_check <out.ppm>       juga simpan gambar babak pertama
//
// Keluar 1 kalau lebih 0.1% piksel berwarna berbeza.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>
#include <vector>

#define private public  // medan CWidget + CTouchInterface
#define protected public
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/FrontEnd/Radar.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/RwStuff/handy.h"
#include "Code/Renderer/sprite2d.h"
#include "Code/skeleton/skeleton.h"
#undef private
#undef protected

#include "../../source/samp/core/gang_zones.h"

// ---- ganti GTA + platform
RsGlobalType RsGlobal;
alignas(16) char MenuStorage[sizeof(MobileMenu)] asm("gMobileMenu");
alignas(16) char RadarWidget[sizeof(CWidget)];
CWidget *CTouchInterface::m_pWidgets[sizeof(CTouchInterface::m_pWidgets) / sizeof(CTouchInterface::m_pWidgets[0])];
RwIm2DVertex CSprite2d::maVertices[8];
float CSprite2d::RecipNearClip = 1.0f, CSprite2d::NearScreenZ = 0.0f;

CRGBA::CRGBA(uint8 r, uint8 g, uint8 b, uint8 a)
{
    red = r;
    green = g;
    blue = b;
    alpha = a;
}

extern "C" int mc_samp_active(void)
{
    return 1;
}
extern "C" void mc_samp_log(const char *, ...)
{
}
extern "C" int mc_samp_gang_zones(void);

namespace
{
constexpr float Margin = 20.0f;  // petak radar dalam gambar

struct Scene
{
    const char *name;
    bool map;
    int width, height;
    float heading, range, x, y;  // darjah, meter, pusat radar
    int alpha;                    // alfa widget radar
};

Scene View;
float Sine, Cosine;
std::vector<float> Image;
int DrawCalls;

void blend(int x, int y, uint32_t rgb, float a)
{
    float *p = &Image[((size_t)y * View.width + x) * 3];
    for (int i = 0; i < 3; i++)
        p[i] = (float)(rgb >> (16 - 8 * i) & 255) * a + p[i] * (1.0f - a);
}

// segi tiga dengan peraturan tepi atas-kiri GPU: dua segi tiga bersebelahan tak bertindih
void fill(const RwIm2DVertex &a, RwIm2DVertex b, RwIm2DVertex c)
{
    if ((b.x - a.x) * (c.y - a.y) < (c.x - a.x) * (b.y - a.y))
        std::swap(b, c);
    const RwIm2DVertex *const v[3] = {&a, &b, &c};
    const int x0 = std::max(0, (int)std::floor(std::min({a.x, b.x, c.x}))), y0 = std::max(0, (int)std::floor(std::min({a.y, b.y, c.y})));
    const int x1 = std::min(View.width, (int)std::ceil(std::max({a.x, b.x, c.x})));
    const int y1 = std::min(View.height, (int)std::ceil(std::max({a.y, b.y, c.y})));
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            bool inside = true;
            for (int i = 0; i < 3; i++)
            {
                const RwIm2DVertex &p = *v[i], &q = *v[(i + 1) % 3];
                const double side = ((double)q.x - p.x) * (y + 0.5 - p.y) - ((double)q.y - p.y) * (x + 0.5 - p.x);
                inside = inside && (side > 0.0 || (side == 0.0 && ((p.y == q.y && q.x > p.x) || q.y < p.y)));
            }
            if (inside)
                blend(x, y, (uint32_t)a.r << 16 | (uint32_t)a.g << 8 | a.b, a.a / 255.0f);
        }
}

// Rujukan: piksel -> ruang radar -> dunia
void draw_reference()
{
    const float alpha = View.map ? 1.0f : (float)View.alpha / 255.0f;
    for (int y = 0; y < View.height; y++)
        for (int x = 0; x < View.width; x++)
        {
            double rx, ry;
            if (View.map)
            {
                rx = ((x + 0.5) / HUD_MULT_Y - gMobileMenu.MAP_OFFSET_X) / gMobileMenu.NEW_MAP_SCALE;
                ry = (gMobileMenu.MAP_OFFSET_Y - (y + 0.5) / HUD_MULT_Y) / gMobileMenu.NEW_MAP_SCALE;
            }
            else
            {
                rx = (x + 0.5 - View.width * 0.5) / (View.width * 0.5 - Margin);
                ry = (View.height * 0.5 - y - 0.5) / (View.height * 0.5 - Margin);
            }
            if (std::fabs(rx) > 1.0 || std::fabs(ry) > 1.0)
                continue;
            const double wx = (Cosine * rx - Sine * ry) * View.range + View.x, wy = (Sine * rx + Cosine * ry) * View.range + View.y;
            for (const auto &it : mcsamp::gang_zones())
            {
                const mcsamp::GangZone &z = it.second;
                if (wx >= z.x0 && wx <= z.x1 && wy >= z.y0 && wy <= z.y1)
                    blend(x, y, z.color >> 8, (float)(int)((float)(z.color & 255) * alpha) / 255.0f);
            }
        }
}

bool run(const Scene &scene, const std::vector<mcsamp::GangZone> &zones, const char *picture)
{
    View = scene;
    Sine = std::sin(scene.heading / 57.29578f);
    Cosine = std::cos(scene.heading / 57.29578f);
    RsGlobal.screenWidth = scene.width;
    RsGlobal.screenHeight = scene.height;
    CWidget *const radar = (CWidget *)RadarWidget;
    CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_RADAR] = radar;
    radar->m_Color.alpha = (uint8)scene.alpha;
    radar->m_RectScreen = CRect(Margin, Margin, scene.width - Margin, scene.height - Margin);
    gMobileMenu.DisplayingMap = scene.map;
    gMobileMenu.pendingScreen = scene.map ? (decltype(gMobileMenu.pendingScreen))RadarWidget : NULL;  // IsActive()
    gMobileMenu.MAP_OFFSET_X = scene.width * 0.5f / HUD_MULT_Y;
    gMobileMenu.MAP_OFFSET_Y = DEFAULT_HUD_HEIGHT * 0.5f;
    gMobileMenu.NEW_MAP_SCALE = 210.0f;
    auto &pool = const_cast<std::map<uint16_t, mcsamp::GangZone> &>(mcsamp::gang_zones());
    pool.clear();
    for (const mcsamp::GangZone &z : zones)
        pool[(uint16_t)pool.size()] = z;

    Image.assign((size_t)scene.width * scene.height * 3, 40.0f);
    DrawCalls = 0;
    const int drawn = mc_samp_gang_zones();
    std::vector<float> bridge(Image.size(), 40.0f);
    bridge.swap(Image);
    if (picture)
        if (FILE *f = fopen(picture, "wb"))
        {
            fprintf(f, "P6\n%d %d\n255\n", scene.width, scene.height);
            for (float v : bridge)
                fputc((int)(v + 0.5f), f);
            fclose(f);
        }
    draw_reference();
    size_t colored = 0, different = 0;
    for (size_t i = 0; i < Image.size(); i += 3)
    {
        float change = 0.0f, error = 0.0f;
        for (int k = 0; k < 3; k++)
        {
            change = std::max(change, std::fabs(Image[i + k] - 40.0f));
            error = std::max(error, std::fabs(Image[i + k] - bridge[i + k]));
        }
        colored += change > 0.0f || error > 0.0f;
        different += error > 2.0f;
    }
    const bool ok = drawn == 1 && colored > 0 && different * 1000 <= colored && DrawCalls <= (int)zones.size() / 64 + 1;
    printf("%s %s: %u zones, %d draw calls, %u of %u coloured pixels differ\n", ok ? "PASS" : "FAIL", scene.name,
           (unsigned)zones.size(), DrawCalls, (unsigned)different, (unsigned)colored);
    return ok;
}

std::vector<mcsamp::GangZone> random_zones(std::mt19937 &rng, int count, float x, float y, float spread, float largest)
{
    static const uint32_t alphas[4] = {0x40, 0x80, 0xAA, 0xFF};
    auto random = [&rng](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };
    std::vector<mcsamp::GangZone> out;
    for (int i = 0; i < count; i++)
    {
        mcsamp::GangZone z;
        z.x0 = x + random(-spread, spread);
        z.y0 = y + random(-spread, spread);
        z.x1 = z.x0 + random(5.0f, largest);
        z.y1 = z.y0 + random(5.0f, largest);
        z.color = z.flash = (uint32_t)rng() << 8 | alphas[rng() & 3];
        out.push_back(z);
    }
    return out;
}
}  // namespace

// ---- fungsi GTA yang jambatan panggil (Radar.cpp 1187 + 1213, sprite2d.cpp 454, handy.cpp 639)
void CRadar::TransformRealWorldPointToRadarSpace(CVector2D &radarPt, const CVector2D &worldPt)
{
    const float x = (worldPt.x - View.x) / View.range, y = (worldPt.y - View.y) / View.range;
    radarPt.x = Cosine * x + Sine * y;
    radarPt.y = -Sine * x + Cosine * y;
}

void CRadar::TransformRadarPointToScreenSpace(CVector2D &screenPt, const CVector2D &radarPt)
{
    if (gMobileMenu.DisplayingMap)
    {
        screenPt.x = gMobileMenu.MAP_OFFSET_X + radarPt.x * gMobileMenu.NEW_MAP_SCALE;
        screenPt.y = gMobileMenu.MAP_OFFSET_Y - radarPt.y * gMobileMenu.NEW_MAP_SCALE;
        return;
    }
    screenPt.x = View.width * 0.5f + radarPt.x * (View.width * 0.5f - Margin);
    screenPt.y = View.height * 0.5f - radarPt.y * (View.height * 0.5f - Margin);
}

void CSprite2d::SetVertices(int32 number, float *pVert, float *, const CRGBA &rgba)
{
    for (int32 i = 0; i < number; i++)
    {
        RwIm2DVertexSetScreenX(&maVertices[i], pVert[i * 2]);
        RwIm2DVertexSetScreenY(&maVertices[i], pVert[i * 2 + 1]);
        RwIm2DVertexSetIntRGBA(&maVertices[i], rgba.red, rgba.green, rgba.blue, rgba.alpha);
    }
}

RwBool RwRenderStateSet(RwRenderState, void *)
{
    return TRUE;
}

RwBool RwIm2DRenderIndexedPrimitive_BUGFIX(RwPrimitiveType type, RwIm2DVertex *vertices, RwInt32 count, RwImVertexIndex *indices,
                                           RwInt32 index_count)
{
    DrawCalls++;
    for (int i = 0; i + 2 < index_count; i += 3)
    {
        if (type != rwPRIMTYPETRILIST || indices[i] >= count || indices[i + 1] >= count || indices[i + 2] >= count)
        {
            printf("FAIL bad triangle: index out of %d vertices\n", (int)count);
            exit(1);
        }
        fill(vertices[indices[i]], vertices[indices[i + 1]], vertices[indices[i + 2]]);
    }
    return TRUE;
}

int main(int argc, char **argv)
{
    std::mt19937 rng(15);
    mcsamp::GangZone world, small;
    world.x0 = world.y0 = -90000.0f;
    world.x1 = world.y1 = 90000.0f;
    world.color = world.flash = 0xFF000080;
    small.x0 = small.y0 = -10.0f;
    small.x1 = small.y1 = 10.0f;
    small.color = small.flash = 0x00FF00FF;
    int failed = 0;
    failed += !run({"turned radar", false, 500, 500, 37.0f, 180.0f, 2495.0f, -1687.0f, 255},
                   random_zones(rng, 1000, 2495.0f, -1687.0f, 600.0f, 120.0f), argc > 1 ? argv[1] : nullptr);
    failed += !run({"fading radar, large zones", false, 500, 500, 211.5f, 350.0f, -1000.0f, 900.0f, 120},
                   random_zones(rng, 400, -1000.0f, 900.0f, 900.0f, 700.0f), nullptr);
    failed += !run({"zone as large as the world", false, 500, 500, 90.0f, 200.0f, 0.0f, 0.0f, 255}, {world, small}, nullptr);
    failed += !run({"pause menu map, radar hidden", true, 1266, 585, 0.0f, 2990.0f, 0.0f, 0.0f, 0},
                   random_zones(rng, 1024, 0.0f, 0.0f, 3200.0f, 500.0f), nullptr);
    printf("%d checks failed\n", failed);
    return failed != 0;
}
