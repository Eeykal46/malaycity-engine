// C++, tools/gta_harness/sound_check.cpp, Linux x86_64 (dibina oleh run.sh).
// S17: jambatan bunyi (sound_gta.cpp) + pintu #141 - #144 atas kod bunyi GTA SEBENAR: CAEScriptAudioEntity (018C, 03CF -
// 03D7), CAEAmbienceTrackManager, CAERadioTrackManager, CAEPoliceScannerAudioEntity, CAEWeatherAudioEntity. Yang palsu
// cuma peranti di bawahnya (di sini): lagu "dimainkan" = nombor trek + keadaan, bunyi "dimainkan" = satu baris senarai.
// Tiada fail data bunyi. Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/harness.h"

#include "source/samp/core/game.h"
#include "source/samp/core/sounds.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Audio/AEAmbienceTrackManager.h"
#include "Code/Audio/AEAudioHardware.h"
#include "Code/Audio/AECutsceneTrackManager.h"
#include "Code/Audio/AEPoliceScannerAudioEntity.h"
#include "Code/Audio/AERadioTrackManager.h"
#include "Code/Audio/AESoundManager.h"
#include "Code/Audio/AEStreamingChannel.h"
#include "Code/Audio/AEVehicleAudioEntity.h"
#include "Code/Audio/AEWeatherAudioEntity.h"
#include "Code/Audio/AudioEngine.h"
#include "Code/Audio/AudioTracks.h"
#include "Code/Audio/PC/GameAudioEvents.h"
#include "Code/Audio/PC/ScriptAudioEvents.h"
#include "Code/Audio/PC/SoundBankSlots.h"
#include "Code/Audio/PC/SoundBanks.h"
#include "Code/Audio/PC/Sounds.h"
#include "Code/Audio/RadioStations.h"
#include "Code/Collision/TempColModels.h"
#include "Code/Control/entryexits.h"
#include "Code/Control/shopping.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Game.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/Wanted.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Core/zones.h"
#include "Code/FrontEnd/Frontend.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PedType.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/RwStuff/setup.h"
#include "Code/Task/TaskPlayer.h"
#include "OSWrapper/OS_BASE/OS/OSFile.h"

#include <sys/wait.h>

namespace game = mcsamp::game;

static int Failed;
static bool Muted;             // PlayerPlaySound 1
static bool ScriptSounds;      // audio/SFX/SCRIPT.osw ada
static bool ShopData;          // data/shopping.dat ada
static bool SampOn = true;

static void check(bool ok, const char *format, ...)
{
    va_list a;
    va_start(a, format);
    printf("%s ", ok ? "PASS" : "FAIL");
    vprintf(format, a);
    printf("\n");
    va_end(a);
    Failed += !ok;
}

// ---- teras
namespace mcsamp
{
bool weather_sounds_muted()
{
    return Muted;
}
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return SampOn;
}
extern "C" int mc_samp_on(void)
{
    return SampOn;
}

// ---- fail data
OSFileError OS_FileOpen(OSFileDataArea, OSFile *file, const char *name, OSFileAccessType)
{
    const bool there = (ScriptSounds && !strcmp(name, "AUDIO\\SFX\\SCRIPT.osw")) || (ShopData && !strcmp(name, "data\\shopping.dat"));
    *file = (OSFile)&Failed;
    return there ? OSFE_NoError : (OSFileError)1;
}
static std::string Loaded;  // CShopping::LoadShop
void CShopping::LoadShop(const char *name)
{
    Loaded = name;
}

// ---- peranti: satu saluran lagu
struct
{
    int id = -1, status = STREAM_STATUS_STOPPED, plays = 0;
    bool audible = false;
    bool pack_missing = false;
} Music;
long int CAEAudioHardware::GetTrackPlayTime()
{
    return Music.status;
}
long int CAEAudioHardware::GetTrackLengthMs()
{
    return 180000;
}
int CAEAudioHardware::GetActiveTrackID()
{
    return Music.id;
}
int CAEAudioHardware::GetPlayingTrackID()
{
    return Music.id;
}
void CAEAudioHardware::PlayTrack(unsigned int id, int, unsigned int, char, bool, bool)
{
    Music.id = (int)id;
    Music.status = Music.pack_missing ? STREAM_STATUS_NO_TRACK : STREAM_STATUS_READY;
    ++Music.plays;
}
void CAEAudioHardware::StartTrackPlayback()
{
    Music.status = 1000;
    Music.audible = true;
}
void CAEAudioHardware::StopTrack()
{
    if (Music.status != STREAM_STATUS_NO_TRACK)
        Music.status = STREAM_STATUS_STOPPED;
    Music.audible = false;
}
void CAEAudioHardware::SetChannelFlags(Int16, UInt16, Int16)
{
}
void CAEAudioHardware::SetChannelVolume(Int16, UInt16, float, Bool8)
{
}
void CAEAudioHardware::SetChannelFrequencyScalingFactor(Int16, UInt16, float)
{
}
void CAEAudioHardware::SetBassSetting(Int8, float)
{
}
static int RetuneStops, LastFrontend;
void CAudioEngine::ReportFrontendAudioEvent(tAudioEvent event, float, float)
{
    RetuneStops += event == AUDIO_EVENT_FRONTEND_RADIO_RETUNE_STOP;
    LastFrontend = event;
}

// ---- peranti: bank + bunyi
struct Request
{
    int slot, sound, flags;
    CVector pos;
};
static std::vector<Request> Sounds;
static int LoadedBank = -1, LoadedSound = -1, LoadingFrames;
CAESound *CAESoundManager::RequestNewSound(CAESound *s)
{
    Sounds.push_back({s->GetBankSlotID(), s->GetSoundID(), s->GetEnvironment(), *s->GetpPosition()});
    static CAESound playing;
    return &playing;
}
void CAESoundManager::CancelSoundsInBankSlot(Int16, Bool8)
{
}
Bool8 CAEAudioHardware::IsSoundBankLoaded(UInt16, Int16 slot)
{
    return slot < SND_BANK_SLOT_MISSION1 || slot > SND_BANK_SLOT_MISSION4;
}
void CAEAudioHardware::LoadSound(UInt16 bank, UInt16 sound, Int16)
{
    LoadedBank = bank;
    LoadedSound = sound;
    LoadingFrames = 2;
}
UInt8 CAEAudioHardware::GetSoundLoadingStatus(UInt16 bank, UInt16 sound, Int16)
{
    return bank == LoadedBank && sound == LoadedSound && LoadingFrames-- <= 0;
}

// ---- radio polis: ayat yang akan disebut
static std::vector<int> Crime, LastSeen;  // bank * 1000 + bunyi, -1 = kosong
static int Dialogues;
void CAEPoliceScannerAudioEntity::PlayPoliceScannerDialogue(tScannerSlot *crime, tScannerSlot *seen)
{
    ++Dialogues;
    Crime.clear();
    LastSeen.clear();
    for (int i = 0; i < NUM_SCANNER_SLOTS; ++i)
    {
        Crime.push_back(crime[i].BankID < 0 ? -1 : crime[i].BankID * 1000 + crime[i].SoundID);
        LastSeen.push_back(seen[i].BankID < 0 ? -1 : seen[i].BankID * 1000 + seen[i].SoundID);
    }
}
static int word(int bank, int sound)
{
    return bank * 1000 + sound;
}

static CPed *Own;
static void start_game()
{
    static RwMatrix work[2];
    static float volumes[60000];
    static CPedStats stats;
    CPools::Initialise();
    CPlaceable::InitMatrixArray();
    CModelInfo::Initialise();
    CTempColModels::Initialise();
    CModelInfo::AddPedModel(0)->SetColModel(&CTempColModels::ms_colModelPed1, false);
    CGame::m_pWorkingMatrix1 = &work[0];
    CGame::m_pWorkingMatrix2 = &work[1];
    CTimer::m_snTimeInMilliseconds = 100000;
    CTimer::ms_fTimeStep = 50.0f / 30.0f;
    CAEAudioEntity::m_pAudioEventVolumes = (decltype(CAEAudioEntity::m_pAudioEventVolumes))volumes;
    TheCamera.SetPosition(CVector(100.0f, 90.0f, 25.0f));
    TheCamera.DistanceToWater = 5000.0f;
    Own = new CPed(PEDTYPE_PLAYER1);
    Own->m_pPedStats = &stats;
    Own->SetModelIndexNoCreate(0);
    Own->SetPosition(CVector(100.0f, 100.0f, 20.0f));
    Own->GetPedIntelligence()->AddTaskDefault(new CTaskSimplePlayerOnFoot(), false);
    Own->m_pPlayerData = &CWorld::Players[0].PlayerPedData;
    Own->m_pPlayerData->AllocateData();
    CWorld::Players[0].pPed = (CPlayerPed *)Own;
    CTheZones::Init();
    char info[] = "GAN1", text[] = "GAN";
    CTheZones::CreateZone(info, ZONE_NAVIGATION, 0.0f, 0.0f, -100.0f, 400.0f, 400.0f, 100.0f, LEVEL_GENERIC, text);
    AERadioTrackManager.Initialise(0);
    AEAmbienceTrackManager.Initialise(0);
    AECutsceneTrackManager.Initialise(0);
    FrontEndMenuManager.m_MainMenu = false;
}

// satu frame: kerja teras (senyapkan radio bila stream main), kemudian CAudioEngine::Service untuk lagu
static void frame(int n, bool stream = false)
{
    while (n-- > 0)
    {
        CTimer::m_snTimeInMilliseconds += 33;
        if (stream)
            game::radio_silence();
        AERadioTrackManager.Service(AEAudioHardware.GetTrackPlayTime());
        AEAmbienceTrackManager.Service(AEAudioHardware.GetTrackPlayTime());
    }
}

static void game_sounds()
{
    printf("---- PlayerPlaySound 1000 .. 1999\n");
    game::sound_at(1056, 0.0f, 0.0f, 0.0f);
    check(LastFrontend == AUDIO_EVENT_FRONTEND_RACE_321 && Sounds.empty(), "1056: the race countdown beep, in both ears");
    game::sound_at(1147, 0.0f, 0.0f, 0.0f);
    check(Sounds.size() == 1 && (Sounds[0].flags & SOUND_FRONT_END), "1147 at 0 0 0: one sound, in both ears");
    Sounds.clear();
    game::sound_at(1132, 105.0f, 100.0f, 20.0f);
    check(Sounds.size() == 1 && !(Sounds[0].flags & SOUND_FRONT_END) && Sounds[0].pos.x == 105.0f, "1132: one sound at its place (%.0f %.0f %.0f)",
          Sounds.empty() ? 0.0f : Sounds[0].pos.x, Sounds.empty() ? 0.0f : Sounds[0].pos.y, Sounds.empty() ? 0.0f : Sounds[0].pos.z);
    Sounds.clear();
    for (int id = 1000; id < 2000; ++id)
        game::sound_at(id, 105.0f, 100.0f, 20.0f);
    check(true, "every number from 1000 to 1999: no crash (%d sounds)", (int)Sounds.size());
    Sounds.clear();
    AEAmbienceTrackManager.Reset();  // antara 1000..1196 ada "lagu mula"
    CAEVehicleAudioEntity::EnableHelicoptors();

    printf("---- PlayerPlaySound 2000 and up\n");
    check(game::mission_sound_load(3200, 100.0f, 105.0f, 20.0f), "3200 accepted");
    check(LoadedBank == SND_BANK_SCRIPT_AIR_HORN && LoadedSound == SND_SCRIPT_AIR_HORN__AIR_HORN_L, "it is the air horn (bank %d, sound %d)",
          LoadedBank, LoadedSound);
    int waited = 0;
    while (!game::mission_sound_ready() && waited < 10)
        ++waited;
    game::mission_sound_play();
    check(waited == 2 && Sounds.size() == 1 && Sounds[0].slot == SND_BANK_SLOT_MISSION1 && Sounds[0].pos.y == 105.0f &&
              !(Sounds[0].flags & SOUND_FRONT_END), "plays at its place when it is loaded");
    Sounds.clear();
    check(game::mission_sound_load(21000, 0.0f, 0.0f, 0.0f) && LoadedBank == SND_BANK_SCRIPT_KEYPAD, "another one right after it (the old one is dropped)");
    while (!game::mission_sound_ready())
        ;
    game::mission_sound_play();
    check(Sounds.size() == 1 && (Sounds[0].flags & SOUND_FRONT_END), "0 0 0 = in both ears");
    game::mission_sound_clear();
    check(!game::mission_sound_load(45401, 0.0f, 0.0f, 0.0f) && !game::mission_sound_load(1999, 0.0f, 0.0f, 0.0f), "numbers outside the table refused");
    Sounds.clear();
}

static void music()
{
    printf("---- PlayerPlaySound 2 .. 999\n");
    frame(5);
    check(Music.plays == 0, "quiet before");
    game::mission_track(147);
    frame(5);
    check(Music.audible && Music.id == 147 && Music.plays == 1, "147 plays (track %d)", Music.id);
    game::mission_track(146);
    frame(10);
    check(Music.audible && Music.id == 146, "146 takes over");
    game::mission_track(0);
    frame(10);
    check(!Music.audible && !AudioEngine.IsAmbienceTrackActive(), "0 stops it");
    game::sound_at(1187, 0.0f, 0.0f, 0.0f);
    frame(5);
    check(Music.audible && Music.id == AUDIO_TRACK_AMBIENCE_PLANE_AWARD, "script sound 1187 (login music of many servers) plays its track");
    game::mission_track(0);  // sama masa putus sambungan
    frame(10);
    check(!Music.audible, "and is stopped the same way");
    // pintu #143 + #144: pek lagu tiada dalam data telefon
    Music.pack_missing = true;
    game::mission_track(147);
    frame(10);
    game::mission_track(0);
    frame(10);
    check(!Music.audible && !AudioEngine.IsAmbienceTrackActive(), "a track that is not on the phone: silent, and the music manager is free again");
    SampOn = false;
    game::mission_track(147);
    frame(10);
    game::mission_track(0);
    frame(10);
    check(AudioEngine.IsAmbienceTrackActive(), "(without SA-MP GTA keeps its own way: stuck)");
    SampOn = true;
    frame(2);
    Music.pack_missing = false;
    Music.status = STREAM_STATUS_STOPPED;
    game::mission_track(147);
    frame(5);
    check(Music.audible && Music.id == 147, "the next track plays");
    game::mission_track(0);
    frame(5);
}

static tVehicleAudioSettings vehicle_with(int station)
{
    tVehicleAudioSettings s;
    memset(&s, 0, sizeof(s));
    s.RadioType = AE_RADIO;
    s.RadioStation = station;
    return s;
}

static void radio()
{
    printf("---- vehicle radio during PlayAudioStreamForPlayer\n");
    AudioEngine.SetMusicMasterVolume(80);  // slider GTA mobile 0..100, lalai 80
    check(game::radio_volume() == 1.25f, "radio volume from the settings: %.2f", game::radio_volume());
    tVehicleAudioSettings car = vehicle_with(RS_COUNTRY), other = vehicle_with(RS_REGGAE), quiet = vehicle_with(RS_OFF);
    CAEVehicleAudioEntity::s_pVehicleAudioSettingsForRadio = &car;
    AudioEngine.StartRadio(&car);
    frame(5);
    check(Music.audible && AudioEngine.GetCurrentRadioStationID() == RS_COUNTRY, "in a car: country station plays");
    AudioEngine.StartRadio(RS_TALK, 0);  // pemain tukar stesen
    frame(5);
    check(Music.audible && AudioEngine.GetCurrentRadioStationID() == RS_TALK, "the player tunes to the talk station");
    int loud = 0;
    for (int i = 0; i < 60; ++i)
    {
        frame(1, true);
        loud += i >= 3 && Music.audible;
    }
    check(loud == 0 && !AudioEngine.IsRadioOn() && RetuneStops > 0, "server stream: silent within 3 frames and stays silent");
    const int plays = Music.plays;
    CAEVehicleAudioEntity::s_pVehicleAudioSettingsForRadio = &other;
    AudioEngine.StartRadio(&other);  // naik kenderaan lain semasa stream
    loud = 0;
    for (int i = 0; i < 60; ++i)
    {
        frame(1, true);
        loud += Music.audible;
    }
    check(loud == 0 && Music.plays == plays && other.RadioStation == RS_REGGAE, "another car during the stream: silent, its station is kept");
    game::radio_restore();
    frame(5);
    check(Music.audible && AudioEngine.GetCurrentRadioStationID() == RS_REGGAE, "stream over: the reggae station of that car plays");
    AudioEngine.StopRadio(&other, false);
    CTimer::m_snTimeInMilliseconds += 200000;  // luar tetingkap "stesen kenderaan terakhir" GTA
    CAEVehicleAudioEntity::s_pVehicleAudioSettingsForRadio = &car;
    frame(5);
    AudioEngine.StartRadio(&car);
    frame(5);
    check(Music.audible && AudioEngine.GetCurrentRadioStationID() == RS_TALK, "back in the first car: the chosen talk station was remembered");
    frame(5, true);
    CAEVehicleAudioEntity::s_pVehicleAudioSettingsForRadio = NULL;  // turun semasa stream
    game::radio_restore();
    frame(5);
    check(!Music.audible && !AudioEngine.IsRadioOn(), "on foot when the stream ends: stays silent");
    CAEVehicleAudioEntity::s_pVehicleAudioSettingsForRadio = &quiet;
    AudioEngine.StartRadio(&quiet);
    frame(5);
    frame(5, true);
    game::radio_restore();
    frame(5);
    check(!Music.audible && quiet.RadioStation == RS_OFF, "radio switched off by the player: stays off");
    CAEVehicleAudioEntity::s_pVehicleAudioSettingsForRadio = NULL;
}

static void police()
{
    printf("---- PlayCrimeReportForPlayer\n");
    game::CrimeReport r;
    r.crime = 16;
    r.x = 350.0f;  // timur laut kawasan (100 m dari tepi)
    r.y = 350.0f;
    r.z = 10.0f;
    r.vehicle_model = 560;
    r.vehicle_colour = 3;
    check(game::crime_report(r) && Dialogues == 1, "in a red Sultan: spoken");
    check(Crime.size() == 5 && Crime[1] > 0 && Crime[2] == word(SND_BANK_SCRIPT_SCANNER_DIRECTIONS, SND_SCRIPT_SCANNER_DIRECTIONS_NORTH) &&
              Crime[3] == word(SND_BANK_SCRIPT_SCANNER_DIRECTIONS, SND_SCRIPT_SCANNER_DIRECTIONS_EAST) &&
              Crime[4] / 1000 == SND_BANK_SCRIPT_SCANNER_AREAS, "the place: north east of Ganton");
    check(LastSeen.size() == 5 && LastSeen[0] == word(SND_BANK_SCRIPT_SCANNER_INSTRUCTIONS, SND_SCRIPT_SCANNER_INSTRUCTIONS_SUSPECT_LAST_SEEN) &&
              LastSeen[1] == word(SND_BANK_SCRIPT_SCANNER_INSTRUCTIONS, SND_SCRIPT_SCANNER_INSTRUCTIONS_IN_A_) &&
              LastSeen[3] == word(SND_BANK_SCRIPT_SCANNER_COLOURS, 12) && LastSeen[4] / 1000 == SND_BANK_SCRIPT_SCANNER_VEHICLES,
          "suspect last seen in a (colour 12) (vehicle %d)", LastSeen.size() == 5 ? LastSeen[4] % 1000 : -1);
    const int sultan = LastSeen[4];
    r.vehicle_model = 522;
    r.vehicle_colour = 0;
    game::crime_report(r);
    check(LastSeen[1] == word(SND_BANK_SCRIPT_SCANNER_INSTRUCTIONS, SND_SCRIPT_SCANNER_INSTRUCTIONS_ON_A) && LastSeen[3] == -1 &&
              LastSeen[4] != sultan, "a black NRG-500: on a (no colour) (vehicle %d)", LastSeen[4] % 1000);
    int spoken = 0;
    for (int m = 400; m <= 611; ++m)
    {
        r.vehicle_model = m;
        r.vehicle_colour = m & 255;
        game::crime_report(r);
        spoken += LastSeen[4] != -1;
    }
    check(spoken > 150, "every vehicle: %d of 212 have a word", spoken);
    r.vehicle_model = 0;
    game::crime_report(r);
    check(LastSeen == std::vector<int>(5, -1) && Crime[4] / 1000 == SND_BANK_SCRIPT_SCANNER_AREAS, "suspect on foot: only the crime and the place");
    FindPlayerWanted(-1)->m_PoliceScannerAudioEntity.AddAudioEvent(AUDIO_EVENT_CRIME_COMMITTED, CRIME_STEAL_CAR, CVector(200.0f, 200.0f, 10.0f));
    check(LastSeen[4] == word(SND_BANK_SCRIPT_SCANNER_INSTRUCTIONS, SND_SCRIPT_SCANNER_INSTRUCTIONS_ON_FOOT), "GTA's own report is not changed");
    r.x = -2900.0f;
    const int before = Dialogues;
    check(game::crime_report(r) && Dialogues - before <= 1, "outside every named place: nothing breaks");
}

static void weather()
{
    printf("---- PlayerPlaySound 1 (wind and city noise)\n");
    CAEWeatherAudioEntity entity;
    CAESound wind;
    memset((void *)&wind, 0, sizeof(wind));
    wind.SetAudioEvent(4);  // AE_WEATHER_SOUND_WIND_LEFT (AEWeatherAudioEntity.cpp)
    wind.SetEmittedVolume(-60.0f);
    CGame::currArea = AREA_MAIN_MAP;
    for (int i = 0; i < 200; ++i)
        entity.UpdateParameters(&wind, 100);
    const float normal = wind.GetEmittedVolume();
    check(normal > -60.0f, "outside: %.1f dB", normal);
    Muted = true;
    for (int i = 0; i < 40; ++i)
        entity.UpdateParameters(&wind, 100);
    check(wind.GetEmittedVolume() < normal - 10.0f && CGame::currArea == AREA_MAIN_MAP, "after 1: fades (%.1f dB), the area is back to 0", wind.GetEmittedVolume());
    Muted = false;
    for (int i = 0; i < 400; ++i)
        entity.UpdateParameters(&wind, 100);
    check(std::fabs(wind.GetEmittedVolume() - normal) < 6.0f, "after 0: wind again (%.1f dB)", wind.GetEmittedVolume());
}

static void shop()
{
    printf("---- SetPlayerShopName\n");
    check(!Own->m_pLastEntryExit, "no shop before");
    check(game::shop_name("FDPIZA") && Own->m_pLastEntryExit && !strcmp(Own->m_pLastEntryExit->cTitle, "FDPIZA") && Loaded.empty(),
          "FDPIZA set, no shopping.dat = no goods loaded");
    ShopData = true;
    check(game::shop_name("AMMUN1") && !strcmp(Own->m_pLastEntryExit->cTitle, "AMMUN1") && Loaded == "AMMUN1", "AMMUN1 with its goods");
    check(!game::shop_name("bought") && !game::shop_name("TOOLONGNAME") && !strcmp(Own->m_pLastEntryExit->cTitle, "AMMUN1"), "bad names change nothing");
    check(game::shop_name("") && !Own->m_pLastEntryExit && Loaded.empty(), "cleared");
}

int main(int argc, char **)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    LogShown = argc > 1;
    // data tanpa SCRIPT.osw (proses lain: jambatan ingat jawapan pertama)
    fflush(stdout);
    const pid_t child = fork();
    if (!child)
    {
        start_game();
        game::CrimeReport r;
        r.crime = 5;
        r.x = r.y = 100.0f;
        check(!game::mission_sound_load(3200, 0.0f, 0.0f, 0.0f) && LoadedBank == -1 && !game::crime_report(r) && Dialogues == 0,
              "without audio/SFX/SCRIPT.osw: mission sounds and police radio are left out");
        _exit(Failed ? 1 : 0);
    }
    int status = 1;
    waitpid(child, &status, 0);
    Failed += status != 0;
    ScriptSounds = true;
    start_game();
    float p[3] = {0.0f, 0.0f, 0.0f};
    check(game::ped_position(p) && p[0] == 100.0f && p[2] == 20.0f, "own position");
    game_sounds();
    music();
    radio();
    police();
    weather();
    shop();
    printf("%d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
