/* C, source/samp/vendor/xiph/mc_vorbis.c (MALAYCITY Engine), semua platform. Lihat mc_vorbis.h.
 * Satu unit: libogg + bahagian nyahkod libvorbis dimasukkan terus di bawah, jadi setiap sistem bina (iOS CMake, CI
 * Linux, nanti Android / PC) cuma perlu compile satu fail C dengan -I include. Kod Xiph tak diubah; dua nama static
 * yang sama dalam dua fail dinamakan semula dengan makro di sini sahaja. */
#ifndef _WIN32
#define HAVE_ALLOCA_H 1
#endif

#include "ogg/bitwise.c"
#include "ogg/framing.c"

#include "vorbis/analysis.c"
#include "vorbis/bitrate.c"
#include "vorbis/block.c"
#define bitreverse mc_codebook_bitreverse
#include "vorbis/codebook.c"
#undef bitreverse
#include "vorbis/envelope.c"
#include "vorbis/floor0.c"
#include "vorbis/floor1.c"
#include "vorbis/info.c"
#include "vorbis/lpc.c"
#include "vorbis/lsp.c"
#include "vorbis/mapping0.c"
#include "vorbis/mdct.c"
#define FLOOR1_fromdB_LOOKUP mc_psy_fromdB_lookup
#include "vorbis/psy.c"
#undef FLOOR1_fromdB_LOOKUP
#include "vorbis/registry.c"
#include "vorbis/res0.c"
#include "vorbis/sharedbook.c"
#include "vorbis/smallft.c"
#include "vorbis/synthesis.c"
#include "vorbis/window.c"

#include "mc_vorbis.h"

#define MC_VORBIS_OUT 1024   /* sampel setiap saluran dalam satu fungsi balik */
#define MC_VORBIS_MAX_BAD 8  /* strim logik rosak berturut-turut sebelum mengaku kalah */

struct mc_vorbis
{
    mc_vorbis_pcm_fn pcm;
    mc_vorbis_tags_fn tags;
    void *user;
    ogg_sync_state sync;
    /* strim logik sekarang (radio Ogg: strim logik baru setiap lagu) */
    ogg_stream_state stream;
    vorbis_info info;
    vorbis_comment comment;
    vorbis_dsp_state dsp;
    vorbis_block block;
    int open;      /* stream + info + comment hidup */
    int headers;   /* 0..3 paket kepala dibaca */
    int decoding;  /* dsp + block hidup */
    int bad;
    short out[MC_VORBIS_OUT * 2];
};

static void mc_vorbis_close_stream(mc_vorbis *v)
{
    if (v->decoding)
    {
        vorbis_block_clear(&v->block);
        vorbis_dsp_clear(&v->dsp);
        v->decoding = 0;
    }
    if (v->open)
    {
        vorbis_comment_clear(&v->comment);
        vorbis_info_clear(&v->info);
        ogg_stream_clear(&v->stream);
        v->open = 0;
    }
    v->headers = 0;
}

static int mc_vorbis_bad_stream(mc_vorbis *v)
{
    mc_vorbis_close_stream(v);
    return ++v->bad >= MC_VORBIS_MAX_BAD ? -1 : 0;
}

static short mc_vorbis_sample(float s)
{
    s *= 32767.0f;
    if (!(s > -32768.0f)) /* NaN juga */
        return -32768;
    if (!(s < 32767.0f))
        return 32767;
    return (short)(s < 0.0f ? s - 0.5f : s + 0.5f);
}

static void mc_vorbis_output(mc_vorbis *v)
{
    float **pcm;
    int frames;
    const int channels = v->info.channels;
    while ((frames = vorbis_synthesis_pcmout(&v->dsp, &pcm)) > 0)
    {
        int i;
        if (frames > MC_VORBIS_OUT)
            frames = MC_VORBIS_OUT;
        if (channels == 1)
            for (i = 0; i < frames; i++)
                v->out[i] = mc_vorbis_sample(pcm[0][i]);
        else if (channels == 2 || channels == 4)  /* 4 = depan kiri, depan kanan, belakang */
            for (i = 0; i < frames; i++)
            {
                v->out[i * 2] = mc_vorbis_sample(pcm[0][i]);
                v->out[i * 2 + 1] = mc_vorbis_sample(pcm[1][i]);
            }
        else  /* 3, 5..8: kiri, tengah, kanan, ... (susunan Vorbis I) */
            for (i = 0; i < frames; i++)
            {
                v->out[i * 2] = mc_vorbis_sample(pcm[0][i] * 0.7f + pcm[1][i] * 0.5f);
                v->out[i * 2 + 1] = mc_vorbis_sample(pcm[2][i] * 0.7f + pcm[1][i] * 0.5f);
            }
        v->pcm(v->user, (int)v->info.rate, channels == 1 ? 1 : 2, v->out, frames);
        vorbis_synthesis_read(&v->dsp, frames);
    }
}

static int mc_vorbis_packet(mc_vorbis *v, ogg_packet *packet)
{
    if (v->headers < 3)
    {
        const char *artist, *title;
        if (vorbis_synthesis_headerin(&v->info, &v->comment, packet) != 0)
            return mc_vorbis_bad_stream(v);
        if (++v->headers < 3)
            return 0;
        if (v->info.rate < 4000 || v->info.rate > 192000 || v->info.channels < 1 || v->info.channels > 8 ||
            vorbis_synthesis_init(&v->dsp, &v->info) != 0)
            return mc_vorbis_bad_stream(v);
        v->decoding = 1;
        vorbis_block_init(&v->dsp, &v->block);
        artist = vorbis_comment_query(&v->comment, "ARTIST", 0);
        title = vorbis_comment_query(&v->comment, "TITLE", 0);
        v->tags(v->user, artist ? artist : "", title ? title : "");
        return 0;
    }
    if (vorbis_synthesis(&v->block, packet) == 0 && vorbis_synthesis_blockin(&v->dsp, &v->block) == 0)
    {
        v->bad = 0;
        mc_vorbis_output(v);
    }
    return 0;
}

static int mc_vorbis_page(mc_vorbis *v, ogg_page *page)
{
    ogg_packet packet;
    int r;
    if (ogg_page_bos(page))
    {
        /* halaman pertama satu strim logik: hanya Vorbis; codec lain (Skeleton, Opus, Theora) dilangkau */
        if (page->body_len < 7 || memcmp(page->body, "\x01vorbis", 7) != 0)
            return 0;
        mc_vorbis_close_stream(v);
        if (ogg_stream_init(&v->stream, ogg_page_serialno(page)) != 0)
            return -1;
        vorbis_info_init(&v->info);
        vorbis_comment_init(&v->comment);
        v->open = 1;
    }
    if (!v->open || ogg_page_serialno(page) != v->stream.serialno || ogg_stream_pagein(&v->stream, page) != 0)
        return 0;
    while (v->open && (r = ogg_stream_packetout(&v->stream, &packet)) != 0)
        if (r > 0 && mc_vorbis_packet(v, &packet) != 0)
            return -1;
    return 0;
}

mc_vorbis *mc_vorbis_new(mc_vorbis_pcm_fn pcm, mc_vorbis_tags_fn tags, void *user)
{
    mc_vorbis *v = (mc_vorbis *)calloc(1, sizeof(*v));
    if (!v)
        return NULL;
    v->pcm = pcm;
    v->tags = tags;
    v->user = user;
    ogg_sync_init(&v->sync);
    return v;
}

void mc_vorbis_delete(mc_vorbis *v)
{
    if (!v)
        return;
    mc_vorbis_close_stream(v);
    ogg_sync_clear(&v->sync);
    free(v);
}

int mc_vorbis_feed(mc_vorbis *v, const unsigned char *data, int size)
{
    ogg_page page;
    int r;
    char *space;
    if (size <= 0)
        return 0;
    space = ogg_sync_buffer(&v->sync, size);
    if (!space)
        return -1;
    memcpy(space, data, (size_t)size);
    if (ogg_sync_wrote(&v->sync, size) != 0)
        return -1;
    while ((r = ogg_sync_pageout(&v->sync, &page)) != 0)
        if (r > 0 && mc_vorbis_page(v, &page) != 0)
            return -1;
    return 0;
}
