// C++, source/samp/game_mobile/model_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Model yang jambatan perlukan sekarang juga: skin, kenderaan, keretapi, senjata, objek di tangan, komponen. Ikut arahan
// skrip REQUEST_MODEL + LOAD_ALL_MODELS_NOW (client lama CStreaming::TryLoadModel, SA-MP PC RequestModel +
// LoadRequestedModels), dengan kunci STRFLAG_MISSION_REQUIRED yang dipasang juga pada model yang sudah ada.
//
// Kenapa kunci tu wajib: GTA simpan paling banyak desiredNumVehiclesLoaded model kenderaan (22, telefon lemah 16). Setiap model
// kenderaan baru membuang satu yang belum dipakai siapa-siapa, atau dibuang sendiri kalau semua sedang dipakai. Tanpa kunci,
// lokomotif yang baru dimuat boleh hilang semasa gerabaknya dimuat, dan CTrain dibina atas model kosong (crash di telefon
// 23 Dis 2026, server UIF). Lepas entiti dibina ia pegang rujukan model sendiri, jadi kunci dilepas (release_model).
#include "remote_gta.h"

#include "Code/Core/Timer.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Renderer/Streaming.h"

namespace mcsamp
{
namespace game
{
bool require_model(int model)
{
    if (model < 0 || model >= NUM_MODEL_INFOS || !CModelInfo::GetModelInfo(model))
        return false;
    // dua kali: LoadAllRequestedModels berhenti selepas bilangan bacaan tertentu bila senarai permintaan panjang
    for (int i = 0; i < 2; ++i)
    {
        CStreaming::RequestModel(model, STRFLAG_MISSION_REQUIRED | STRFLAG_FORCE_LOAD);
        if (CStreaming::HasModelLoaded(model))
            return true;
        CTimer::Suspend();
        CStreaming::LoadAllRequestedModels(false);
        CTimer::Resume();
    }
    if (CStreaming::HasModelLoaded(model))
        return true;
    CStreaming::RemoveModel(model);  // tiada dalam arkib / fail rosak: jangan tinggal dalam senarai permintaan
    return false;
}

void release_model(int model)
{
    if (model >= 0 && model < NUM_MODEL_INFOS && CModelInfo::GetModelInfo(model))
        CStreaming::SetMissionDoesntRequireModel(model);
}
}  // namespace game
}  // namespace mcsamp
