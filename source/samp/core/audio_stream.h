// C++, source/samp/core/audio_stream.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S17b: RPC 41 PlayAudioStreamForPlayer + 42 StopAudioStreamForPlayer (lagu / radio internet dari server). PC guna
// bass.dll (berlesen); di sini http_stream + audio_decoder sendiri dalam satu thread latar, PCM ke satu sumber OpenAL
// dalam peranti bunyi game (jambatan audio_out.cpp + sound_gta.cpp). Thread game tak pernah menunggu rangkaian.
#pragma once

#include <cstdint>
#include <string>

class RakClientInterface;

namespace mcsamp
{
void register_audio_stream_rpcs(RakClientInterface *k);
void audio_stream_process(uint32_t now);  // setiap frame bila bersambung, termasuk semasa menu GTA terbuka
void audio_stream_reset();                // putus / gmx / keluar app: henti
bool audio_stream_active();               // stream diminta dan belum habis (radio GTA disenyapkan)

// Kuat bunyi 0..1 (peraturan SA-MP PC): tanpa kedudukan = 0.7 x radio; dengan kedudukan = 0.8 x radio x (1 - d / jarak).
// radio = faktor tetapan GTA: 1 = slider penuh PC (64); GTA mobile 0..1.56 (slider 0..100, lalai 80 = 1.25), jadi nisbah
// stream dengan bunyi game lain kekal sama dengan PC
float audio_stream_volume(float radio, bool use_position, bool has_ped, float d, float distance);

// Ujian fuzz / luar talian: false = stream diterima seperti biasa, tapi tiada thread dan tiada rangkaian
void audio_stream_test_threads(bool enabled);
}  // namespace mcsamp
