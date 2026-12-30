/* C, source/samp/vendor/sampvoice/compat/rnnoise_restart.c, semua platform. FAIL KITA.
 * SampVoice Plus mulakan semula pembuang bising dengan rnnoise_init() atas keadaan yang sudah ada; rnnoise_init sentiasa ambil memori
 * baru untuk tiga lapisan GRU, jadi yang lama bocor (0.7 KB setiap kali). Sasaran mc_voice dibina dengan
 * -Drnnoise_init=mc_rnnoise_restart supaya dapat fungsi ni. Struktur keadaan rnnoise tertutup dalam denoise.c, jadi fail tu dimasukkan di
 * sini (tak diubah) dan tak dibina sendiri. */
#include "denoise.c"

int mc_rnnoise_restart(DenoiseState *st, RNNModel *model)
{
    free(st->rnn.vad_gru_state);
    free(st->rnn.noise_gru_state);
    free(st->rnn.denoise_gru_state);
    return rnnoise_init(st, model);
}
