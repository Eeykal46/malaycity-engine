/* C, source/samp/vendor/mbedtls/mc_tls.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC). Fail kita, bukan
   sebahagian Mbed TLS. Client TLS 1.2 / 1.3 kecil atas soket tak menyekat: nama host (SNI), sijil disemak (akar, nama,
   tarikh). Dipakai oleh source/samp/core/http_stream.cpp (lagu https://). Mbed TLS dibina tanpa kunci thread: pemanggil
   pastikan satu panggilan mc_tls_* pada satu masa. */
#ifndef MC_TLS_H
#define MC_TLS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mc_tls mc_tls;

enum
{
    MC_TLS_CLOSED = 0,
    MC_TLS_FAILED = -1,
    MC_TLS_WANT_READ = -2,  /* cuba lagi bila soket ada data */
    MC_TLS_WANT_WRITE = -3  /* cuba lagi bila soket boleh ditulis */
};

/* Soket: > 0 bait, MC_TLS_CLOSED, MC_TLS_FAILED, atau MC_TLS_WANT_READ / _WRITE bila ia akan menyekat */
typedef int (*mc_tls_send_fn)(void *socket, const unsigned char *data, size_t size);
typedef int (*mc_tls_receive_fn)(void *socket, unsigned char *data, size_t size);

/* Senarai sijil akar dipercayai (PEM; data[size - 1] = NUL). Bilangan akar, atau MC_TLS_FAILED. Ganti senarai lama. */
int mc_tls_set_roots(const unsigned char *pem, size_t size);

/* NULL = memori / nombor rawak tiada */
mc_tls *mc_tls_new(const char *host, void *socket, mc_tls_send_fn send, mc_tls_receive_fn receive);
void mc_tls_free(mc_tls *t); /* hantar close_notify kalau boleh; soket milik pemanggil */

int mc_tls_handshake(mc_tls *t); /* 1 = siap, MC_TLS_WANT_*, MC_TLS_FAILED */
int mc_tls_write(mc_tls *t, const unsigned char *data, size_t size);
int mc_tls_read(mc_tls *t, unsigned char *data, size_t size);

const char *mc_tls_version(const mc_tls *t);              /* "TLS 1.3", selepas jabat tangan */
void mc_tls_error(const mc_tls *t, char *out, size_t size); /* kenapa panggilan terakhir gagal, English */

#ifdef __cplusplus
}
#endif

#endif
