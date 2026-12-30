/* C, source/samp/vendor/mbedtls/mc_tls.c, semua platform. Lihat mc_tls.h. */
#include "mc_tls.h"

#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include "psa/crypto.h"

#include <stdio.h>
#include <stdlib.h>

struct mc_tls
{
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config config;
    void *socket;
    mc_tls_send_fn send;
    mc_tls_receive_fn receive;
    int error;
    int open; /* jabat tangan siap, sambungan belum ditutup */
};

static mbedtls_x509_crt roots;
static int root_count;

static int send_bytes(void *context, const unsigned char *data, size_t size)
{
    mc_tls *t = (mc_tls *)context;
    const int n = t->send(t->socket, data, size);
    return n > 0 ? n : n == MC_TLS_WANT_WRITE ? MBEDTLS_ERR_SSL_WANT_WRITE : MBEDTLS_ERR_SSL_CONN_EOF;
}

static int receive_bytes(void *context, unsigned char *data, size_t size)
{
    mc_tls *t = (mc_tls *)context;
    const int n = t->receive(t->socket, data, size);
    return n >= 0 ? n : n == MC_TLS_WANT_READ ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_SSL_CONN_EOF;
}

/* > 0 = bait / siap */
static int result(mc_tls *t, int r)
{
    if (r > 0)
        return r;
    if (r == MBEDTLS_ERR_SSL_WANT_READ)
        return MC_TLS_WANT_READ;
    if (r == MBEDTLS_ERR_SSL_WANT_WRITE)
        return MC_TLS_WANT_WRITE;
    t->error = r;
    t->open = 0;
    return r == 0 || r == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || r == MBEDTLS_ERR_SSL_CONN_EOF ? MC_TLS_CLOSED : MC_TLS_FAILED;
}

int mc_tls_set_roots(const unsigned char *pem, size_t size)
{
    const mbedtls_x509_crt *c;
    if (psa_crypto_init() != PSA_SUCCESS)
        return MC_TLS_FAILED;
    if (root_count)
        mbedtls_x509_crt_free(&roots);
    root_count = 0;
    mbedtls_x509_crt_init(&roots);
    if (mbedtls_x509_crt_parse(&roots, pem, size) < 0) /* > 0 = bilangan sijil yang tak dikenali, selebihnya dipakai */
    {
        mbedtls_x509_crt_free(&roots);
        return MC_TLS_FAILED;
    }
    for (c = &roots; c && c->raw.p; c = c->next)
        ++root_count;
    return root_count ? root_count : MC_TLS_FAILED;
}

mc_tls *mc_tls_new(const char *host, void *socket, mc_tls_send_fn send, mc_tls_receive_fn receive)
{
    mc_tls *t = (mc_tls *)calloc(1, sizeof(*t));
    if (!t)
        return NULL;
    t->socket = socket;
    t->send = send;
    t->receive = receive;
    mbedtls_ssl_init(&t->ssl);
    mbedtls_ssl_config_init(&t->config);
    if (psa_crypto_init() != PSA_SUCCESS ||
        mbedtls_ssl_config_defaults(&t->config, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM,
                                    MBEDTLS_SSL_PRESET_DEFAULT) != 0)
        goto failed;
    mbedtls_ssl_conf_authmode(&t->config, MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_ca_chain(&t->config, root_count ? &roots : NULL, NULL);
    if (mbedtls_ssl_setup(&t->ssl, &t->config) != 0 || mbedtls_ssl_set_hostname(&t->ssl, host) != 0)
        goto failed;
    mbedtls_ssl_set_bio(&t->ssl, t, send_bytes, receive_bytes, NULL);
    return t;
failed:
    mc_tls_free(t);
    return NULL;
}

void mc_tls_free(mc_tls *t)
{
    if (!t)
        return;
    if (t->open)
        mbedtls_ssl_close_notify(&t->ssl);
    mbedtls_ssl_free(&t->ssl);
    mbedtls_ssl_config_free(&t->config);
    free(t);
}

int mc_tls_handshake(mc_tls *t)
{
    int n = mbedtls_ssl_handshake(&t->ssl);
    if (n == 0)
    {
        t->open = 1;
        return 1;
    }
    n = result(t, n);
    return n == MC_TLS_CLOSED ? MC_TLS_FAILED : n;
}

int mc_tls_write(mc_tls *t, const unsigned char *data, size_t size)
{
    return result(t, mbedtls_ssl_write(&t->ssl, data, size));
}

int mc_tls_read(mc_tls *t, unsigned char *data, size_t size)
{
    int r;
    do
        r = mbedtls_ssl_read(&t->ssl, data, size);
    while (r == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET);
    return result(t, r);
}

const char *mc_tls_version(const mc_tls *t)
{
    return mbedtls_ssl_get_version_number(&t->ssl) == MBEDTLS_SSL_VERSION_TLS1_3 ? "TLS 1.3" : "TLS 1.2";
}

void mc_tls_error(const mc_tls *t, char *out, size_t size)
{
    const uint32_t bad = t->error == MBEDTLS_ERR_X509_CERT_VERIFY_FAILED ? mbedtls_ssl_get_verify_result(&t->ssl) : 0;
    if (bad & MBEDTLS_X509_BADCERT_EXPIRED)
        snprintf(out, size, "its certificate has expired");
    else if (bad & MBEDTLS_X509_BADCERT_FUTURE)
        snprintf(out, size, "its certificate is not valid yet (is the date of this device right?)");
    else if (bad & MBEDTLS_X509_BADCERT_CN_MISMATCH)
        snprintf(out, size, "its certificate belongs to another host");
    else if (bad & MBEDTLS_X509_BADCERT_NOT_TRUSTED)
        snprintf(out, size, "its certificate is not from a known authority");
    else if (bad)
        snprintf(out, size, "its certificate was refused (0x%X)", (unsigned)bad);
    else if (t->error == MBEDTLS_ERR_SSL_CONN_EOF)
        snprintf(out, size, "the server closed the connection");
    else
        snprintf(out, size, "TLS error -0x%04X", (unsigned)-t->error);
}
