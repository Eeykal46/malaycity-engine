// C++, source/samp/core/gizmo.cpp, semua platform (tiada kod GTA, tiada rangkaian)
// Matematik, atlas dan senarai lukisan gizmo edit objek gaya A (gizmo.h). Bentuk sama dengan SVG demo
// (tools/demo/demo_objedit.html): liputan piksel dikira dari jarak ke garis / lengkung (tepi licin, tiada GPU).
#include "gizmo.h"

#include "mc_samp.h"

#include "../vendor/stb/stb_truetype.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace mcsamp
{
namespace
{
constexpr float ReachMin = 81.0f, ReachMax = 128.0f;  // client lama 150 / 720; demo: di luar kotak 1.2 m
constexpr float HandleMin = 64.0f;                    // pemegang paling dekat dengan tengah
constexpr float HandleGap = 40.0f;                    // jarak paling dekat antara dua pemegang
constexpr float HandleHalf = 17.0f, HandleCut = 7.0f;
constexpr float TouchRadius = 24.0f;                  // client lama 44 / 720
constexpr float LineBack = 0.55f, LineOver = 1.22f;   // garis: belakang tengah .. lepas pemegang (x panjang)
constexpr float BracketArm = 16.0f, BracketThick = 3.0f, BracketGlow = 5.0f;
constexpr float Pi = 3.14159265f;

constexpr uint32_t AxisColour[3] = {0x9DB4FFFF, 0xFF9EB0FF, 0x7DFF8AFF};
constexpr uint32_t White = 0xFFFFFFFF, Red = 0xFF2E4DFF;
constexpr uint32_t BoxDark = 0x0A0408E0, BoxActive = 0xFF2E4DF0, Shadow = 0x00000073;

struct P2
{
    float x, y;
};

float length2(float x, float y)
{
    return std::sqrt(x * x + y * y);
}

float segment_distance(P2 p, P2 a, P2 b)
{
    const float dx = b.x - a.x, dy = b.y - a.y, n = dx * dx + dy * dy;
    float t = n > 0.0f ? ((p.x - a.x) * dx + (p.y - a.y) * dy) / n : 0.0f;
    t = std::max(0.0f, std::min(1.0f, t));
    return length2(p.x - a.x - dx * t, p.y - a.y - dy * t);
}

float polyline_distance(P2 p, const P2 *v, int n)
{
    float d = 1.0e9f;
    for (int i = 0; i + 1 < n; i++)
        d = std::min(d, segment_distance(p, v[i], v[i + 1]));
    return d;
}

// Lengkung dari sudut 0 ikut arah jam (y ke bawah) sampai end (radian)
float arc_distance(P2 p, P2 c, float r, float end)
{
    float a = std::atan2(p.y - c.y, p.x - c.x);
    if (a < 0.0f)
        a += 2.0f * Pi;
    if (a <= end)
        return std::fabs(length2(p.x - c.x, p.y - c.y) - r);
    return std::min(length2(p.x - c.x - r, p.y - c.y),
                    length2(p.x - c.x - r * std::cos(end), p.y - c.y - r * std::sin(end)));
}

// Jarak bertanda ke kotak sudut potong (kiri atas + kanan bawah); negatif = dalam
float cut_box_distance(P2 p)
{
    const float side = std::max(std::fabs(p.x), std::fabs(p.y)) - HandleHalf;
    const float corner = (std::fabs(p.x + p.y) - (2.0f * HandleHalf - HandleCut)) * 0.70710678f;
    return std::max(side, corner);
}

// Ikon SVG demo (viewBox 24 x 24), jarak dalam unit ikon
float icon_distance(EditMode m, P2 p)
{
    switch (m)
    {
    case EditMode::Move:
    {
        static const P2 Cross[4] = {{12, 3}, {12, 21}, {3, 12}, {21, 12}};
        static const P2 Heads[4][3] = {{{9, 6}, {12, 3}, {15, 6}},
                                       {{9, 18}, {12, 21}, {15, 18}},
                                       {{6, 9}, {3, 12}, {6, 15}},
                                       {{18, 9}, {21, 12}, {18, 15}}};
        float d = std::min(segment_distance(p, Cross[0], Cross[1]), segment_distance(p, Cross[2], Cross[3]));
        for (const P2(&h)[3] : Heads)
            d = std::min(d, polyline_distance(p, h, 3));
        return d;
    }
    case EditMode::Rotate:
    {
        static const P2 Tip[3] = {{20.4f, 3.2f}, {20.4f, 7.6f}, {16.0f, 7.6f}};
        const float end = 2.0f * Pi + std::atan2(6.1f - 12.0f, 17.4f - 12.0f);
        return std::min(arc_distance(p, {12.0f, 12.0f}, 8.0f, end), polyline_distance(p, Tip, 3));
    }
    default:
    {
        static const P2 Outer[5] = {{4, 4}, {20, 4}, {20, 20}, {4, 20}, {4, 4}};
        static const P2 Inner[3] = {{4, 13}, {11, 13}, {11, 20}};
        static const P2 Head[3] = {{13, 7}, {17, 7}, {17, 11}};
        return std::min(std::min(polyline_distance(p, Outer, 5), polyline_distance(p, Inner, 3)),
                        std::min(polyline_distance(p, Head, 3), segment_distance(p, {12, 12}, {17, 7})));
    }
    }
}

float clamp01(float v)
{
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

// Integral Gaussian (kabur) segi empat [a, b] di titik v
float blurred_span(float v, float a, float b, float sigma)
{
    const float k = 1.0f / (sigma * 1.41421356f);
    return 0.5f * (std::erf((b - v) * k) - std::erf((a - v) * k));
}

// Bucu "L" kiri atas (lengan 16, tebal 3) + cahaya drop-shadow(0 0 5px, 80%) sama #seBox lama mcui
float corner_alpha(P2 p, float scale)
{
    const float a = BracketArm, t = BracketThick, g = BracketGlow;
    const float across = std::max(-p.x, std::max(p.x - a, std::max(-p.y, p.y - t)));
    const float down = std::max(-p.x, std::max(p.x - t, std::max(-p.y, p.y - a)));
    const float solid = clamp01(0.5f - std::min(across, down) * scale);
    const float glow = blurred_span(p.x, 0, a, g) * blurred_span(p.y, 0, t, g) +
                       blurred_span(p.x, 0, t, g) * blurred_span(p.y, 0, a, g) -
                       blurred_span(p.x, 0, t, g) * blurred_span(p.y, 0, t, g);
    return 1.0f - (1.0f - solid) * (1.0f - 0.8f * clamp01(glow));
}

int next_pow2(int v)
{
    int p = 1;
    while (p < v)
        p <<= 1;
    return p;
}

// Huruf paksi Tektur Black 11 px demo, tengah x = 10, garis dasar y = 14 dari tengah pemegang (SVG text demo)
void draw_letter(std::vector<uint8_t> &out, int stride, int x, int y, int w, int h, char letter, float x0, float y0,
                 float scale)
{
    static std::vector<uint8_t> file;
    static stbtt_fontinfo font;
    static int state;  // 0 belum dimuat, 1 sedia, -1 tiada
    if (state == 0)
    {
        state = -1;
        size_t size = 0;
        void *bytes = mc_samp_platform_load_asset("mcui/f/tektur900y.ttf", &size);
        if (bytes && size > 12)
        {
            file.assign((const uint8_t *)bytes, (const uint8_t *)bytes + size);
            const int offset = stbtt_GetFontOffsetForIndex(file.data(), 0);
            if (offset >= 0 && stbtt_InitFont(&font, file.data(), offset))
                state = 1;
        }
        free(bytes);
        if (state < 0)
            mc_samp_log("object editor: axis letter font mcui/f/tektur900y.ttf not usable, handles have no letters");
    }
    if (state < 0)
        return;
    const float k = stbtt_ScaleForMappingEmToPixels(&font, 11.0f * scale);
    int advance = 0, bearing = 0;
    stbtt_GetCodepointHMetrics(&font, letter, &advance, &bearing);
    const float pen_x = (10.0f - x0) * scale - (float)advance * k * 0.5f, pen_y = (14.0f - y0) * scale;
    const float fx = pen_x - std::floor(pen_x), fy = pen_y - std::floor(pen_y);
    int bx0 = 0, by0 = 0, bx1 = 0, by1 = 0;
    stbtt_GetCodepointBitmapBoxSubpixel(&font, letter, k, k, fx, fy, &bx0, &by0, &bx1, &by1);
    const int gx = (int)std::floor(pen_x) + bx0, gy = (int)std::floor(pen_y) + by0, gw = bx1 - bx0, gh = by1 - by0;
    if (gx < 0 || gy < 0 || gw <= 0 || gh <= 0 || gx + gw > w || gy + gh > h)
        return;
    stbtt_MakeCodepointBitmapSubpixel(&font, &out[(size_t)(y + gy) * stride + x + gx], gw, gh, stride, k, k, fx, fy,
                                      letter);
}

void add_quad(GizmoDraw &out, const GizmoAtlas::Area &a, float cx, float cy, float scale, uint32_t rgba)
{
    GizmoQuad q;
    const float left = cx + a.x0 * scale, top = cy + a.y0 * scale;
    const float right = left + a.w * scale, bottom = top + a.h * scale;
    q.x[0] = q.x[2] = left;
    q.x[1] = q.x[3] = right;
    q.y[0] = q.y[1] = top;
    q.y[2] = q.y[3] = bottom;
    q.u[0] = q.u[2] = a.u0;
    q.u[1] = q.u[3] = a.u1;
    q.v[0] = q.v[1] = a.v0;
    q.v[2] = q.v[3] = a.v1;
    q.rgba = rgba;
    out.push_back(q);
}

// Garis bertepi licin: dua separuh, tekstur profil 1 texel = 1 piksel (baris 0 alfa 0, baris lain penuh), jadi alfa di
// jarak d dari tengah = setengah lebar + 0.5 - d
void add_line(GizmoDraw &out, const GizmoAtlas &a, float ax, float ay, float bx, float by, float width, uint32_t rgba)
{
    const float dx = bx - ax, dy = by - ay, n = length2(dx, dy);
    if (n < 0.01f)
        return;
    const float half = width * 0.5f, edge = half + 0.5f;
    const float nx = -dy / n * edge, ny = dx / n * edge;
    const GizmoAtlas::Area &l = a.area(GizmoAtlas::Line);
    const float u = (l.u0 + l.u1) * 0.5f, texel = 1.0f / (float)a.height();
    const float v_edge = l.v0 + 0.5f * texel, v_middle = l.v0 + (0.5f + edge) * texel;
    for (int side = -1; side <= 1; side += 2)
    {
        GizmoQuad q;
        q.x[0] = ax + nx * (float)side;
        q.y[0] = ay + ny * (float)side;
        q.x[1] = bx + nx * (float)side;
        q.y[1] = by + ny * (float)side;
        q.x[2] = ax;
        q.y[2] = ay;
        q.x[3] = bx;
        q.y[3] = by;
        for (int i = 0; i < 4; i++)
        {
            q.u[i] = u;
            q.v[i] = i < 2 ? v_edge : v_middle;
        }
        q.rgba = rgba;
        out.push_back(q);
    }
}
}  // namespace

GizmoLayout gizmo_layout(const float centre[2], const float tip[3][2], const bool tip_ok[3], float step, float radius,
                         float screen_h)
{
    // arah ganti bila paksi tepat menghala ke kamera (client lama GzBuild)
    static const float Fallback[3][2] = {{0.70710678f, 0.70710678f}, {-0.70710678f, 0.70710678f}, {0.0f, -1.0f}};
    GizmoLayout l;
    if (!std::isfinite(centre[0]) || !std::isfinite(centre[1]) || !(step > 0.0f) || !(screen_h > 0.0f))
        return l;
    l.valid = true;
    l.scale = screen_h / GizmoDemoHeight;
    l.x = centre[0];
    l.y = centre[1];
    float size[3];
    for (int i = 0; i < 3; i++)
    {
        for (int k = 0; k < 2; k++)
            l.per_unit[i][k] = tip_ok[i] ? (tip[i][k] - centre[k]) / step : 0.0f;
        if (!std::isfinite(l.per_unit[i][0]) || !std::isfinite(l.per_unit[i][1]))
            l.per_unit[i][0] = l.per_unit[i][1] = 0.0f;
        size[i] = length2(l.per_unit[i][0], l.per_unit[i][1]);
        l.max_per_unit = std::max(l.max_per_unit, size[i]);
    }
    const float reach =
        std::max(ReachMin * l.scale, std::min(ReachMax * l.scale, std::max(radius, 0.0f) * 1.15f * l.max_per_unit));
    const float k = l.max_per_unit > 1.0e-3f ? reach / l.max_per_unit : 0.0f;
    for (int i = 0; i < 3; i++)
    {
        l.dir[i][0] = size[i] > 1.0e-3f ? l.per_unit[i][0] / size[i] : Fallback[i][0];
        l.dir[i][1] = size[i] > 1.0e-3f ? l.per_unit[i][1] / size[i] : Fallback[i][1];
        l.length[i] = std::max(size[i] * k, HandleMin * l.scale);
    }
    // pemegang bertindih (dua paksi hampir searah di skrin): yang lebih jauh ditolak keluar sepanjang garisnya
    const float gap = HandleGap * l.scale;
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < 3; i++)
            for (int j = i + 1; j < 3; j++)
            {
                const int outer = l.length[j] >= l.length[i] ? j : i, inner = i + j - outer;
                const float vx = l.dir[inner][0] * l.length[inner], vy = l.dir[inner][1] * l.length[inner];
                const float hx = l.dir[outer][0] * l.length[outer], hy = l.dir[outer][1] * l.length[outer];
                if (length2(hx - vx, hy - vy) >= gap)
                    continue;
                const float along = l.dir[outer][0] * vx + l.dir[outer][1] * vy;
                const float root = along * along - (vx * vx + vy * vy) + gap * gap;
                l.length[outer] = std::max(l.length[outer], along + std::sqrt(std::max(root, 0.0f)));
            }
    for (int i = 0; i < 3; i++)
        for (int c = 0; c < 2; c++)
            l.handle[i][c] = centre[c] + l.dir[i][c] * l.length[i];
    return l;
}

int gizmo_handle_at(const GizmoLayout &l, float x, float y)
{
    int best = -1;
    float nearest = TouchRadius * l.scale;
    for (int i = 0; l.valid && i < 3; i++)
    {
        const float d = length2(x - l.handle[i][0], y - l.handle[i][1]);
        if (d <= nearest)
        {
            nearest = d;
            best = i;
        }
    }
    return best;
}

float gizmo_along(const GizmoLayout &l, int axis, float dx, float dy)
{
    return axis < 0 || axis > 2 ? 0.0f : l.dir[axis][0] * dx + l.dir[axis][1] * dy;
}

float gizmo_move_units(const GizmoLayout &l, int axis, float dx, float dy)
{
    if (axis < 0 || axis > 2)
        return 0.0f;
    const float size = std::max(length2(l.per_unit[axis][0], l.per_unit[axis][1]), 0.35f * l.max_per_unit);
    return size < 1.0e-3f ? 0.0f : gizmo_along(l, axis, dx, dy) / size;
}

float wrap_degrees(float d)
{
    if (!std::isfinite(d))
        return 0.0f;
    d = std::fmod(d, 360.0f);
    if (d > 180.0f)
        d -= 360.0f;
    else if (d <= -180.0f)
        d += 360.0f;
    return d;
}

bool GizmoAtlas::bake(float screen_h)
{
    const float scale = screen_h / GizmoDemoHeight;
    if (!(scale > 0.1f) || scale > 12.0f)
        return false;
    if (std::fabs(scale - Scale) < 0.0001f && !Alpha.empty())
        return true;
    Scale = scale;
    // sel dalam px demo dari titik sauh (tengah pemegang / bucu kurungan); jidar 2 piksel kosong untuk penapis linear
    const float pad = 2.0f / scale;
    struct Extent
    {
        float x0, y0, x1, y1;
    };
    Extent e[CellCount];
    const Extent whole = {-HandleHalf - 1.0f - pad, -HandleHalf - 1.0f - pad, HandleHalf + 1.0f + pad,
                          HandleHalf + 1.0f + pad};
    for (Extent &c : e)
        c = whole;
    e[Dot] = {-3.0f - pad, -3.0f - pad, 3.0f + pad, 3.0f + pad};
    const float glow = 3.0f * BracketGlow;
    e[Corner] = {-glow, -glow, BracketArm + glow, BracketArm + glow};
    e[Line] = {0.0f, 0.0f, 4.0f / scale, 2.0f + 5.0f / scale};

    int x[CellCount], y[CellCount], w[CellCount], h[CellCount];
    int area = 0, widest = 0;
    for (int i = 0; i < CellCount; i++)
    {
        w[i] = (int)std::ceil((e[i].x1 - e[i].x0) * scale);
        h[i] = (int)std::ceil((e[i].y1 - e[i].y0) * scale);
        area += (w[i] + 1) * (h[i] + 1);
        widest = std::max(widest, w[i]);
    }
    W = next_pow2(std::max(widest + 1, (int)std::sqrt((float)area)));
    int px = 0, py = 0, row = 0;
    for (int i = 0; i < CellCount; i++)
    {
        if (px + w[i] > W)
        {
            px = 0;
            py += row + 1;
            row = 0;
        }
        x[i] = px;
        y[i] = py;
        px += w[i] + 1;
        row = std::max(row, h[i]);
    }
    H = next_pow2(py + row);
    Alpha.assign((size_t)W * H, 0);

    for (int i = 0; i < CellCount; i++)
    {
        Area &a = Areas[i];
        a.x0 = e[i].x0;
        a.y0 = e[i].y0;
        a.w = (float)w[i] / scale;  // tepat 1 texel = 1 piksel
        a.h = (float)h[i] / scale;
        a.u0 = (float)x[i] / (float)W;
        a.v0 = (float)y[i] / (float)H;
        a.u1 = (float)(x[i] + w[i]) / (float)W;
        a.v1 = (float)(y[i] + h[i]) / (float)H;
        if (i >= LetterX && i <= LetterZ)
        {
            draw_letter(Alpha, W, x[i], y[i], w[i], h[i], (char)('X' + (i - LetterX)), a.x0, a.y0, scale);
            continue;
        }
        for (int r = 0; r < h[i]; r++)
            for (int c = 0; c < w[i]; c++)
            {
                const P2 p = {a.x0 + ((float)c + 0.5f) / scale, a.y0 + ((float)r + 0.5f) / scale};
                float cover = 0.0f;
                switch (i)
                {
                case Box:
                    cover = clamp01(0.5f - cut_box_distance(p) * scale);
                    break;
                case Frame:
                    cover = clamp01(0.5f - (std::fabs(cut_box_distance(p)) - 0.7f) * scale);
                    break;
                case IconMove:
                case IconRotate:
                case IconScale:
                {
                    // demo: translate(-14 -14) scale(.8), garis 2.2
                    const P2 q = {(p.x + 14.0f) / 0.8f, (p.y + 14.0f) / 0.8f};
                    const float d = icon_distance((EditMode)(i - IconMove), q) - 1.1f;
                    cover = clamp01(0.5f - d * 0.8f * scale);
                    break;
                }
                case Dot:
                    cover = clamp01(0.5f - (length2(p.x, p.y) - 3.0f) * scale);
                    break;
                case Corner:
                    cover = corner_alpha(p, scale);
                    break;
                case Line:
                    cover = r == 0 ? 0.0f : 1.0f;
                    break;
                default:
                    break;
                }
                Alpha[(size_t)(y[i] + r) * W + (x[i] + c)] = (uint8_t)std::lround(cover * 255.0f);
            }
    }
    ++Generation;
    return true;
}

void gizmo_draw(const GizmoAtlas &a, const GizmoLayout &l, EditMode mode, int active, GizmoDraw &out)
{
    if (!l.valid)
        return;
    for (int i = 0; i < 3; i++)
    {
        const float back = -l.length[i] * LineBack, over = l.length[i] * LineOver;
        const float ax = l.x + l.dir[i][0] * back, ay = l.y + l.dir[i][1] * back;
        const float bx = l.x + l.dir[i][0] * over, by = l.y + l.dir[i][1] * over;
        add_line(out, a, ax, ay, bx, by, 3.4f * l.scale, Shadow);
        add_line(out, a, ax, ay, bx, by, (i == active ? 2.2f : 1.6f) * l.scale, AxisColour[i]);
    }
    add_quad(out, a.area(GizmoAtlas::Dot), l.x, l.y, l.scale, White);
    for (int n = 0; n < 4; n++)
    {
        // paksi diseret dilukis paling akhir (atas pemegang lain)
        const int i = n < 3 ? n : active;
        if (i < 0 || i > 2 || (n < 3 && i == active))
            continue;
        const bool on = i == active;
        const uint32_t ink = on ? White : AxisColour[i];
        const float x = l.handle[i][0], y = l.handle[i][1];
        add_quad(out, a.area(GizmoAtlas::Box), x, y, l.scale, on ? BoxActive : BoxDark);
        add_quad(out, a.area(GizmoAtlas::Frame), x, y, l.scale, ink);
        add_quad(out, a.area((GizmoAtlas::Cell)(GizmoAtlas::IconMove + (int)mode)), x, y, l.scale, ink);
        add_quad(out, a.area((GizmoAtlas::Cell)(GizmoAtlas::LetterX + i)), x, y, l.scale, ink);
    }
}

void gizmo_brackets(const GizmoAtlas &a, const float rect[4], GizmoDraw &out)
{
    const float w = rect[2] - rect[0], h = rect[3] - rect[1];
    if (!(w > 1.0f) || !(h > 1.0f) || !std::isfinite(w) || !std::isfinite(h))
        return;
    // objek kecil di skrin: lengan paling panjang 40% sisi
    const float scale = std::min(a.scale(), std::min(w, h) * 0.4f / BracketArm);
    const GizmoAtlas::Area &c = a.area(GizmoAtlas::Corner);
    for (int i = 0; i < 4; i++)
    {
        const bool right = (i & 1) != 0, bottom = (i & 2) != 0;
        const float cx = right ? rect[2] : rect[0], cy = bottom ? rect[3] : rect[1];
        const float sx = right ? -scale : scale, sy = bottom ? -scale : scale;  // cermin: satu bucu dalam atlas
        GizmoQuad q;
        q.x[0] = q.x[2] = cx + c.x0 * sx;
        q.x[1] = q.x[3] = cx + (c.x0 + c.w) * sx;
        q.y[0] = q.y[1] = cy + c.y0 * sy;
        q.y[2] = q.y[3] = cy + (c.y0 + c.h) * sy;
        q.u[0] = q.u[2] = c.u0;
        q.u[1] = q.u[3] = c.u1;
        q.v[0] = q.v[1] = c.v0;
        q.v[2] = q.v[3] = c.v1;
        q.rgba = Red;
        out.push_back(q);
    }
}
}  // namespace mcsamp
