// C++, source/samp/core/gizmo.h, semua platform (tiada kod GTA, tiada rangkaian)
// S13 gizmo edit objek gaya A (pilihan user 22 Dis 2026, demo tools/demo/demo_objedit.html ?v=A): garis X biru, Y merah
// jambu, Z hijau lalu tengah objek + pemegang kotak sudut potong (ikon alih / putar / skala + huruf paksi), paksi yang
// diseret = kotak merah garis putih. Ukuran dalam px CSS demo (skrin 390 px tinggi) didarab skala skrin sebenar.
// Fail ni matematik + susun atur + atlas sahaja (fungsi tulen): object_edit.cpp urus keadaan, jambatan
// (game_mobile/object_edit_gta.cpp) lukis senarai segi empat dalam pas 2D GTA (kedudukan sama frame dengan dunia 3D),
// alat semak Linux (tools/objedit_check) lukis senarai yang sama atas gambar demo.
// Matematik seretan ikut client Android lama java/editobject.cpp (UJI37: GzBuild, GzHit, GzWorld, GzAlong).
#pragma once

#include <cstdint>
#include <vector>

namespace mcsamp
{
enum class EditMode : uint8_t
{
    Move = 0,
    Rotate = 1,
    Scale = 2,  // objek dilekat pada pemain sahaja
};

struct GizmoLayout
{
    bool valid = false;
    float scale = 1.0f;          // piksel setiap px demo
    float x = 0.0f, y = 0.0f;    // tengah objek (piksel skrin)
    float per_unit[3][2] = {};   // vektor skrin 1 unit (meter) sepanjang paksi
    float dir[3][2] = {};        // arah unit skrin paksi
    float length[3] = {};        // tengah -> pemegang (piksel)
    float handle[3][2] = {};     // tengah pemegang X / Y / Z
    float max_per_unit = 0.0f;   // paksi paling panjang di skrin
};

// centre = unjuran tengah objek, tip[i] = unjuran (tengah + paksi i x step), tip_ok false = belakang kamera. radius =
// jejari objek (m): pemegang duduk di luar objek kecil, had 81..128 px demo. Paksi lain ikut nisbah perspektif, paling
// pendek 64 px supaya pemegang tak menindih tengah; pemegang yang bertindih ditolak keluar sepanjang garisnya.
GizmoLayout gizmo_layout(const float centre[2], const float tip[3][2], const bool tip_ok[3], float step, float radius,
                         float screen_h);
// Pemegang di bawah jari (jejari sentuh 24 px demo), -1 = tiada.
int gizmo_handle_at(const GizmoLayout &l, float x, float y);
// Seretan jari (piksel) sepanjang garis paksi: + = ke arah pemegang.
float gizmo_along(const GizmoLayout &l, int axis, float dx, float dy);
// Seretan -> meter sepanjang paksi (objek ikut jari). Paksi yang hampir menghala ke kamera dihadkan (35% paksi terpanjang).
float gizmo_move_units(const GizmoLayout &l, int axis, float dx, float dy);
float wrap_degrees(float d);  // (-180, 180], bukan nombor = 0

struct GizmoQuad
{
    float x[4], y[4];  // piksel skrin: kiri atas, kanan atas, kiri bawah, kanan bawah (jalur segi tiga)
    float u[4], v[4];
    uint32_t rgba;
};
typedef std::vector<GizmoQuad> GizmoDraw;

// Atlas alfa 8-bit (RGB putih di GPU, warna dari segi empat): kotak, bingkai, 3 ikon, huruf X Y Z (Tektur Black), titik
// tengah, profil garis, bucu kurungan merah (mod pilih objek) dengan cahaya. Dibina sekali setiap saiz skrin.
class GizmoAtlas
{
public:
    enum Cell
    {
        Box,
        Frame,
        IconMove,
        IconRotate,
        IconScale,
        LetterX,
        LetterY,
        LetterZ,
        Dot,
        Corner,
        Line,
        CellCount,
    };
    struct Area
    {
        float x0 = 0.0f, y0 = 0.0f, w = 0.0f, h = 0.0f;  // px demo dari titik sauh sel
        float u0 = 0.0f, v0 = 0.0f, u1 = 0.0f, v1 = 0.0f;
    };

    bool bake(float screen_h);  // tak buat apa-apa kalau saiz sama
    const Area &area(Cell c) const { return Areas[c]; }
    const uint8_t *alpha() const { return Alpha.data(); }
    int width() const { return W; }
    int height() const { return H; }
    float scale() const { return Scale; }
    unsigned generation() const { return Generation; }

private:
    std::vector<uint8_t> Alpha;
    Area Areas[CellCount];
    int W = 0, H = 0;
    float Scale = 0.0f;
    unsigned Generation = 0;
};

// Garis paksi, titik tengah, 3 pemegang (paksi active merah, dilukis paling atas; -1 = tiada). Ditambah ke out.
void gizmo_draw(const GizmoAtlas &a, const GizmoLayout &l, EditMode mode, int active, GizmoDraw &out);
// Bucu kurungan merah keliling objek yang disentuh (mod pilih objek); rect = kiri, atas, kanan, bawah (piksel).
void gizmo_brackets(const GizmoAtlas &a, const float rect[4], GizmoDraw &out);

constexpr float GizmoDemoHeight = 390.0f;  // tinggi skrin demo (px CSS)
}  // namespace mcsamp
