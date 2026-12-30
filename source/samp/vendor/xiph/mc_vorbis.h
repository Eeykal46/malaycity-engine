/* C / C++, source/samp/vendor/xiph/mc_vorbis.h (MALAYCITY Engine), semua platform (iOS, Android 32 + 64, PC).
 * Penyahkod Ogg Vorbis cara "tolak": bait dari internet masuk sedikit-sedikit, sampel 16-bit keluar lewat fungsi balik.
 * Membalut libogg + libvorbis (bahagian nyahkod) supaya kod teras tak perlu header Xiph. Satu thread setiap objek. */
#ifndef MC_VORBIS_H
#define MC_VORBIS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mc_vorbis mc_vorbis;

/* PCM: 1 saluran = mono, 2 = kiri kanan berselang; frames = sampel setiap saluran */
typedef void (*mc_vorbis_pcm_fn)(void *user, int rate, int channels, const short *pcm, int frames);
/* Tag setiap strim logik baru (radio Ogg: satu setiap lagu); "" kalau tag tiada */
typedef void (*mc_vorbis_tags_fn)(void *user, const char *artist, const char *title);

mc_vorbis *mc_vorbis_new(mc_vorbis_pcm_fn pcm, mc_vorbis_tags_fn tags, void *user); /* NULL = memori habis */
void mc_vorbis_delete(mc_vorbis *v);

/* 0 = OK (atau perlu lebih data), -1 = bukan Vorbis / data rosak teruk / memori habis: berhenti guna objek ni */
int mc_vorbis_feed(mc_vorbis *v, const unsigned char *data, int size);

#ifdef __cplusplus
}
#endif
#endif
