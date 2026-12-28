// C++, tools/fuzz_check/voice_off.cpp, Linux. Ujian fuzz teras SA-MP mesti sama setiap kali input yang sama diulang; teras voice (M4) ada
// thread + soket sendiri, jadi di sini ia "tak boleh dimulakan" dan client jalan tanpa voice. Paket voice yang rosak diuji berasingan
// atas teras voice sebenar: tools/voice_check/voice_packets.cpp.
#include "svplus_mobile.h"

extern "C"
{
svp_result_t svp_create(const svp_host_t *, const svp_config_t *, svp_session_t **) { return SVP_ERR_UNAVAILABLE; }
svp_result_t svp_build_join_payload(svp_session_t *, const char *, uint32_t, uint16_t, uint8_t *, uint32_t, uint32_t *) { return SVP_ERR_STATE; }
svp_result_t svp_set_connected(svp_session_t *, uint8_t) { return SVP_ERR_STATE; }
svp_result_t svp_on_control_packet(svp_session_t *, const uint8_t *, uint32_t, uint8_t *) { return SVP_ERR_STATE; }
svp_result_t svp_frame(svp_session_t *) { return SVP_ERR_STATE; }
svp_result_t svp_set_player_name(svp_session_t *, uint16_t, const char *) { return SVP_ERR_STATE; }
svp_result_t svp_clear_player(svp_session_t *, uint16_t) { return SVP_ERR_STATE; }
svp_result_t svp_set_key_state(svp_session_t *, uint8_t, uint8_t) { return SVP_ERR_STATE; }
svp_result_t svp_get_status(svp_session_t *, svp_status_t *) { return SVP_ERR_STATE; }
svp_result_t svp_get_speakers(svp_session_t *, svp_speaker_info_t *, uint32_t, uint32_t *) { return SVP_ERR_STATE; }
svp_result_t svp_get_keys(svp_session_t *, uint8_t *, uint32_t, uint32_t *, uint64_t *) { return SVP_ERR_STATE; }
uint32_t svp_get_version(void) { return 0; }
}
