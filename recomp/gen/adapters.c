/* Generated - do not edit. Register-ABI entry points for the hand-written functions in src/. */
#include "cpu.h"
#include "funcs.h"

void voice_start_abi(void) {
  FN_ENTER(0x67f30u);
  EAX = (uint32_t)voice_start((gptr)EAX);
  RET();
}

void voice_set_rate_abi(void) {
  FN_ENTER(0x67f54u);
  voice_set_rate((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void voice_set_pan_abi(void) {
  FN_ENTER(0x688c8u);
  voice_set_pan((uint32_t)EAX, (int32_t)EDX);
  RET();
}

void voice_stop_abi(void) {
  FN_ENTER(0x68940u);
  voice_stop((uint32_t)EAX);
  RET();
}

void voice_set_volume_abi(void) {
  FN_ENTER(0x68984u);
  voice_set_volume((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void voice_is_playing_abi(void) {
  FN_ENTER(0x689b8u);
  EAX = (uint32_t)voice_is_playing((uint32_t)EAX);
  RET();
}

void sample_load_masi_abi(void) {
  FN_ENTER(0x68b50u);
  EAX = (uint32_t)sample_load_masi((uint32_t)EAX, (gptr)EDX);
  RET();
}

void sample_free_masi_abi(void) {
  FN_ENTER(0x68b78u);
  sample_free_masi((gptr)EAX);
  RET();
}

void music_unload_abi(void) {
  FN_ENTER(0x68b90u);
  music_unload((uint32_t)EAX);
  RET();
}

void music_stop_abi(void) {
  FN_ENTER(0x68d84u);
  music_stop((uint32_t)EAX);
  RET();
}

void music_set_volume_abi(void) {
  FN_ENTER(0x68dfcu);
  music_set_volume((uint32_t)EAX);
  RET();
}

void sfx_set_volume_abi(void) {
  FN_ENTER(0x68e34u);
  sfx_set_volume((uint32_t)EAX);
  RET();
}

void masi_call_abi(void) {
  FN_ENTER(0x69d90u);
  masi_call((uint32_t)EAX);
  RET();
}

void masi_init_abi(void) {
  FN_ENTER(0x69e00u);
  masi_init();
  RET();
}

void masi_detect_abi(void) {
  FN_ENTER(0x69e08u);
  EAX = (uint32_t)masi_detect();
  RET();
}

void masi_fn03_abi(void) {
  FN_ENTER(0x69e34u);
  masi_fn03();
  RET();
}

void masi_status_abi(void) {
  FN_ENTER(0x69e40u);
  EAX = (uint32_t)masi_status();
  RET();
}

void masi_fn05_abi(void) {
  FN_ENTER(0x69e5cu);
  masi_fn05();
  RET();
}

void masi_load_music_abi(void) {
  FN_ENTER(0x69e68u);
  EAX = (uint32_t)masi_load_music((gptr)EAX, (gptr)EDX, (uint32_t)EBX);
  RET();
}

void masi_free_music_abi(void) {
  FN_ENTER(0x69eccu);
  masi_free_music((gptr)EAX);
  RET();
}

void masi_load_sample_abi(void) {
  FN_ENTER(0x69f00u);
  EAX = (uint32_t)masi_load_sample((gptr)EAX, (gptr)EDX, (uint32_t)EBX);
  RET();
}

void masi_free_sample_abi(void) {
  FN_ENTER(0x69f8cu);
  masi_free_sample((gptr)EAX);
  RET();
}

void masi_samples_in_game_abi(void) {
  FN_ENTER(0x69fc0u);
  AX = (uint16_t)masi_samples_in_game();
  RET();
}

void masi_fn0e_abi(void) {
  FN_ENTER(0x6a034u);
  masi_fn0e((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void masi_play_music_abi(void) {
  FN_ENTER(0x6a050u);
  AL = (uint8_t)masi_play_music((gptr)EAX, (gptr)EDX);
  RET();
}

void masi_stop_music_abi(void) {
  FN_ENTER(0x6a0a4u);
  masi_stop_music();
  RET();
}

void masi_play_sample_abi(void) {
  FN_ENTER(0x6a0d8u);
  AX = (uint16_t)masi_play_sample((gptr)EAX);
  RET();
}

void masi_stop_channel_abi(void) {
  FN_ENTER(0x6a134u);
  masi_stop_channel((uint32_t)EAX);
  RET();
}

void masi_set_channel_volume_abi(void) {
  FN_ENTER(0x6a150u);
  masi_set_channel_volume((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void masi_set_channel_pan_abi(void) {
  FN_ENTER(0x6a170u);
  masi_set_channel_pan((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void masi_set_channel_rate_abi(void) {
  FN_ENTER(0x6a1b0u);
  masi_set_channel_rate((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void masi_set_music_volume_abi(void) {
  FN_ENTER(0x6a1d0u);
  masi_set_music_volume((uint32_t)EAX);
  RET();
}

void masi_set_sfx_volume_abi(void) {
  FN_ENTER(0x6a1ecu);
  masi_set_sfx_volume((uint32_t)EAX);
  RET();
}

void find_argument_abi(void) {
  FN_ENTER(0x6a268u);
  EAX = (uint32_t)find_argument((gptr)EAX);
  RET();
}

void masi_parse_cmdline_abi(void) {
  FN_ENTER(0x6a2b4u);
  masi_parse_cmdline();
  RET();
}

