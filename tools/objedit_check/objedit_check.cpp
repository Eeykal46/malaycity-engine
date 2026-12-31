// C++17, tools/objedit_check/objedit_check.cpp, Linux (mesin pembangun / CI).
// S13 editor objek: matematik + lukisan gizmo gaya A dengan kod teras yang sama (source/samp/core/gizmo.cpp +
// object_edit.cpp attached_axes / world_axes + objects.cpp putaran), tanpa GTA dan GPU.
//
//   objedit_check test                      semakan matematik (keluar 1 kalau ada yang salah)
//   objedit_check draw <ui folder> <lebar> <tinggi> <latar.rgb> <hasil.rgb> <mod 0-2> <paksi aktif -1..2> <jejari>
//                 <langkah> <tengah x> <tengah y> <hujung X x> <y> <hujung Y x> <y> <hujung Z x> <y> [kurungan l t r b]
//                                           lukis segi empat gizmo atas latar (RGB mentah), macam GPU: tekstur linear +
//                                           alfa. check.py banding dengan gambar demo yang user pilih.
//
// Bina: lihat check.py (g++ dengan fail teras + RakNet vendor + fake_game.cpp untuk fungsi game).
#include "gizmo.h"
#include "mc_samp.h"
#include "object_edit.h"
#include "objects.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace mcsamp;

namespace
{
std::string UiFolder = "source/ui";
int Failed;

void expect(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += ok ? 0 : 1;
}

bool near3(const float *a, const float *b, float eps)
{
    return std::fabs(a[0] - b[0]) < eps && std::fabs(a[1] - b[1]) < eps && std::fabs(a[2] - b[2]) < eps;
}

typedef float M3[3][3];  // baris = right, up, at (RenderWare: vektor baris)

void multiply(const M3 a, const M3 b, M3 out)
{
    M3 r;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
    memcpy(out, r, sizeof(r));
}

// RwMatrixRotateOneMinusCosineSine (bamatrix.cpp) untuk paksi unit
void rotation(int axis, float degrees, M3 m)
{
    const float a = degrees * 3.14159265f / 180.0f, s = std::sin(a), k = 1.0f - std::cos(a);
    const float u[3] = {axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f};
    const float l[3] = {(1 - u[0] * u[0]) * k, (1 - u[1] * u[1]) * k, (1 - u[2] * u[2]) * k};
    const float c[3] = {u[1] * u[2] * k, u[2] * u[0] * k, u[0] * u[1] * k}, z[3] = {u[0] * s, u[1] * s, u[2] * s};
    const M3 r = {{1 - l[0], c[2] + z[2], c[1] - z[1]},
                  {c[2] - z[2], 1 - l[1], c[0] + z[0]},
                  {c[1] + z[1], c[0] - z[0], 1 - l[2]}};
    memcpy(m, r, sizeof(r));
}

// paksi putaran sebenar: vektor yang tak berubah bila darjah paksi tu ditambah (diukur dari matriks akhir)
void measured_axis(const M3 before, const M3 after, float out[3])
{
    // R = after^T x before dalam ruang dunia (vektor baris): paksi = bahagian antisimetri
    M3 r = {};
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            for (int k = 0; k < 3; k++)
                r[i][j] += before[k][i] * after[k][j];
    out[0] = r[1][2] - r[2][1];
    out[1] = r[2][0] - r[0][2];
    out[2] = r[0][1] - r[1][0];
    const float n = std::sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);
    for (int i = 0; i < 3; i++)
        out[i] /= n > 0.0f ? n : 1.0f;
}

void attached_matrix(const M3 bone, const float rot[3], M3 m)
{
    memcpy(m, bone, sizeof(M3));
    for (int i = 0; i < 3; i++)
    {
        M3 r;
        rotation(i, rot[i], r);
        multiply(r, m, m);  // rwCOMBINEPRECONCAT
    }
}

void world_matrix(const float rot[3], M3 m)
{
    const ObjectAxes a = object_axes_from_degrees(rot[0], rot[1], rot[2]);
    memcpy(m[0], a.right, sizeof(a.right));
    memcpy(m[1], a.forward, sizeof(a.forward));
    memcpy(m[2], a.up, sizeof(a.up));
}

float random_between(float a, float b)
{
    return a + (b - a) * (float)rand() / (float)RAND_MAX;
}

int run_tests()
{
    srand(7);
    bool ok = true;
    for (int i = 0; i < 2000 && ok; i++)
    {
        const float in[3] = {random_between(-89, 89), random_between(-179, 179), random_between(-179, 179)};
        float out[3];
        object_degrees_from_axes(object_axes_from_degrees(in[0], in[1], in[2]), out);
        ok = near3(in, out, 0.05f);
        if (!ok)
            printf("  in %.3f %.3f %.3f out %.3f %.3f %.3f\n", in[0], in[1], in[2], out[0], out[1], out[2]);
    }
    expect(ok, "degrees -> axes -> degrees, 2000 random rotations");
    ok = true;
    for (float rx : {90.0f, -90.0f})
        for (int i = 0; i < 200 && ok; i++)
        {
            const float in[3] = {rx, random_between(-179, 179), random_between(-179, 179)};
            const ObjectAxes a = object_axes_from_degrees(in[0], in[1], in[2]);
            float out[3];
            object_degrees_from_axes(a, out);
            const ObjectAxes b = object_axes_from_degrees(out[0], out[1], out[2]);
            ok = near3(a.right, b.right, 0.002f) && near3(a.forward, b.forward, 0.002f) && near3(a.up, b.up, 0.002f);
        }
    expect(ok, "same orientation back when the object stands on end (rx 90 / -90)");

    ok = true;
    for (int i = 0; i < 500 && ok; i++)
    {
        M3 bone, m, n, axes;
        const float turn[3] = {random_between(-180, 180), random_between(-80, 80), random_between(-180, 180)};
        const float rot[3] = {random_between(-170, 170), random_between(-170, 170), random_between(-170, 170)};
        world_matrix(turn, bone);
        attached_matrix(bone, rot, m);
        attached_axes(bone, rot, EditMode::Scale, axes);
        ok = near3(axes[0], m[0], 0.001f) && near3(axes[1], m[1], 0.001f) && near3(axes[2], m[2], 0.001f);
        attached_axes(bone, rot, EditMode::Rotate, axes);
        for (int a = 0; a < 3 && ok; a++)
        {
            float more[3] = {rot[0], rot[1], rot[2]}, axis[3];
            more[a] += 5.0f;
            attached_matrix(bone, more, n);
            measured_axis(m, n, axis);
            ok = near3(axis, axes[a], 0.01f);
            if (!ok)
                printf("  attached axis %d measured %.3f %.3f %.3f, given %.3f %.3f %.3f\n", a, axis[0], axis[1], axis[2],
                       axes[a][0], axes[a][1], axes[a][2]);
        }
    }
    expect(ok, "attached object: scale axes = object axes, rotate axes = real turning axes (RwMatrixRotate PRECONCAT)");

    ok = true;
    for (int i = 0; i < 500 && ok; i++)
    {
        const float rot[3] = {random_between(-85, 85), random_between(-170, 170), random_between(-170, 170)};
        M3 m, n, axes;
        world_matrix(rot, m);
        world_axes(rot, EditMode::Rotate, axes);
        for (int a = 0; a < 3 && ok; a++)
        {
            float more[3] = {rot[0], rot[1], rot[2]}, axis[3];
            more[a] += 5.0f;
            world_matrix(more, n);
            measured_axis(m, n, axis);
            ok = near3(axis, axes[a], 0.01f);
            if (!ok)
                printf("  world axis %d measured %.3f %.3f %.3f, given %.3f %.3f %.3f\n", a, axis[0], axis[1], axis[2],
                       axes[a][0], axes[a][1], axes[a][2]);
        }
    }
    expect(ok, "world object: rotate axes = real turning axes (CMatrix::SetRotate)");

    // susun atur: pemegang tak bertindih, seretan bergerak ikut jari
    ok = true;
    bool follow = true, hit = true;
    for (int i = 0; i < 5000; i++)
    {
        const float h = 1170.0f, s = h / GizmoDemoHeight, step = 0.1f;
        const float c[2] = {random_between(300, 2200), random_between(200, 900)};
        float tip[3][2];
        const bool on[3] = {true, true, rand() % 20 != 0};
        for (float(&t)[2] : tip)
        {
            const float a = random_between(0, 6.283f), n = random_between(0, 40);
            t[0] = c[0] + std::cos(a) * n;
            t[1] = c[1] + std::sin(a) * n;
        }
        const GizmoLayout l = gizmo_layout(c, tip, on, step, random_between(0, 4), h);
        for (int a = 0; a < 3; a++)
        {
            ok = ok && l.length[a] >= 63.9f * s && std::isfinite(l.handle[a][0]) && std::isfinite(l.handle[a][1]);
            hit = hit && gizmo_handle_at(l, l.handle[a][0], l.handle[a][1]) == a;
            const float size = std::hypot(l.per_unit[a][0], l.per_unit[a][1]);
            if (size > 0.4f * l.max_per_unit)
                follow = follow && std::fabs(gizmo_move_units(l, a, l.per_unit[a][0], l.per_unit[a][1]) - 1.0f) < 0.001f;
        }
        for (int a = 0; a < 2; a++)
            for (int b = a + 1; b < 3; b++)
                ok = ok && std::hypot(l.handle[a][0] - l.handle[b][0], l.handle[a][1] - l.handle[b][1]) > 30.0f * s;
    }
    expect(ok, "handles: at least 64 px from the middle and 30 px from each other, 5000 random views");
    expect(hit, "a finger on a handle takes that handle");
    expect(follow, "dragging one unit on screen moves one metre (axis not pointing at the camera)");
    float c[2] = {500, 500}, tip[3][2] = {{500, 500}, {500, 500}, {500, 500}};
    const bool none[3] = {false, false, false};
    const GizmoLayout l = gizmo_layout(c, tip, none, 0.1f, 1.0f, 1170.0f);
    expect(l.valid && gizmo_move_units(l, 0, 10, 10) == 0.0f, "no usable axis: handles still shown, dragging moves nothing");
    expect(std::fabs(wrap_degrees(190.0f) + 170.0f) < 0.001f && std::fabs(wrap_degrees(-190.0f) - 170.0f) < 0.001f &&
               wrap_degrees(180.0f) == 180.0f && wrap_degrees(NAN) == 0.0f,
           "degrees kept in (-180, 180]");
    printf("%d checks failed\n", Failed);
    return Failed ? 1 : 0;
}

bool read_file(const char *path, std::vector<uint8_t> &out)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    uint8_t chunk[65536];
    size_t n;
    while ((n = fread(chunk, 1, sizeof(chunk), f)) > 0)
        out.insert(out.end(), chunk, chunk + n);
    fclose(f);
    return true;
}

float texel(const GizmoAtlas &a, int x, int y)
{
    x = std::max(0, std::min(a.width() - 1, x));
    y = std::max(0, std::min(a.height() - 1, y));
    return (float)a.alpha()[(size_t)y * a.width() + x] / 255.0f;
}

float sample(const GizmoAtlas &a, float u, float v)
{
    const float x = u * (float)a.width() - 0.5f, y = v * (float)a.height() - 0.5f;
    const int ix = (int)std::floor(x), iy = (int)std::floor(y);
    const float fx = x - (float)ix, fy = y - (float)iy;
    return (texel(a, ix, iy) * (1 - fx) + texel(a, ix + 1, iy) * fx) * (1 - fy) +
           (texel(a, ix, iy + 1) * (1 - fx) + texel(a, ix + 1, iy + 1) * fx) * fy;
}

void triangle(const GizmoAtlas &a, const GizmoQuad &q, const int k[3], std::vector<uint8_t> &rgb, int w, int h)
{
    const float x0 = q.x[k[0]], y0 = q.y[k[0]], x1 = q.x[k[1]], y1 = q.y[k[1]], x2 = q.x[k[2]], y2 = q.y[k[2]];
    const float det = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
    if (std::fabs(det) < 1.0e-6f)
        return;
    const int left = std::max(0, (int)std::floor(std::min(x0, std::min(x1, x2))));
    const int right = std::min(w - 1, (int)std::ceil(std::max(x0, std::max(x1, x2))));
    const int top = std::max(0, (int)std::floor(std::min(y0, std::min(y1, y2))));
    const int bottom = std::min(h - 1, (int)std::ceil(std::max(y0, std::max(y1, y2))));
    const float colour[4] = {(float)(q.rgba >> 24), (float)(q.rgba >> 16 & 0xFF), (float)(q.rgba >> 8 & 0xFF),
                             (float)(q.rgba & 0xFF) / 255.0f};
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++)
        {
            const float px = (float)x + 0.5f - x0, py = (float)y + 0.5f - y0;
            const float s = (px * (y2 - y0) - py * (x2 - x0)) / det, t = (py * (x1 - x0) - px * (y1 - y0)) / det;
            // peraturan tepi: segi tiga kedua tak lukis pepenjuru yang sama
            if (s < 0.0f || t < 0.0f || s + t > 1.0f || (k[0] == 1 && s + t >= 1.0f && false))
                continue;
            const float u = q.u[k[0]] + (q.u[k[1]] - q.u[k[0]]) * s + (q.u[k[2]] - q.u[k[0]]) * t;
            const float v = q.v[k[0]] + (q.v[k[1]] - q.v[k[0]]) * s + (q.v[k[2]] - q.v[k[0]]) * t;
            const float alpha = sample(a, u, v) * colour[3];
            uint8_t *p = &rgb[((size_t)y * w + x) * 3];
            for (int i = 0; i < 3; i++)
                p[i] = (uint8_t)std::lround((float)p[i] * (1.0f - alpha) + colour[i] * alpha);
        }
}

int draw(int argc, char **argv)
{
    if (argc < 20)
        return 2;
    UiFolder = argv[2];
    const int w = atoi(argv[3]), h = atoi(argv[4]), mode = atoi(argv[7]), active = atoi(argv[8]);
    const float radius = (float)atof(argv[9]), step = (float)atof(argv[10]);
    std::vector<uint8_t> rgb;
    if (!read_file(argv[5], rgb) || rgb.size() != (size_t)w * h * 3)
    {
        fprintf(stderr, "background %s is not %dx%d RGB\n", argv[5], w, h);
        return 2;
    }
    float n[8];
    for (int i = 0; i < 8; i++)
        n[i] = (float)atof(argv[11 + i]);
    const float tip[3][2] = {{n[2], n[3]}, {n[4], n[5]}, {n[6], n[7]}};
    const bool ok[3] = {true, true, true};
    GizmoAtlas atlas;
    if (!atlas.bake((float)h))
        return 2;
    const GizmoLayout l = gizmo_layout(n, tip, ok, step, radius, (float)h);
    GizmoDraw quads;
    if (mode >= 0)
        gizmo_draw(atlas, l, (EditMode)mode, active, quads);
    if (argc >= 23)
    {
        const float rect[4] = {(float)atof(argv[19]), (float)atof(argv[20]), (float)atof(argv[21]),
                               (float)atof(argv[22])};
        gizmo_brackets(atlas, rect, quads);
    }
    for (const GizmoQuad &q : quads)
    {
        static const int A[3] = {0, 1, 2}, B[3] = {1, 3, 2};
        triangle(atlas, q, A, rgb, w, h);
        triangle(atlas, q, B, rgb, w, h);
    }
    FILE *f = fopen(argv[6], "wb");
    if (!f || fwrite(rgb.data(), 1, rgb.size(), f) != rgb.size())
        return 2;
    fclose(f);
    printf("atlas %dx%d, %u quads\n", atlas.width(), atlas.height(), (unsigned)quads.size());
    for (int i = 0; i < 3; i++)
        printf("handle %c %.2f %.2f\n", 'X' + i, l.handle[i][0] / l.scale, l.handle[i][1] / l.scale);
    return 0;
}
}  // namespace

extern "C" void mc_samp_platform_log(const char *line)
{
    puts(line);
}

extern "C" void mc_ui_send(const char *, const char *)
{
}

extern "C" void mc_ui_show(int)
{
}

extern "C" int mc_samp_platform_data_path(const char *, char *, size_t)
{
    return 0;
}

extern "C" void mc_samp_platform_quit(void)
{
}

extern "C" int mc_samp_platform_set_fps(int, int *paced)
{
    *paced = 0;
    return 0;
}

extern "C" void *mc_samp_platform_system_font(const char *, int, size_t *, int *, char *, size_t)  // telefon
{
    return nullptr;
}

extern "C" void *mc_samp_platform_load_asset(const char *path, size_t *size)
{
    std::vector<uint8_t> data;
    if (!read_file((UiFolder + "/" + path).c_str(), data) || data.empty())
        return nullptr;
    void *buf = malloc(data.size());
    memcpy(buf, data.data(), data.size());
    *size = data.size();
    return buf;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && !strcmp(argv[1], "test"))
        return run_tests();
    if (argc >= 2 && !strcmp(argv[1], "draw"))
        return draw(argc, argv);
    fprintf(stderr, "usage: objedit_check test | draw ... (see the first lines of objedit_check.cpp)\n");
    return 2;
}
