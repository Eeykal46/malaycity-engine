// C++, source/samp/game_mobile/sound_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S17 jambatan bunyi (game.h bahagian S17a + S17b), GTA dipanggil ikut nama, tiada hook:
//   RPC 16 PlayerPlaySound: badan arahan skrip yang sama dengan SA-MP PC (018C, 03CF, 03D0, 03D1, 03D7, 040D slot 1) dan
//      CAEAmbienceTrackManager::Play / StopSpecialMissionAmbienceTrack. ID 1: MC_SAMP_WEATHER_SOUND (pintu
//      CAEWeatherAudioEntity::UpdateParameters), kawasan sekarang = interior selama fungsi tu macam PC.
//   RPC 112 PlayCrimeReport: radio polis CWanted pemain sendiri (AddAudioEvent CRIME_COMMITTED). PC ganti pemain dengan
//      ped + kenderaan palsu supaya kenderaan suspek disebut; di sini pintu mc_samp_crime_suspect isi perkataan tu.
//   RPC 33 SetPlayerShopName: CPed::m_pLastEntryExit + CShopping::LoadShop.
//   S17b: radio kenderaan GTA berhenti semasa stream server, kuat radio dari tetapan, menu GTA terbuka.
// Data launcher (Dis 2026) tiada audio/SFX/SCRIPT.osw: ID 2000 ke atas dan radio polis diabaikan dengan log sampai fail tu
// ada (GTA muat bank tanpa pek = medan bunyi tak diisi).
#include "../core/game.h"
#include "../core/sounds.h"

#include "mc_doors.h"
#include "mc_samp.h"
#include "private_member.h"

#include "Code/Audio/AEAmbienceTrackManager.h"
#include "Code/Audio/AEAudioHardware.h"
#include "Code/Audio/AEPoliceScannerAudioEntity.h"
#include "Code/Audio/AERadioTrackManager.h"
#include "Code/Audio/AEVehicleAudioEntity.h"
#include "Code/Audio/AudioEngine.h"
#include "Code/Audio/PC/GameAudioEvents.h"
#include "Code/Audio/PC/SoundBanks.h"
#include "Code/Audio/PC/Sounds.h"
#include "Code/Audio/RadioStations.h"
#include "Code/Control/entryexits.h"
#include "Code/Control/shopping.h"
#include "Code/Core/Game.h"
#include "Code/Core/Wanted.h"
#include "Code/Core/player.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/Peds/PlayerPed.h"
#include "OSWrapper/OS_BASE/OS/OSFile.h"

#include <cstring>
#include <strings.h>

namespace
{
constexpr UInt8 MissionSlot = 0;       // skrip kira dari 1 (SA-MP guna slot 1)
constexpr int MissionEvents = 45401;   // AudioEngineInit_overlay.cpp AUDIO_EVENT_VOLUMES_SIZE: jadual kuat bunyi

// Jadual jenis kenderaan dalam suara radio polis hanya boleh dibaca lewat fungsi peribadi (private_member.h)
struct VehicleSettingsOf
{
    typedef tVehicleAudioSettings (CAEVehicleAudioEntity::*type)(Int16);
    friend type member_of(VehicleSettingsOf);
};
template struct Grant<VehicleSettingsOf, &CAEVehicleAudioEntity::GetVehicleAudioSettings>;

// Stesen baru menunggu yang lama berhenti: stesen "sekarang" radio masih yang lama
struct StationPendingOf
{
    typedef Bool8 CAERadioTrackManager::*type;
    friend type member_of(StationPendingOf);
};
template struct Grant<StationPendingOf, &CAERadioTrackManager::m_bStationChangePending>;

const mcsamp::game::CrimeReport *Suspect;  // laporan server yang sedang dibina
bool RadioSilenced;                        // radio kenderaan yang kita hentikan
CEntryExit ShopEntry;                      // sifar: tiada pasangan, kawasan 0 (GTA baca bila pemain mati)

bool in_game_data(const char *path)
{
    OSFile file = NULL;
    if (OS_FileOpen(OSFDA_Storage, &file, path, OSFAT_Read) != OSFE_NoError)
        return false;
    OS_FileClose(file);
    return true;
}

bool script_sounds()
{
    static int found = -1;  // data tak bertukar semasa app hidup
    if (found < 0)
        found = in_game_data("AUDIO\\SFX\\SCRIPT.osw") ? 1 : 0;
    return found == 1;
}
}  // namespace

namespace mcsamp
{
namespace game
{
void sound_at(int32_t id, float x, float y, float z)
{
    CVector pos(x, y, z);
    AudioEngine.ReportMissionAudioEvent((UInt16)id, pos);
}

void mission_track(int32_t id)
{
    if (id > 0)
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(id);
    else
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
}

bool mission_sound_load(int32_t id, float x, float y, float z)
{
    if (id < 2000 || id >= MissionEvents || !script_sounds())
        return false;
    CVector pos(x, y, z);
    AudioEngine.ClearMissionAudio(MissionSlot);
    AudioEngine.PreloadMissionAudio(MissionSlot, id);
    AudioEngine.SetMissionAudioPosition(MissionSlot, pos);
    return true;
}

bool mission_sound_ready()
{
    return AudioEngine.GetMissionAudioLoadingStatus(MissionSlot) == 1;
}

void mission_sound_play()
{
    AudioEngine.PlayLoadedMissionAudio(MissionSlot);
}

void mission_sound_clear()
{
    AudioEngine.ClearMissionAudio(MissionSlot);
}

bool crime_report(const CrimeReport &r)
{
    CWanted *wanted = FindPlayerPed(-1) ? FindPlayerWanted(-1) : NULL;
    if (!wanted || !script_sounds())
        return false;
    const CVector pos(r.x, r.y, r.z);
    Suspect = &r;
    wanted->m_PoliceScannerAudioEntity.AddAudioEvent(AUDIO_EVENT_CRIME_COMMITTED, (eCrimeType)r.crime, pos);
    Suspect = NULL;
    return true;
}

bool shop_name(const char *name)
{
    CPlayerPed *p = FindPlayerPed(-1);
    // nama pintu masuk GTA = 8 bait dengan penamat. "bought" = senarai barang dibeli: GTA biar jam game tergantung
    if (!p || !name || strlen(name) >= sizeof(ShopEntry.cTitle) || !strcasecmp(name, "bought"))
        return false;
    memset(ShopEntry.cTitle, 0, sizeof(ShopEntry.cTitle));
    strcpy(ShopEntry.cTitle, name);
    p->m_pLastEntryExit = name[0] ? &ShopEntry : NULL;
    if (in_game_data("data\\shopping.dat"))
        CShopping::LoadShop(name);
    return true;
}

float radio_volume()
{
    return AEAudioHardware.GetMusicMasterScalingFactor();
}

float effects_volume()
{
    return AEAudioHardware.GetEffectsMasterScalingFactor();
}

bool menu_open()
{
    return gMobileMenu.IsActive();
}

bool ped_position(float pos[3])
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p)
        return false;
    const CVector &v = p->GetPosition();
    pos[0] = v.x;
    pos[1] = v.y;
    pos[2] = v.z;
    return true;
}

// PC panggil StartRadio(-1, 0) + StopRadio(NULL, 0) setiap frame. Di sini stesen -1 = tulis di luar jadual stesen, jadi
// henti sahaja; bForceStop buang pertukaran stesen yang sedang menunggu (kalau tidak bunyi carian radio berterusan).
void radio_silence()
{
    if (!AudioEngine.IsRadioOn())
        return;
    // stesen yang pemain pilih disimpan dalam kenderaan (GTA buat sama sebelum filem), supaya radio_restore kembali ke situ
    tVehicleAudioSettings *car = CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio();
    const Int8 station = AudioEngine.GetCurrentRadioStationID();
    if (car && car->RadioType == AE_RADIO && station != RS_OFF && station != RS_POLICE_BAND &&
        !(AERadioTrackManager.*member_of(StationPendingOf())))
        car->RadioStation = station;
    AudioEngine.StopRadio(NULL, true);
    AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_RADIO_RETUNE_STOP, 0.0f, 1.0f);
    RadioSilenced = true;
}

void radio_restore()
{
    if (!RadioSilenced)
        return;
    RadioSilenced = false;
    if (AudioEngine.IsVehicleRadioActive())  // masih dalam kenderaan yang ada radio (GTA: sama lepas lagu misi habis)
        AudioEngine.StartRadio(CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio());
}
}  // namespace game
}  // namespace mcsamp

extern "C" int mc_samp_weather_sound_begin(void)
{
    if (!mc_samp_active() || !mcsamp::weather_sounds_muted())
        return -1;
    const int area = CGame::currArea;
    CGame::currArea = (eVisibleArea)1;
    return area;
}

extern "C" void mc_samp_weather_sound_end(int area)
{
    if (area >= 0)
        CGame::currArea = (eVisibleArea)area;
}

// PC: ped palsu dalam kenderaan yang dilaporkan, jadi radio polis sebut "suspect last seen in a <warna> <kenderaan>";
// berjalan kaki = bahagian tu tak disebut (39 bait GTA dibuang). Peraturan perkataan = AddAudioEvent GTA sendiri.
extern "C" void mc_samp_crime_suspect(void *last_seen, const short *type_sounds, const short *colour_sounds,
                                      const unsigned char *coloured_types)
{
    if (!Suspect)
        return;  // laporan GTA sendiri
    tScannerSlot *slots = (tScannerSlot *)last_seen;
    for (int i = 0; i < NUM_SCANNER_SLOTS; ++i)
        slots[i].BankID = slots[i].SoundID = -1;
    if (Suspect->vehicle_model < 400 || Suspect->vehicle_model > 611)
        return;
    static CAEVehicleAudioEntity *table;  // GetVehicleAudioSettings baca jadual statik sahaja
    if (!table)
        table = new CAEVehicleAudioEntity;
    const int type = (table->*member_of(VehicleSettingsOf()))((Int16)Suspect->vehicle_model).VehicleAudioTypeForName;
    if (type < 0 || type >= AE_VAT_END || type_sounds[type] == -1)
        return;
    slots[0].BankID = SND_BANK_SCRIPT_SCANNER_INSTRUCTIONS;
    slots[0].SoundID = SND_SCRIPT_SCANNER_INSTRUCTIONS_SUSPECT_LAST_SEEN;
    slots[1].BankID = SND_BANK_SCRIPT_SCANNER_INSTRUCTIONS;
    slots[1].SoundID = type == AE_VAT_MOPED || type == AE_VAT_BIKE || type == AE_VAT_QUADBIKE || type == AE_VAT_MOWER ||
                               type == AE_VAT_BICYCLE || type == AE_VAT_TRACTOR
                           ? SND_SCRIPT_SCANNER_INSTRUCTIONS_ON_A
                           : SND_SCRIPT_SCANNER_INSTRUCTIONS_IN_A_;
    const int colour = Suspect->vehicle_colour;
    if (coloured_types[type] && colour > 0 && colour < 127 && colour != 6)
    {
        slots[3].BankID = SND_BANK_SCRIPT_SCANNER_COLOURS;
        slots[3].SoundID = colour_sounds[colour];
    }
    slots[4].BankID = SND_BANK_SCRIPT_SCANNER_VEHICLES;
    slots[4].SoundID = type_sounds[type];
}
