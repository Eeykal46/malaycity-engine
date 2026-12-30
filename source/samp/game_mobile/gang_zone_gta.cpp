// C++, source/samp/game_mobile/gang_zone_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S15a zon geng server (source/samp/core/gang_zones.h) atas gambar peta: radar dalam game dan peta menu jeda. Pintu #138 di
// awal CRadar::DrawRadarGangOverlay, tempat GTA sendiri lukis kawasan geng (perang geng tak wujud dalam SA-MP). Ruang radar
// dan skrin dikira fungsi CRadar yang sama macam DrawAreaOnRadar, pemotongan ikut teras, banyak zon satu panggilan lukis.
#include "mc_doors.h"

#include "mc_samp.h"
#include "../core/gang_zones.h"

#include "Code/FrontEnd/MobileMenu.h"
#include "Code/FrontEnd/Radar.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/RwStuff/handy.h"
#include "Code/Renderer/sprite2d.h"
#include "Code/skeleton/skeleton.h"

#include <algorithm>
#include <chrono>

namespace
{
constexpr int BatchZones = 64;
RwIm2DVertex Vertices[BatchZones * 8];
RwImVertexIndex Indices[BatchZones * 18];  // kipas 8 titik = 6 segi tiga
int VertexCount, IndexCount;

void flush()
{
    if (IndexCount)
        RwIm2DRenderIndexedPrimitive_BUGFIX(rwPRIMTYPETRILIST, Vertices, VertexCount, Indices, IndexCount);
    VertexCount = IndexCount = 0;
}

void add_polygon(CVector2D *screen, int count, const CRGBA &color)
{
    if (VertexCount + 8 > BatchZones * 8)
        flush();
    float texture[16] = {};
    CSprite2d::SetVertices(count, (float *)screen, texture, color);  // kedalaman sama macam petak radar GTA
    std::copy(CSprite2d::maVertices, CSprite2d::maVertices + count, Vertices + VertexCount);
    for (int i = 2; i < count; ++i)
    {
        Indices[IndexCount++] = (RwImVertexIndex)VertexCount;
        Indices[IndexCount++] = (RwImVertexIndex)(VertexCount + i - 1);
        Indices[IndexCount++] = (RwImVertexIndex)(VertexCount + i);
    }
    VertexCount += count;
}
}  // namespace

extern "C" int mc_samp_gang_zones(void)
{
    if (!mc_samp_active())
        return 0;
    // radar pudar bersama butang sentuh: zon ikut (petak radar GTA guna alfa yang sama)
    int alpha = 255;
    if (!gMobileMenu.IsActive())
    {
        CWidget *radar = CTouchInterface::GetWidget(CTouchInterface::WIDGET_RADAR);
        alpha = radar ? radar->GetAlpha() : 0;
    }
    if (mcsamp::gang_zones().empty() || alpha <= 0)
        return 1;

    const uint32_t now = (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::steady_clock::now().time_since_epoch())
                             .count();
    const bool flash = mcsamp::gang_zones_flash_on(now);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    for (const auto &it : mcsamp::gang_zones())
    {
        const mcsamp::GangZone &z = it.second;
        const uint32_t rgba = flash ? z.flash : z.color;
        const CVector2D world[4] = {CVector2D(z.x0, z.y0), CVector2D(z.x1, z.y0), CVector2D(z.x1, z.y1), CVector2D(z.x0, z.y1)};
        float corner[4][2], polygon[8][2];
        for (int i = 0; i < 4; ++i)
        {
            CVector2D p;
            CRadar::TransformRealWorldPointToRadarSpace(p, world[i]);
            corner[i][0] = p.x;
            corner[i][1] = p.y;
        }
        const int count = (rgba & 0xFF) ? mcsamp::clip_to_radar(corner, polygon) : 0;
        if (!count)
            continue;
        CVector2D screen[8];
        for (int i = 0; i < count; ++i)
        {
            CRadar::TransformRadarPointToScreenSpace(screen[i], CVector2D(polygon[i][0], polygon[i][1]));
            if (gMobileMenu.DisplayingMap)
                screen[i] *= HUD_MULT_Y;
        }
        add_polygon(screen, count, CRGBA((uint8)(rgba >> 24), (uint8)(rgba >> 16), (uint8)(rgba >> 8),
                                         (uint8)((rgba & 0xFF) * alpha / 255)));
    }
    flush();
    return 1;
}
