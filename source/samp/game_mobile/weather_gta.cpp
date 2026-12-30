// C++, source/samp/game_mobile/weather_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Cuaca luar jadual GTA (audit S0-S14, 22 Dis 2026). SetWeather / SetPlayerWeather hantar u8, GTA ada 23 cuaca (0..22).
// Server awam biasa guna 23..45 (wiki SA-MP: "heat waves", "dark toxic clouds", "black sky") dan nombor besar
// (SetWeather(2009) = 217). SA-MP PC tak semak: jadual warna CTimeCycle dibaca luar hujung, dan jadual bersebelahan
// dalam memori gta_sa.exe bagi rupa yang pemain PC kenal. Susunan memori binari kita lain: warna rawak, dan jarak lukis
// boleh jadi 10 m (skrin penuh kabus). Di sini memori PC tu dibina semula: jadual yang sama, turutan yang sama (alamat
// menurun, 184 sel setiap jadual), diikuti m_NumBoxes, m_bExtraColourOn dan m_CurrentColours. Susunan CColourSet mobile
// sama dengan PC untuk 0xAC bait pertama (semakan di bawah).
#include "mc_doors.h"

#include "Code/Core/TimeCycle.h"
#include "Code/Renderer/weather.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace
{
constexpr int Weathers = TC_NUM_WEATHER_TYPES, Cells = TC_NUM_TIME_SAMPLES * TC_NUM_WEATHER_TYPES;
constexpr int PcColourSet = 0xAC;  // sizeof(CColourSet) PC
constexpr float MinFarClip = 300.0f;  // luar jadual jarak lukis PC sampai 0 / negatif: dunia hilang

static_assert(offsetof(CColourSet, m_nSkyTopRed) == 0x24 && offsetof(CColourSet, m_fSunSize) == 0x3C &&
                  offsetof(CColourSet, m_fFarClip) == 0x50 && offsetof(CColourSet, m_fWaterRed) == 0x68 &&
                  offsetof(CColourSet, m_nHighLightMinIntensity) == 0x9C && offsetof(CColourSet, m_fLODMultiplier) == 0xA8,
              "CColourSet = PC layout");

// turutan PC: alamat paling tinggi (0xB7C3C8) dulu, setiap jadual tepat sebelum jadual di atasnya
enum TableId
{
    AmbientRed, AmbientGreen, AmbientBlue, AmbientRedObj, AmbientGreenObj, AmbientBlueObj,
    SkyTopRed, SkyTopGreen, SkyTopBlue, SkyBottomRed, SkyBottomGreen, SkyBottomBlue,
    SunCoreRed, SunCoreGreen, SunCoreBlue, SunCoronaRed, SunCoronaGreen, SunCoronaBlue,
    SunSize, SpriteSize, SpriteBrightness, ShadowStrength, LightShadowStrength, PoleShadowStrength,
    FarClip, FogStart, LightsOnGround, LowCloudsRed, LowCloudsGreen, LowCloudsBlue,
    FluffyCloudsRed, FluffyCloudsGreen, FluffyCloudsBlue, WaterRed, WaterGreen, WaterBlue, WaterAlpha,
    PostFx1Red, PostFx1Green, PostFx1Blue, PostFx1Alpha, PostFx2Red, PostFx2Green, PostFx2Blue, PostFx2Alpha,
    CloudAlpha, HighLightMinIntensity, WaterFogAlpha, DirectionalMult,
    TableCount
};

const void *const Tables[TableCount] = {
    CTimeCycle::m_nAmbientRed, CTimeCycle::m_nAmbientGreen, CTimeCycle::m_nAmbientBlue,
    CTimeCycle::m_nAmbientRed_Obj, CTimeCycle::m_nAmbientGreen_Obj, CTimeCycle::m_nAmbientBlue_Obj,
    CTimeCycle::m_nSkyTopRed, CTimeCycle::m_nSkyTopGreen, CTimeCycle::m_nSkyTopBlue,
    CTimeCycle::m_nSkyBottomRed, CTimeCycle::m_nSkyBottomGreen, CTimeCycle::m_nSkyBottomBlue,
    CTimeCycle::m_nSunCoreRed, CTimeCycle::m_nSunCoreGreen, CTimeCycle::m_nSunCoreBlue,
    CTimeCycle::m_nSunCoronaRed, CTimeCycle::m_nSunCoronaGreen, CTimeCycle::m_nSunCoronaBlue,
    CTimeCycle::m_fSunSize, CTimeCycle::m_fSpriteSize, CTimeCycle::m_fSpriteBrightness,
    CTimeCycle::m_nShadowStrength, CTimeCycle::m_nLightShadowStrength, CTimeCycle::m_nPoleShadowStrength,
    CTimeCycle::m_fFarClip, CTimeCycle::m_fFogStart, CTimeCycle::m_fLightsOnGroundBrightness,
    CTimeCycle::m_nLowCloudsRed, CTimeCycle::m_nLowCloudsGreen, CTimeCycle::m_nLowCloudsBlue,
    CTimeCycle::m_nFluffyCloudsBottomRed, CTimeCycle::m_nFluffyCloudsBottomGreen, CTimeCycle::m_nFluffyCloudsBottomBlue,
    CTimeCycle::m_fWaterRed, CTimeCycle::m_fWaterGreen, CTimeCycle::m_fWaterBlue, CTimeCycle::m_fWaterAlpha,
    CTimeCycle::m_fPostFx1Red, CTimeCycle::m_fPostFx1Green, CTimeCycle::m_fPostFx1Blue, CTimeCycle::m_fPostFx1Alpha,
    CTimeCycle::m_fPostFx2Red, CTimeCycle::m_fPostFx2Green, CTimeCycle::m_fPostFx2Blue, CTimeCycle::m_fPostFx2Alpha,
    CTimeCycle::m_fCloudAlpha, CTimeCycle::m_nHighLightMinIntensity, CTimeCycle::m_nWaterFogAlpha,
    CTimeCycle::m_nDirectionalMult,
};

constexpr int TableBytes = Cells * (TableCount + 2);  // FarClip + FogStart 16 bit
constexpr int NumBoxesAt = TableBytes, ExtraColourAt = NumBoxesAt + 4, CurrentAt = NumBoxesAt + 32;
constexpr int MaxIndex = Cells - Weathers + 255;
static_assert(CurrentAt + PcColourSet <= TableBytes - Cells + MaxIndex + 16, "tail");

uint8_t Memory[TableBytes - Cells + MaxIndex + 16];
int Start[TableCount];
int Built = -1;  // cuaca yang jadual di atas dibina untuknya (jadual GTA tak berubah lepas dimuat)

void build()
{
    int at = TableBytes;
    for (int t = 0; t < TableCount; t++)
    {
        const int bytes = t == FarClip || t == FogStart ? Cells * 2 : Cells;
        at -= bytes;
        Start[t] = at;
        memcpy(Memory + at, Tables[t], (size_t)bytes);
        if (t == PostFx1Alpha || t == PostFx2Alpha)  // PC simpan dua kali ganda
            for (int i = 0; i < Cells; i++)
                Memory[at + i] = (uint8_t)(Memory[at + i] * 2);
    }
}

float byte_at(TableId t, int index)
{
    return (float)Memory[Start[t] + index];
}

float signed_byte_at(TableId t, int index)
{
    return (float)(int8_t)Memory[Start[t] + index];
}

float short_at(TableId t, int index)
{
    int16_t v;
    memcpy(&v, Memory + Start[t] + index * 2, sizeof(v));
    return (float)v;
}
}  // namespace

extern "C" int mc_samp_weather_colours(void *set, int time, int weather)
{
    if (weather < Weathers || weather > 255 || !mc_samp_on())
        return 0;
    if (Built != weather)
    {
        build();
        Built = weather;
    }
    memcpy(Memory + NumBoxesAt, &CTimeCycle::m_NumBoxes, 4);
    const int32_t extra = CTimeCycle::m_bExtraColourOn ? 1 : 0;
    memcpy(Memory + ExtraColourAt, &extra, 4);
    memcpy(Memory + CurrentAt, (const void *)&CTimeCycle::m_CurrentColours, PcColourSet);

    CColourSet &c = *(CColourSet *)set;
    const int i = time * Weathers + weather;
    c.m_fAmbientRed = byte_at(AmbientRed, i);
    c.m_fAmbientGreen = byte_at(AmbientGreen, i);
    c.m_fAmbientBlue = byte_at(AmbientBlue, i);
    c.m_fAmbientRed_Obj = byte_at(AmbientRedObj, i);
    c.m_fAmbientGreen_Obj = byte_at(AmbientGreenObj, i);
    c.m_fAmbientBlue_Obj = byte_at(AmbientBlueObj, i);
    uint16 *const sky = &c.m_nSkyTopRed;  // 12 warna langit + matahari, turutan sama dengan jadual
    for (int k = 0; k < 12; k++)
        sky[k] = Memory[Start[SkyTopRed + k] + i];
    c.m_fSunSize = signed_byte_at(SunSize, i);
    c.m_fSpriteSize = signed_byte_at(SpriteSize, i);
    c.m_fSpriteBrightness = signed_byte_at(SpriteBrightness, i);
    c.m_nShadowStrength = (Int16)byte_at(ShadowStrength, i);
    c.m_nLightShadowStrength = (Int16)byte_at(LightShadowStrength, i);
    c.m_nPoleShadowStrength = (Int16)byte_at(PoleShadowStrength, i);
    c.m_fFarClip = short_at(FarClip, i);
    if (i >= Cells && c.m_fFarClip < MinFarClip)
        c.m_fFarClip = MinFarClip;
    c.m_fFogStart = short_at(FogStart, i);
    c.m_fLightsOnGroundBrightness = byte_at(LightsOnGround, i);
    uint16 *const clouds = &c.m_nLowCloudsRed;
    for (int k = 0; k < 6; k++)
        clouds[k] = Memory[Start[LowCloudsRed + k] + i];
    float *const water = &c.m_fWaterRed;  // air 4, PostFx 1 + 2 (4 + 4), alfa awan
    for (int k = 0; k < 13; k++)
        water[k] = byte_at((TableId)(WaterRed + k), i);
    c.m_fPostFx1Alpha *= 0.5f;
    c.m_fPostFx2Alpha *= 0.5f;
    c.m_nHighLightMinIntensity = Memory[Start[HighLightMinIntensity] + i];
    c.m_nWaterFogAlpha = Memory[Start[WaterFogAlpha] + i];
    c.m_fDirectionalLightMultiplier = byte_at(DirectionalMult, i) / 100.0f;
    c.m_fLODMultiplier = 1.0f;
    // gred warna (colorcycle.dat) mudah alih sahaja: sel yang sama kalau masih dalam jadual, lain = cerah biasa
    const int cell = i < Cells ? i : time * Weathers + WEATHER_SUNNY_LA;
    c.m_vRedGrade = CTimeCycle::m_vRedGrade[cell / Weathers][cell % Weathers];
    c.m_vGreenGrade = CTimeCycle::m_vGreenGrade[cell / Weathers][cell % Weathers];
    c.m_vBlueGrade = CTimeCycle::m_vBlueGrade[cell / Weathers][cell % Weathers];
    return 1;
}

extern "C" void mc_samp_weather_wind(int old_type, int new_type, float *old_wind, float *new_wind)
{
    // jadual angin GTA 23 cuaca juga; memori PC lepas jadual tu = senarai cuaca (nilai hampir 0): tiada angin
    if (old_type >= Weathers)
        *old_wind = 0.0f;
    if (new_type >= Weathers)
        *new_wind = 0.0f;
}
