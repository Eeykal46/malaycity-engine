// C++, source/samp/game_mobile/engine_limits_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Had enjin GTA mudah alih yang terlalu kecil untuk server SA-MP (audit S0-S14, 22 Dis 2026). SA-MP PC (samp.dll R5) dan
// client Android lama besarkan had yang sama dengan tampalan memori; kita guna pintu (source/doors/mc_doors.h). SA-MP OFF:
// semua nilai GTA asal.
#include "mc_doors.h"
#include "mc_samp.h"
#include "private_member.h"
#include "remote_gta.h"

#include "Code/Renderer/Streaming.h"

#include <cstdint>
#include <cstdlib>

#ifdef __APPLE__
#include <sys/sysctl.h>
#include <sys/types.h>
#else
#include <unistd.h>
#endif

bool IsLowSpecDevice();  // src/texdb/batexdb_runtime.cpp

namespace
{
struct VehicleModelLimit  // CStreaming::desiredNumVehiclesLoaded, peribadi (private_member.h)
{
    typedef int32 *type;
    friend type member_of(VehicleModelLimit);
};
template struct Grant<VehicleModelLimit, &CStreaming::desiredNumVehiclesLoaded>;

constexpr uint64_t Megabyte = 1024ull * 1024ull;

uint64_t device_memory()
{
#ifdef __APPLE__
    uint64_t bytes = 0;
    size_t size = sizeof(bytes);
    if (sysctlbyname("hw.memsize", &bytes, &size, nullptr, 0) == 0)
        return bytes;
    return 0;
#else
    const long pages = sysconf(_SC_PHYS_PAGES), page = sysconf(_SC_PAGESIZE);
    return pages > 0 && page > 0 ? (uint64_t)pages * (uint64_t)page : 0;
#endif
}
}  // namespace

// CStreaming::Init2. GTA mudah alih beri 50 MB (15 MB telefon lemah) untuk model + tekstur; SA-MP PC tukar ikut RAM
// (sampai 1 GB), client Android lama 128..512 MB. 50 MB penuh dengan skin pemain + kenderaan + objek server: model
// dibuang dan dimuat semula tak henti (objek hilang timbul, tersekat). Senarai entiti bermodel 1500 -> 12000 macam PC
// (dalam patch pintu): bila penuh GTA buang model entiti lain yang masih nampak.
extern "C" int mc_samp_streaming_limits(unsigned int *memory)
{
    if (!mc_samp_active() || !memory)
        return 0;
    const uint64_t ram = device_memory() / Megabyte;
    // RAM yang dilapor kurang sedikit dari label telefon (sebahagian disimpan kernel)
    unsigned int mb = 96;
    if (ram >= 5000)
        mb = 512;
    else if (ram >= 3400)
        mb = 384;
    else if (ram >= 2400)
        mb = 256;
    else if (ram >= 1500)
        mb = 128;
    mc_samp_log("streaming memory %u MB -> %u MB (device memory %u MB), entities with a model 1500 -> 12000",
                (unsigned)(*memory / Megabyte), mb, (unsigned)ram);
    *memory = (unsigned int)(mb * Megabyte);
    return 1;
}

// CVehicleModelInfo::SetupCommonData: satu VehicleStruct setiap model kenderaan yang dimuat. Pool 50 cukup untuk trafik
// GTA; server boleh letak semua 212 model berdekatan. Pool penuh: operator new pulang NULL, GTA tulis ke alamat 0.
extern "C" int mc_samp_vehicle_structs(int gta_size)
{
    if (!mc_samp_active())
        return gta_size;
    constexpr int Size = 512;  // client Android lama
    mc_samp_log("pool VehicleStruct %d -> %d (more than %d vehicle models loaded at once)", gta_size, Size, gta_size);
    return Size;
}

// RenderQueue::RenderQueue: thread game tulis arahan lukis ke penimbal bulat 1 MB (512 KB telefon lemah). Kemas kini
// verteks yang lebih besar dari baki penimbal (RQVertexBuffer::Update) ditulis tanpa semak had. Client Android lama 16 MB.
extern "C" void mc_samp_render_queue(char **start, char **end)
{
    if (!mc_samp_active() || !start || !end || !*start)
        return;
    const size_t old_size = (size_t)(*end - *start);
    const size_t size = (IsLowSpecDevice() ? 8 : 16) * (size_t)Megabyte;
    char *bigger = (char *)malloc(size);
    if (!bigger)
    {
        mc_samp_log("render queue: %u MB not available, keeping %u KB", (unsigned)(size / Megabyte),
                    (unsigned)(old_size / 1024));
        return;
    }
    free(*start);
    *start = bigger;
    *end = bigger + size;
    mc_samp_log("render queue %u KB -> %u MB", (unsigned)(old_size / 1024), (unsigned)(size / Megabyte));
}

// Frame pertama dunia SA-MP (selepas CStreaming::Init2 tetapkan had tu). GTA simpan paling banyak 22 model kenderaan (telefon lemah
// 16) dan buang yang selebihnya; cukup untuk trafik, tapi server letak berpuluh jenis kenderaan di satu tempat, jadi model dimuat dan dibuang
// tak henti. Client Android lama matikan semakan had tu (game/Streaming.cpp ProcessLoadingChannel). Memori tetap terhad: model
// yang tiada siapa guna dibuang bila had memori streaming di atas penuh (CStreaming::MakeSpaceFor).
namespace mcsamp
{
namespace game
{
void vehicle_model_limit()
{
    int32 &limit = *member_of(VehicleModelLimit());
    mc_samp_log("vehicle models kept in memory: limit %d -> none (only the streaming memory limit)", (int)limit);
    limit = 1000;  // senarai GTA sendiri paling banyak 23, jadi had ni tak pernah dicapai
}
}  // namespace game
}  // namespace mcsamp
