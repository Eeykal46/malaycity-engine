// C++, source/samp/core/voice_sound.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Bunyi voice chat (M4): ganti BASS untuk teras SampVoice Plus (source/samp/vendor/sampvoice). Teras tu panggil fungsi bunyi ikut nama BASS
// (jadual svplus/client/BassApi.hpp); setiap fungsi ditulis sendiri di sini. Setiap suara = giliran sampel 48 kHz mono yang teras isi;
// thread bunyi app campur semua suara ke atas bunyi game (kelajuan, kuat, kiri / kanan licin, tiada bunyi "tik" bila suara mula, putus
// atau dibuang). Jarak dan arah dikira oleh teras, sama dengan plugin PC.
#pragma once

#include <cstdint>

namespace mcsamp
{
// Fungsi untuk satu nama ("BASS_StreamCreate"), nullptr = nama tak dikenali / belum disokong.
void *voice_sound_function(const char *name);

// Thread bunyi: tambah semua suara yang sedang dimainkan ke dalam penimbal stereo 16-bit kadar `rate`. Suara dianggap "sedia" (teras
// mula buat suara) selepas panggilan pertama, jadi peranti bunyi yang tak hidup nampak dalam log teras.
void voice_sound_mix(int16_t *stereo, int frames, int rate);

// Mikrofon telefon hidup hanya bila diminta (butang TALK ditekan, server minta rakam), jadi lampu mikrofon tak menyala sepanjang masa.
// Teras nampak mikrofon yang sentiasa terbuka; selagi tak diminta tiada sampel. true mesti diulang sekurang-kurangnya sekali sesaat: bila
// app ditinggalkan thread game berhenti, dan mikrofon ditutup sendiri.
void voice_sound_microphone(bool on);

struct VoiceSoundStatus
{
    int voices = 0;       // suara yang wujud
    int playing = 0;      // sedang keluar bunyi
    uint32_t mixed_ms = 0;  // jumlah bunyi suara yang sudah dihantar ke peranti
    int peak = 0;         // sampel paling kuat (semua suara bersama) sejak panggilan lepas, 0..32768
    bool microphone = false;  // mikrofon sedang merakam
};
VoiceSoundStatus voice_sound_status();
}  // namespace mcsamp
