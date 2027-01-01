// C++, tools/gta_harness/draw_check.cpp, Linux x86_64 (dibina oleh run.sh; perlu libgles-dev, libegl-dev dan Mesa).
// RenderWare dan shader GTA yang SEBENAR melukis di OpenGL ES yang sebenar (Mesa, tanpa kad grafik); warnanya dibaca balik.
#define protected public
#define private public
#include "tools/gta_harness/harness.h"

#include "Code/Core/Pools.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Renderer.h"
#include "Code/Collision/TempColModels.h"
#include "Code/Core/World.h"
#include "Code/ModelInfo/AtomicModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Objects/CutsceneObject.h"
#include "Code/Objects/Object.h"
#include "Code/Pipes/CustomBuildingRenderer.h"
#include "Code/Pipes/MBR/CustomBuildingDNPipeline.h"
#include "Code/Pipes/MBR/CustomBuildingPipeline.h"
#include "Code/RwStuff/lights.h"
#include "Code/RwStuff/VisibilityPlugins.h"
#include "Code/RwStuff/setup.h"
#include "Code/skeleton/platform.h"
#include "Code/skeleton/skeleton.h"
#include "RWMBR/SDK/rq/RenderQueue.h"
#include "RWMBR/SDK/src/baraster.h"
#include "RWMBR/SDK/src/batextur.h"
#include "RWMBR/SDK/src/plcore/badevice.h"
#include "RWMBR/SDK/world/baclump.h"
#include "RWMBR/SDK/world/bageomet.h"
#include "RWMBR/SDK/world/bamateri.h"
#include "RWMBR/SDK/world/baworld.h"
#include "RWMBR/SDK/world/baworobj.h"

#include "source/samp/core/game.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// EGL dan OpenGL ES, ditulis sendiri: header lama dalam source GTA (thirdparty/nvidia-tegra) mengganti yang sistem
extern "C"
{
void *eglGetProcAddress(const char *);
unsigned eglInitialize(void *, int *, int *);
unsigned eglBindAPI(unsigned);
unsigned eglChooseConfig(void *, const int *, void **, int, int *);
void *eglCreateContext(void *, void *, void *, const int *);
void *eglCreatePbufferSurface(void *, void *, const int *);
unsigned eglMakeCurrent(void *, void *, void *, void *);
const unsigned char *glGetString(unsigned);
void glReadPixels(int, int, int, int, unsigned, unsigned, void *);
unsigned glGetError();
}

RwBool PluginAttach();
void emu_glColor4f(float r, float g, float b, float a);
RwCamera *CameraCreate(RwInt32 width, RwInt32 height, RwBool zBuffer);
RpWorld *LightsCreate(RpWorld *world);
extern RenderQueue *renderQueue;
namespace mcsamp
{
namespace game
{
void materials_set(const CEntity *e, int index, RwTexture *texture, uint32_t abgr);
void materials_clear(const CEntity *e);
RwTexture *blank_texture();
RwTexture *text_texture_create(uint64_t key, int width, int height, const uint8_t *rgba);
RwTexture *text_texture_find(uint64_t key);
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active() { return 1; }
extern "C" int mc_samp_on() { return 1; }

namespace
{
constexpr int Size = 256;
int Failed;
void *Display, *Surface, *Context;
}  // namespace

// ---- thread lukisan, macam dalam game (RenderQueue.cpp GraphicsThread): arahan dilukis di thread lain, bila-bila
extern "C" int IsAndroidPaused;
extern "C" volatile int Here;
int IsAndroidPaused;
volatile int Here;
struct Wait
{
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t c = PTHREAD_COND_INITIALIZER;
    int n = 0;
};
void *OS_MutexCreate(const char *)
{
    return new pthread_mutex_t(PTHREAD_MUTEX_INITIALIZER);
}
void OS_MutexObtain(void *m)
{
    pthread_mutex_lock((pthread_mutex_t *)m);
}
void OS_MutexRelease(void *m)
{
    pthread_mutex_unlock((pthread_mutex_t *)m);
}
void *OS_SemaphoreCreate()
{
    return new Wait();
}
void OS_SemaphorePost(void *s)
{
    Wait *w = (Wait *)s;
    pthread_mutex_lock(&w->m);
    w->n++;
    pthread_cond_signal(&w->c);
    pthread_mutex_unlock(&w->m);
}
void OS_SemaphoreWait(void *s)
{
    Wait *w = (Wait *)s;
    pthread_mutex_lock(&w->m);
    while (!w->n)
        pthread_cond_wait(&w->c, &w->m);
    w->n--;
    pthread_mutex_unlock(&w->m);
}
void OS_ThreadSleep(int us)
{
    usleep(us);
}
void OS_ThreadMakeCurrent()
{
    Here = eglMakeCurrent(Display, Surface, Surface, Context);
}
void OS_ThreadUnmakeCurrent()
{
    eglMakeCurrent(Display, NULL, NULL, NULL);
    Here = 0;
}
enum OSThreadPriority : unsigned;
void *OS_ThreadLaunch(unsigned int (*f)(void *), void *data, unsigned int, const char *, int, OSThreadPriority)
{
    pthread_t t;
    pthread_create(&t, NULL, (void *(*)(void *))f, data);
    return (void *)t;
}

namespace
{

void check(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}

bool open_screen()
{
    typedef void *(*GetDisplay)(unsigned, void *, const int *);
    const GetDisplay get = (GetDisplay)eglGetProcAddress("eglGetPlatformDisplayEXT");
    void *d = get ? get(0x31DD /* EGL_PLATFORM_SURFACELESS_MESA */, NULL, NULL) : NULL, *c = NULL;
    int n = 0;
    if (!d || !eglInitialize(d, NULL, NULL) || !eglBindAPI(0x30A0 /* OpenGL ES */))
        return false;
    // jenis ES2, pbuffer, 8 bit setiap warna, kedalaman 24
    const int want[] = {0x3040, 4, 0x3033, 1, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3025, 24, 0x3038};
    const int version[] = {0x3098, 2, 0x3038}, size[] = {0x3057, Size, 0x3056, Size, 0x3038};
    if (!eglChooseConfig(d, want, &c, 1, &n) || !n)
        return false;
    void *k = eglCreateContext(d, c, NULL, version), *s = eglCreatePbufferSurface(d, c, size);
    Display = d, Surface = s, Context = k;
    return eglMakeCurrent(d, s, s, k);
}

RwTexture *texture_of(uint8_t r, uint8_t g, uint8_t b)
{
    RwRaster *raster = RwRasterCreate(8, 8, 32, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
    RwUInt8 *pixels = RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH);
    for (int i = 0; i < 64; ++i)
    {
        const uint8_t c[4] = {r, g, b, 255};
        memcpy(pixels + i * 4, c, 4);
    }
    RwRasterUnlock(raster);
    return RwTextureCreate(raster);
}

// jenis model objek yang wujud dalam GTA dan SA-MP (bendera geometri sebenar, tools/hosting_check/model_view.py)
struct Kind
{
    const char *name;
    unsigned flags;
    int own_colour;
};
const Kind Kinds[] = {
    {"light in the vertices (SA-MP wall001, most GTA objects)", rpGEOMETRYPRELIT | rpGEOMETRYLIGHT | rpGEOMETRYPRELIT2, 149},
    {"lit by the sun (SA-MP wall002)", rpGEOMETRYNORMALS | rpGEOMETRYLIGHT, 127},
    {"no light at all (SA-MP jail door)", rpGEOMETRYPRELIT, 0},
    {"colour of its own (GTA gunbox)", rpGEOMETRYPRELIT | rpGEOMETRYNORMALS | rpGEOMETRYLIGHT | rpGEOMETRYPRELIT2 | rpGEOMETRYMODULATEMATERIALCOLOR, 255},
};
constexpr int KindCount = sizeof Kinds / sizeof *Kinds, Walls = 4, Parts = 2, Sky = 90;
enum  // tanda raster rwRASTERCAMERANORMALS (pokok; banyak tekstur SA-MP juga): shader lain
{
    Ordinary,
    CameraNormals,
    Classes,
    Text = Classes,  // SetObjectMaterialText
    Blank            // SetObjectMaterial model 0: bahan tak nampak
};
RwTexture *Grey[Classes], *Green[Classes];
RpGeometry *Geometries[KindCount][Classes];
RwUInt32 Flags[KindCount][Classes];
CObject *Objects[KindCount][Classes][Walls];
int Light[KindCount][Classes][Walls][Parts];  // dinding yang server tak sentuh, tekstur kelabu 200

// Dinding 1.2 x 1.2 m menghadap kamera (-y): bahan 0 di bawah pepenjuru, bahan 1 di atasnya (permukaannya lebih gelap)
RpGeometry *wall_geometry(const Kind &kind, RwTexture *t)
{
    RpGeometry *g = RpGeometryCreate(4, 2, kind.flags | rpGEOMETRYPOSITIONS | rpGEOMETRYTEXTURED);
    RwV3d *v = g->morphTarget[0].verts;
    const float at[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (int i = 0; i < 4; ++i)
    {
        v[i].x = at[i][0] * 0.6f, v[i].y = 0.0f, v[i].z = at[i][1] * 0.6f;
        g->texCoords[0][i].u = (at[i][0] + 1) / 2, g->texCoords[0][i].v = (at[i][1] + 1) / 2;
        if (kind.flags & rpGEOMETRYNORMALS)
            g->morphTarget[0].normals[i].x = 0.0f, g->morphTarget[0].normals[i].y = -1.0f, g->morphTarget[0].normals[i].z = 0.0f;
        if (kind.flags & rpGEOMETRYPRELIT)
            g->preLitLum[i].red = g->preLitLum[i].green = g->preLitLum[i].blue = 100, g->preLitLum[i].alpha = 255;
    }
    if (kind.flags & rpGEOMETRYPRELIT2)  // warna malam: pluginExtraVertColourStreamReadCB
    {
        CDNGeomExtension *x = (CDNGeomExtension *)((uint8_t *)g + CCustomBuildingDNPipeline::ms_extraVertColourPluginOffset);
        x->m_pNightColTable = (RwRGBA *)malloc(4 * sizeof(RwRGBA));
        x->m_pDayColTable = (RwRGBA *)malloc(4 * sizeof(RwRGBA));
        x->m_fCurrentDNValue = 1.0f;
        for (int i = 0; i < 4; ++i)
        {
            x->m_pDayColTable[i] = g->preLitLum[i];
            x->m_pNightColTable[i].red = x->m_pNightColTable[i].green = x->m_pNightColTable[i].blue = 30, x->m_pNightColTable[i].alpha = 255;
        }
    }
    const int corner[Parts][3] = {{0, 1, 2}, {0, 2, 3}};
    for (int i = 0; i < Parts; ++i)
    {
        RpMaterial *m = RpMaterialCreate();
        m->texture = t;
        m->color.red = m->color.green = m->color.blue = (RwUInt8)kind.own_colour;
        if (i)
            m->surfaceProps.ambient = 0.7f, m->surfaceProps.diffuse = 0.8f;
        RpGeometryTriangleSetVertexIndices(g, &g->triangles[i], corner[i][0], corner[i][1], corner[i][2]);
        RpGeometryTriangleSetMaterial(g, &g->triangles[i], m);
    }
    RpMorphTargetCalcBoundingSphere(&g->morphTarget[0], &g->morphTarget[0].boundingSphere);
    RpGeometryUnlock(g);
    return g;
}

CObject *wall(RpGeometry *g, int place)
{
    RpAtomic *a = RpAtomicCreate();
    RpAtomicSetFrame(a, RwFrameCreate());
    RpAtomicSetGeometry(a, g, 0);
    if (CCustomBuildingRenderer::IsCBPCPipelineAttached(a))
        CCustomBuildingRenderer::AtomicSetup(a);
    CObject *o = new CObject();
    o->m_nModelIndex = 18000;
    o->m_pRwObject = (RwObject *)a;
    o->m_nFlags.bLightObject = !CCustomBuildingRenderer::IsCBPCPipelineAttached(a);
    o->SetPosition(CVector(-2.25f + 1.5f * place, 6.0f, 0.0f));
    o->UpdateRwMatrix();
    o->UpdateRwFrame();
    return o;
}

struct Color
{
    int c[3];
};

void draw(CObject *const (&row)[Walls], const int (&order)[Walls], bool fading, Color (&seen)[Walls][Parts])
{
    RwRGBA sky;
    sky.red = sky.green = 0, sky.blue = Sky, sky.alpha = 255;
    RwCameraClear(Scene.camera, &sky, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    RwCameraBeginUpdate(Scene.camera);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    SetAmbientColours();
    DeActivateDirectional();
    for (const int i : order)
    {
        row[i]->m_nFlags.bDistanceFade = fading;
        if (fading)
            CVisibilityPlugins::RenderEntity(row[i], 6.0f);
        else
            CRenderer::RenderOneNonRoad(row[i]);
    }
    RwCameraEndUpdate(Scene.camera);

    renderQueue->Finish();
    IsAndroidPaused = 1;  // thread lukisan melepaskan OpenGL
    while (Here)
        usleep(50);
    eglMakeCurrent(Display, Surface, Surface, Context);
    for (int i = 0; i < Walls; ++i)
        for (int part = 0; part < Parts; ++part)
        {
            uint8_t c[4] = {};
            const int away = part ? -Size / 32 : Size / 32;
            glReadPixels(Size / 8 + i * Size / 4 + away, Size / 2 - away, 1, 1, 0x1908, 0x1401, c);
            seen[i][part] = {{c[0], c[1], c[2]}};
        }
    eglMakeCurrent(Display, NULL, NULL, NULL);
    IsAndroidPaused = 0;
    while (!Here)
        usleep(50);
}

// Apa yang server buat pada satu bahan. Warna yang sepatutnya nampak: tekstur x cahaya dinding yang tak disentuh x warna server.
struct Dress
{
    const char *name;
    uint32_t abgr;  // 0 = tiada
    int green;      // tekstur lain jenis ni (hijau), -1 = tekstur asal
};
const Dress Dresses[] = {{"untouched", 0, -1},
                         {"red", 0xFF0000FF, -1},
                         {"white", 0xFFFFFFFF, -1},
                         {"half blue", 0xFF800000, -1},
                         {"other texture", 0, Ordinary},
                         {"other texture, camnormals", 0, CameraNormals},
                         {"other texture, yellow", 0xFF00FFFF, Ordinary},
                         {"other texture, camnormals, yellow", 0xFF00FFFF, CameraNormals},
                         {"text", 0, Text},
                         {"blank", 0, Blank},
                         {"half transparent red", 0x800000FF, -1}};
constexpr int DressCount = sizeof Dresses / sizeof *Dresses;

bool near(int a, int b)
{
    return std::abs(a - b) <= 3;
}

void untouched_walls()
{
    for (int texture = 0; texture < Classes; ++texture)
        for (int k = 0; k < KindCount; ++k)
        {
            Geometries[k][texture] = wall_geometry(Kinds[k], Grey[texture]);
            Flags[k][texture] = Geometries[k][texture]->flags;
            for (int i = 0; i < Walls; ++i)
                Objects[k][texture][i] = wall(Geometries[k][texture], i);
        }
    const int order[Walls] = {0, 1, 2, 3};
    Color seen[Walls][Parts];
    for (int texture = 0; texture < Classes; ++texture)
        for (int k = 0; k < KindCount; ++k)
        {
            bool grey = true;
            for (int n = 0; n < 2; ++n)
                draw(Objects[k][texture], order, false, seen);
            for (int i = 0; i < Walls; ++i)
                for (int part = 0; part < Parts; ++part)
                {
                    const int *c = seen[i][part].c;
                    Light[k][texture][i][part] = c[0];
                    grey = grey && c[0] > 20 && near(c[0], c[1]) && near(c[0], c[2]);
                }
            char text[200];
            snprintf(text, sizeof text, "%s, %s texture: drawn, light %d and %d", Kinds[k].name, texture ? "camnormals" : "ordinary", seen[0][0].c[0], seen[0][1].c[0]);
            check(grey, text);
        }
}

void dressed_walls(int rounds)
{
    namespace game = mcsamp::game;
    int wrong[KindCount] = {}, drawn[KindCount] = {}, told = 0;
    unsigned seed = 1;
    for (int round = 0; round < rounds; ++round)
    {
        CObject *row[Walls];
        int kind[Walls], own[Walls], order[Walls] = {0, 1, 2, 3};
        const bool fading = round % 3 == 2;
        const Dress *dress[Walls][Parts];
        for (int i = 0; i < Walls; ++i)
        {
            kind[i] = rand_r(&seed) % KindCount, own[i] = rand_r(&seed) % Classes;
            row[i] = Objects[kind[i]][own[i]][i];
            std::swap(order[i], order[rand_r(&seed) % Walls]);
            for (int part = 0; part < Parts; ++part)
            {
                // semasa pudar GTA sendiri melupakan lut sinar objek selepas satu bahannya yang lut sinar (emu_DisableAlphaModulate)
                const Dress *d = dress[i][part] = &Dresses[rand_r(&seed) % (fading ? DressCount - 1 : DressCount)];
                RwTexture *t = NULL;
                if (d->green == Blank)
                    t = game::blank_texture();
                else if (d->green == Text)
                {
                    uint8_t image[16 * 16 * 4];
                    for (int n = 0; n < 16 * 16; ++n)
                        image[n * 4] = 0, image[n * 4 + 1] = 200, image[n * 4 + 2] = 0, image[n * 4 + 3] = 255;
                    t = game::text_texture_find(7);
                    if (!t)
                        t = game::text_texture_create(7, 16, 16, image);
                }
                else if (d->green >= 0)
                    t = Green[d->green], t->refCount++;
                if (t || d->abgr)
                    game::materials_set(row[i], part, t, d->abgr);
            }
        }
        Color seen[Walls][Parts];
        draw(row, order, fading, seen);
        for (int i = 0; i < Walls; ++i)
        {
            for (int part = 0; part < Parts; ++part)
            {
                const Dress *d = dress[i][part];
                const int texture = d->green < 0 ? own[i] : d->green == CameraNormals ? CameraNormals : Ordinary;
                bool good = true;
                int want[3];
                for (int k = 0; k < 3; ++k)
                {
                    want[k] = d->green >= 0 && k != 1 ? 0 : Light[kind[i]][texture][i][part];
                    if (d->abgr)
                        want[k] = want[k] * (int)((d->abgr >> (8 * k)) & 0xFF) / 255;
                    if (d->abgr && d->abgr >> 24 != 0xFF)
                        want[k] = (want[k] * (int)(d->abgr >> 24) + (k == 2 ? Sky : 0) * (255 - (int)(d->abgr >> 24))) / 255;
                    if (d->green == Blank)
                        want[k] = k == 2 ? Sky : 0;
                    good = good && near(seen[i][part].c[k], want[k]);
                }
                drawn[kind[i]]++;
                wrong[kind[i]] += !good;
                if (!good && ++told <= 12)
                    printf("     round %d%s, order %d %d %d %d, wall %d (%s, %s), part %d %s: %d %d %d, expected %d %d %d\n", round, fading ? " fading" : "", order[0], order[1],
                           order[2], order[3], i, Kinds[kind[i]].name, own[i] ? "camnormals" : "ordinary", part, d->name, seen[i][part].c[0], seen[i][part].c[1],
                           seen[i][part].c[2], want[0], want[1], want[2]);
            }
            game::materials_clear(row[i]);
        }
    }
    for (int k = 0; k < KindCount; ++k)
    {
        char text[200];
        snprintf(text, sizeof text, "%s: %d of %d surfaces have the colour the server gave them", Kinds[k].name, drawn[k] - wrong[k], drawn[k]);
        check(!wrong[k], text);
    }
}

// geometri dikongsi semua salinan model: selepas dilukis semuanya mesti macam asal
void models_as_before()
{
    bool same = true;
    for (int k = 0; k < KindCount; ++k)
        for (int texture = 0; texture < Classes; ++texture)
        {
            const RpGeometry *g = Geometries[k][texture];
            same = same && g->flags == Flags[k][texture];
            for (int part = 0; part < Parts; ++part)
            {
                const RpMaterial *m = g->matList.materials[part];
                same = same && m->texture == Grey[texture] && m->color.red == Kinds[k].own_colour && m->color.alpha == 255;
            }
        }
    check(same, "models are as they were before");
}
}  // namespace

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (!open_screen())
    {
        printf("FAIL no OpenGL ES here (apt: libgles-dev libegl-dev libgl1-mesa-dri)\n");
        return 1;
    }
    printf("%s, %s\n", glGetString(0x1F01), glGetString(0x1F02));
    RenderQueue::Initialize();
    check(RwEngineInit(psGetMemoryFunctions(), 0, 4 << 20), "RwEngineInit");
    check(PluginAttach(), "all plugins of the game attached");
    RwEngineOpenParams params = {};
    check(RwEngineOpen(&params), "RwEngineOpen");
    check(RwEngineStart(), "RwEngineStart");
    RsGlobal.screenWidth = RsGlobal.screenHeight = Size;
    Scene.camera = CameraCreate(Size, Size, TRUE);
    check(Scene.camera != NULL, "camera");
    RwBBox box = {{1000, 1000, 1000}, {-1000, -1000, -1000}};
    Scene.world = RpWorldCreate(&box);
    RpWorldAddCamera(Scene.world, Scene.camera);
    RwCameraSetFarClipPlane(Scene.camera, 200.0f);
    RwCameraSetNearClipPlane(Scene.camera, 0.5f);
    RwV2d window = {0.5f, 0.5f};
    RwCameraSetViewWindow(Scene.camera, &window);
    LightsCreate(Scene.world);
    check(CCustomBuildingRenderer::Initialise(), "building pipelines");
    RwMatrix *m = RwFrameGetMatrix(RwCameraGetFrame(Scene.camera));
    m->right = {-1, 0, 0}, m->up = {0, 0, 1}, m->at = {0, 1, 0}, m->pos = {0, 0, 0};
    RwMatrixUpdate(m);
    RwFrameUpdateObjects(RwCameraGetFrame(Scene.camera));

    CPools::Initialise();
    CPlaceable::InitMatrixArray();
    CModelInfo::Initialise();
    CTempColModels::Initialise();
    CBaseModelInfo *model = CModelInfo::AddAtomicModel(18000);
    model->SetColModel(&CTempColModels::ms_colModelPed1, false);
    model->SetLodDistance(300.0f);
    model->SetAlpha(255);
    AmbientLightColourForFrame = {0.15f, 0.15f, 0.15f, 1.0f};
    AmbientLightColourForFrame_PedsCarsAndObjects = {0.5f, 0.5f, 0.5f, 1.0f};
    DirectionalLightColourForFrame = {0.4f, 0.4f, 0.4f, 1.0f};
    DirectionalLightColourFromDay = {0.5f, 0.5f, 0.5f, 1.0f};
    pDirect->isMainLight = TRUE;
    emu_glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
    TheCamera.LODDistMultiplier = 1.0f;
    CRenderer::ms_fFarClipPlane = 1000.0f;
    for (int texture = 0; texture < Classes; ++texture)
    {
        Grey[texture] = texture_of(200, 200, 200), Green[texture] = texture_of(0, 200, 0);
        if (texture == CameraNormals)
            Grey[texture]->raster->privateFlags |= rwRASTERCAMERANORMALS, Green[texture]->raster->privateFlags |= rwRASTERCAMERANORMALS;
    }
    untouched_walls();
    dressed_walls(600);
    models_as_before();
    printf("draw_check: %d checks failed\n", Failed);
    return Failed != 0;
}
