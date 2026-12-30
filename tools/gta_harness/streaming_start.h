// C++, tools/gta_harness/streaming_start.h, Linux x86_64. Senarai strim model kosong, sama dengan permulaan CStreaming::Init2
// (fungsi asal juga membaca arkib game, yang tiada di sini). Fail yang guna: #define private public dahulu.
#pragma once
#include "source/samp/game_mobile/private_member.h"

#include "Code/Peds/population.h"
#include "Code/Renderer/Streaming.h"

namespace
{
struct StreamNext
{
    typedef int16 CStreamingInfo::*type;
    friend type member_of(StreamNext);
};
struct StreamPrevious
{
    typedef int16 CStreamingInfo::*type;
    friend type member_of(StreamPrevious);
};
template struct Grant<StreamNext, &CStreamingInfo::m_nextIndex>;
template struct Grant<StreamPrevious, &CStreamingInfo::m_prevIndex>;
}  // namespace

inline void start_streaming()
{
    CStreamingInfo *info = CStreaming::ms_aInfoForModel;
    for (int i = 0; i < NUM_RESOURCE_IDS; ++i)
        info[i].Init();
    CStreamingInfo::SetArrayBase(info);
    CStreaming::ms_pStartLoadedList = &info[RESOURCE_ID_LISTS + 0];
    CStreaming::ms_pEndLoadedList = &info[RESOURCE_ID_LISTS + 1];
    CStreaming::ms_pStartRequestedList = &info[RESOURCE_ID_LISTS + 2];
    CStreaming::ms_pEndRequestedList = &info[RESOURCE_ID_LISTS + 3];
    for (int head : {RESOURCE_ID_LISTS + 0, RESOURCE_ID_LISTS + 2})  // kepala senarai -> hujung senarai, kosong
    {
        info[head].*member_of(StreamNext()) = head + 1;
        info[head].*member_of(StreamPrevious()) = -1;
        info[head + 1].*member_of(StreamNext()) = -1;
        info[head + 1].*member_of(StreamPrevious()) = head;
    }
    CStreaming::ms_vehiclesLoaded.Clear();
    CStreaming::ms_numModelsRequested = 0;
    CStreaming::ms_numPriorityRequests = 0;
    CStreaming::ms_memoryUsed = 0;
    for (int i = 0; i < 8; ++i)
        CStreaming::ms_pedsLoaded[i] = -1;
    CStreaming::ms_numPedsLoaded = 0;
}
