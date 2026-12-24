/* Generated - do not edit. Register-ABI entry points for the hand-written functions in src/. */
#include "cpu.h"
#include "funcs.h"

void button20_start_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_button20_start);
  FN_ENTER(0x10010u);
  button20_start((int32_t)EAX);
  RET();
}

void button21_start_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_button21_start);
  FN_ENTER(0x10068u);
  button21_start((int32_t)EAX);
  RET();
}

void arena_spawn_scrap_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_spawn_scrap);
  FN_ENTER(0x100c0u);
  arena_spawn_scrap((int32_t)EAX, (int32_t)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void har_hurt_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_hurt);
  FN_ENTER(0x101f8u);
  har_hurt((uint32_t)EAX, (gptr)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void har_hit_wall_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_hit_wall);
  FN_ENTER(0x10280u);
  har_hit_wall((int32_t)EAX, (int32_t)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void har_scatter_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_scatter);
  FN_ENTER(0x10668u);
  har_scatter((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (int32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16));
  RET_N(16);
}

void empty_function_2stack_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_empty_function_2stack);
  FN_ENTER(0x11158u);
  empty_function_2stack((uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void hars_push_apart_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_hars_push_apart);
  FN_ENTER(0x1115cu);
  hars_push_apart((gptr)EAX, (gptr)EDX);
  RET();
}

void af_moves_clear_flag10_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_af_moves_clear_flag10);
  FN_ENTER(0x11268u);
  af_moves_clear_flag10((gptr)EAX);
  RET();
}

void har_update_state_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_update_state);
  FN_ENTER(0x112a4u);
  har_update_state((gptr)EAX);
  RET();
}

void har_play_sound_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_play_sound);
  FN_ENTER(0x11870u);
  EAX = (uint32_t)har_play_sound((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (int32_t)S32(ESP + 4), (int32_t)S32(ESP + 8));
  RET_N(8);
}

void har_tick_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_tick);
  FN_ENTER(0x11b3cu);
  har_tick((gptr)EAX);
  RET();
}

void har_animate_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_animate);
  FN_ENTER(0x13d44u);
  har_animate((gptr)EAX, (int32_t)EDX);
  RET();
}

void har_control_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_control);
  FN_ENTER(0x1667cu);
  har_control((gptr)EAX);
  RET();
}

void har_check_hit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_check_hit);
  FN_ENTER(0x16c88u);
  AL = (uint8_t)har_check_hit((gptr)EAX);
  RET();
}

void har_can_start_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_can_start);
  FN_ENTER(0x16f74u);
  EAX = (uint32_t)har_can_start((gptr)EAX, (int32_t)EDX);
  RET();
}

void har_input_matches_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_input_matches);
  FN_ENTER(0x173f0u);
  EAX = (uint32_t)har_input_matches((gptr)EAX, (gptr)EDX);
  RET();
}

void har_start_move_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_start_move);
  FN_ENTER(0x174acu);
  har_start_move((gptr)EAX, (uint32_t)EDX);
  RET();
}

void har_clamp_to_arena_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_clamp_to_arena);
  FN_ENTER(0x178c8u);
  har_clamp_to_arena((gptr)EAX);
  RET();
}

void empty_function2_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_empty_function2);
  FN_ENTER(0x17d20u);
  empty_function2();
  RET();
}

void object_target_distance_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_object_target_distance);
  FN_ENTER(0x17e08u);
  EAX = (uint32_t)object_target_distance((gptr)EAX);
  RET();
}

void har_hit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_hit);
  FN_ENTER(0x17ea8u);
  EAX = (uint32_t)har_hit((gptr)EAX, (gptr)EDX, (uint32_t)EBX);
  RET();
}

void har_launch_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_launch);
  FN_ENTER(0x18918u);
  har_launch((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (gptr)ECX);
  RET();
}

void har_take_damage_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_take_damage);
  FN_ENTER(0x189ccu);
  har_take_damage((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (gptr)ECX);
  RET();
}

void har_take_hit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_take_hit);
  FN_ENTER(0x18de4u);
  har_take_hit((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4), (gptr)S32(ESP + 8), (uint32_t)S32(ESP + 12));
  RET_N(12);
}

void har_block_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_block);
  FN_ENTER(0x1a00cu);
  har_block((gptr)EAX, (gptr)EDX);
  RET();
}

void har_show_points_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_show_points);
  FN_ENTER(0x1a594u);
  har_show_points((gptr)EAX, (gptr)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void har_run_move_script_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_run_move_script);
  FN_ENTER(0x1a86cu);
  har_run_move_script((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void move_run_script_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_move_run_script);
  FN_ENTER(0x1a9d4u);
  move_run_script((gptr)EAX, (int32_t)EDX);
  RET();
}

void empty_function3_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_empty_function3);
  FN_ENTER(0x1aab4u);
  empty_function3();
  RET();
}

void har_recover_moves_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_recover_moves);
  FN_ENTER(0x1aae0u);
  har_recover_moves((gptr)EAX);
  RET();
}

void har_wear_move_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_wear_move);
  FN_ENTER(0x1ae5cu);
  har_wear_move((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void move_checksum_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_move_checksum);
  FN_ENTER(0x1af0cu);
  EAX = (uint32_t)move_checksum((gptr)EAX);
  RET();
}

void har_checksum_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_checksum);
  FN_ENTER(0x1af30u);
  EAX = (uint32_t)har_checksum((gptr)EAX);
  RET();
}

void arena_start_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_start);
  FN_ENTER(0x1b070u);
  arena_start((gptr)EAX, (gptr)EDX);
  RET();
}

void har_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_load);
  FN_ENTER(0x1b2d0u);
  har_load((gptr)EAX, (gptr)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void har_prepare_moves_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_prepare_moves);
  FN_ENTER(0x1d6f8u);
  har_prepare_moves((gptr)EAX);
  RET();
}

void har_init_move_values_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_init_move_values);
  FN_ENTER(0x1dd60u);
  har_init_move_values((gptr)EAX);
  RET();
}

void har_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_init);
  FN_ENTER(0x1dfe8u);
  EAX = (uint32_t)har_init((gptr)EAX, (uint32_t)EDX);
  RET();
}

void har_set_controller_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_set_controller);
  FN_ENTER(0x1e37cu);
  har_set_controller((gptr)EAX);
  RET();
}

void har_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_free);
  FN_ENTER(0x1e424u);
  EAX = (uint32_t)har_free((gptr)EAX);
  RET();
}

void move_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_move_free);
  FN_ENTER(0x1e440u);
  EAX = (uint32_t)move_free((gptr)EAX);
  RET();
}

void move_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_move_init);
  FN_ENTER(0x1e46cu);
  EAX = (uint32_t)move_init((gptr)EAX);
  RET();
}

void status_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_status_draw);
  FN_ENTER(0x1e5c0u);
  status_draw();
  RET();
}

void fight_frame_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_fight_frame_draw);
  FN_ENTER(0x1e5c8u);
  fight_frame_draw();
  RET();
}

void scores_frame_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_scores_frame_draw);
  FN_ENTER(0x1e5d0u);
  scores_frame_draw();
  RET();
}

void vs_screen_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_vs_screen_draw);
  FN_ENTER(0x1e5d8u);
  vs_screen_draw();
  RET();
}

void melee_frame_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_frame_draw);
  FN_ENTER(0x1e5e0u);
  melee_frame_draw();
  RET();
}

void news_frame_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_news_frame_draw);
  FN_ENTER(0x1e5e8u);
  news_frame_draw();
  RET();
}

void menu_screen_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_screen_draw);
  FN_ENTER(0x1e5f0u);
  menu_screen_draw();
  RET();
}

void menu_background_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_background_draw);
  FN_ENTER(0x1e5f8u);
  menu_background_draw();
  RET();
}

void mechlab_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_draw);
  FN_ENTER(0x1e610u);
  mechlab_draw();
  RET();
}

void damage_shade_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_damage_shade);
  FN_ENTER(0x1e618u);
  damage_shade((gptr)EAX, (gptr)EDX, (uint32_t)EBX);
  RET();
}

void damage_shade_reversed_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_damage_shade_reversed);
  FN_ENTER(0x1e678u);
  damage_shade_reversed((gptr)EAX, (gptr)EDX, (uint32_t)EBX);
  RET();
}

void tag_number_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_tag_number);
  FN_ENTER(0x1e6e0u);
  EAX = (uint32_t)tag_number((gptr)EAX, (gptr)EDX);
  RET();
}

void anim_tag_x_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_tag_x);
  FN_ENTER(0x1e7a4u);
  anim_tag_x((gptr)EAX, (gptr)EDX, (gptr)EBX, (int32_t)ECX);
  RET();
}

void anim_tag_y_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_tag_y);
  FN_ENTER(0x1e9c4u);
  anim_tag_y((gptr)EAX, (gptr)EDX, (gptr)EBX, (int32_t)ECX);
  RET();
}

void anim_string_seek_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_string_seek);
  FN_ENTER(0x1ebe4u);
  EAX = (uint32_t)anim_string_seek((gptr)EAX, (int32_t)EDX, (gptr)EBX);
  RET();
}

void anim_run_script_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_run_script);
  FN_ENTER(0x1ed60u);
  anim_run_script((gptr)EAX, (int32_t)EDX);
  RET();
}

void anim_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_load);
  FN_ENTER(0x21090u);
  anim_load((gptr)EAX, (int32_t)EDX);
  RET();
}

void anim_set_script_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_set_script);
  FN_ENTER(0x213e4u);
  anim_set_script((gptr)EAX, (gptr)EDX);
  RET();
}

void anim_hit_test_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_hit_test);
  FN_ENTER(0x215c8u);
  AX = (uint16_t)anim_hit_test((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void har_hit_test_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_hit_test);
  FN_ENTER(0x21828u);
  EAX = (uint32_t)har_hit_test((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void anim_checksum_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_checksum);
  FN_ENTER(0x21860u);
  EAX = (uint32_t)anim_checksum((gptr)EAX);
  RET();
}

void screen_collect_drawings_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_collect_drawings);
  FN_ENTER(0x21930u);
  screen_collect_drawings((gptr)EAX, (gptr)EDX);
  RET();
}

void arena_hit_objects_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_hit_objects);
  FN_ENTER(0x23a6cu);
  arena_hit_objects((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4));
  RET_N(4);
}

void arena_update_hazards_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_update_hazards);
  FN_ENTER(0x23c5cu);
  arena_update_hazards((gptr)EAX);
  RET();
}

void hazard_hit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_hazard_hit);
  FN_ENTER(0x23fccu);
  hazard_hit((gptr)EAX, (gptr)EDX);
  RET();
}

void arena_object_add_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_object_add);
  FN_ENTER(0x24080u);
  EAX = (uint32_t)arena_object_add((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (gptr)S32(ESP + 4), (gptr)S32(ESP + 8), (uint32_t)S32(ESP + 12));
  RET_N(12);
}

void arena_object_move_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_object_move);
  FN_ENTER(0x245b8u);
  arena_object_move((gptr)EAX);
  RET();
}

void screen_play_sound_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_play_sound);
  FN_ENTER(0x26854u);
  EAX = (uint32_t)screen_play_sound((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (int32_t)S32(ESP + 4), (int32_t)S32(ESP + 8));
  RET_N(8);
}

void arena_object_end_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_object_end);
  FN_ENTER(0x26d7cu);
  arena_object_end((gptr)EAX);
  RET();
}

void arena_find_near_object_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_find_near_object);
  FN_ENTER(0x27018u);
  EAX = (uint32_t)arena_find_near_object((gptr)EAX, (uint32_t)EDX);
  RET();
}

void arena_objects_disable_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_objects_disable);
  FN_ENTER(0x27128u);
  arena_objects_disable((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void arena_object_exists_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_object_exists);
  FN_ENTER(0x27194u);
  EAX = (uint32_t)arena_object_exists((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void arena_objects_disable_all_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_objects_disable_all);
  FN_ENTER(0x271f0u);
  arena_objects_disable_all((gptr)EAX);
  RET();
}

void screen_animate_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_animate);
  FN_ENTER(0x2722cu);
  screen_animate((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void arena_shake_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_shake);
  FN_ENTER(0x27348u);
  arena_shake((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void arena_object_hit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_object_hit);
  FN_ENTER(0x277fcu);
  EAX = (uint32_t)arena_object_hit((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX);
  RET();
}

void screen_play_menu_sound_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_play_menu_sound);
  FN_ENTER(0x27ce0u);
  EAX = (uint32_t)screen_play_menu_sound((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void arena_objects_after_hit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_objects_after_hit);
  FN_ENTER(0x27cfcu);
  arena_objects_after_hit((gptr)EAX, (int32_t)EDX);
  RET();
}

void arena_objects_end_flagged_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_objects_end_flagged);
  FN_ENTER(0x27e9cu);
  arena_objects_end_flagged((gptr)EAX);
  RET();
}

void screen_checksum_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_checksum);
  FN_ENTER(0x27ed0u);
  EAX = (uint32_t)screen_checksum((gptr)EAX);
  RET();
}

void arena_send_checksum_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_arena_send_checksum);
  FN_ENTER(0x27f10u);
  arena_send_checksum((gptr)EAX, (gptr)EDX);
  RET();
}

void button_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_button_init);
  FN_ENTER(0x27f80u);
  EAX = (uint32_t)button_init((gptr)EAX);
  RET();
}

void button_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_button_free);
  FN_ENTER(0x27ff8u);
  EAX = (uint32_t)button_free((gptr)EAX);
  RET();
}

void backdrop_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_backdrop_init);
  FN_ENTER(0x28024u);
  EAX = (uint32_t)backdrop_init((gptr)EAX);
  RET();
}

void backdrop_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_backdrop_free);
  FN_ENTER(0x28138u);
  EAX = (uint32_t)backdrop_free((gptr)EAX);
  RET();
}

void screen_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_load);
  FN_ENTER(0x281b0u);
  screen_load((gptr)EAX, (gptr)EDX);
  RET();
}

void buttons_unhighlight_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_buttons_unhighlight);
  FN_ENTER(0x29184u);
  buttons_unhighlight((gptr)EAX);
  RET();
}

void buttons_highlight_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_buttons_highlight);
  FN_ENTER(0x291ccu);
  buttons_highlight((gptr)EAX);
  RET();
}

void backdrop_draw_button_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_backdrop_draw_button);
  FN_ENTER(0x29230u);
  backdrop_draw_button((gptr)EAX, (uint32_t)EDX);
  RET();
}

void backdrop_draw_sprite_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_backdrop_draw_sprite);
  FN_ENTER(0x292e4u);
  backdrop_draw_sprite((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (gptr)ECX);
  RET();
}

void sound_set_level_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_set_level);
  FN_ENTER(0x29374u);
  sound_set_level((uint32_t)EAX, (int32_t)EDX);
  RET();
}

void players_leave_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_players_leave);
  FN_ENTER(0x293f8u);
  players_leave();
  RET();
}

void buttons_use_script_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_buttons_use_script);
  FN_ENTER(0x29428u);
  buttons_use_script((gptr)EAX, (uint32_t)EDX);
  RET();
}

void frame_restore_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_frame_restore);
  FN_ENTER(0x294a0u);
  frame_restore((gptr)EAX);
  RET();
}

void frame_save_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_frame_save);
  FN_ENTER(0x294d0u);
  frame_save((gptr)EAX);
  RET();
}

void backdrop_save_rect_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_backdrop_save_rect);
  FN_ENTER(0x29500u);
  backdrop_save_rect((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void draw_grid_box_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_draw_grid_box);
  FN_ENTER(0x29710u);
  draw_grid_box((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX);
  RET();
}

void menu_item_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_item_init);
  FN_ENTER(0x297e4u);
  EAX = (uint32_t)menu_item_init((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (gptr)S32(ESP + 12), (uint32_t)S32(ESP + 16));
  RET_N(16);
}

void menu_item_destroy_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_item_destroy);
  FN_ENTER(0x298fcu);
  EAX = (uint32_t)menu_item_destroy((gptr)EAX);
  RET();
}

void menu_item_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_item_draw);
  FN_ENTER(0x29950u);
  menu_item_draw((gptr)EAX);
  RET();
}

void draw_bevel_box_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_draw_bevel_box);
  FN_ENTER(0x29da4u);
  draw_bevel_box((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX);
  RET();
}

void yes_no_box_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_yes_no_box);
  FN_ENTER(0x29f24u);
  EAX = (uint32_t)yes_no_box((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (gptr)S32(ESP + 4), (int32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16));
  RET_N(16);
}

void menu_items_reset_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_items_reset);
  FN_ENTER(0x2a208u);
  EAX = (uint32_t)menu_items_reset((gptr)EAX);
  RET();
}

void menu_items_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_items_free);
  FN_ENTER(0x2a228u);
  EAX = (uint32_t)menu_items_free((gptr)EAX);
  RET();
}

void menu_run_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_run);
  FN_ENTER(0x2a26cu);
  AX = (uint16_t)menu_run((gptr)EAX, (uint32_t)EDX);
  RET();
}

void menu_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_draw);
  FN_ENTER(0x2a4e0u);
  menu_draw((gptr)EAX);
  RET();
}

void menu_select_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_select);
  FN_ENTER(0x2a51cu);
  menu_select((gptr)EAX, (int32_t)EDX);
  RET();
}

void menu_items_set_state_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_items_set_state);
  FN_ENTER(0x2a5c4u);
  menu_items_set_state((gptr)EAX);
  RET();
}

void menu_item_add_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_item_add);
  FN_ENTER(0x2a620u);
  menu_item_add((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4), (int32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (gptr)S32(ESP + 16));
  RET_N(16);
}

void menu_select_next_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_select_next);
  FN_ENTER(0x2a6b4u);
  menu_select_next((gptr)EAX);
  RET();
}

void menu_select_previous_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_select_previous);
  FN_ENTER(0x2a74cu);
  menu_select_previous((gptr)EAX);
  RET();
}

void menu_popup_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_popup);
  FN_ENTER(0x2a7ecu);
  EAX = (uint32_t)menu_popup((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (gptr)S32(ESP + 12), (gptr)S32(ESP + 16), (uint32_t)S32(ESP + 20));
  RET_N(20);
}

void button_present_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_button_present);
  FN_ENTER(0x2add8u);
  button_present((gptr)EAX);
  RET();
}

void text_box_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_box_show);
  FN_ENTER(0x2ae10u);
  text_box_show((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void com_construct_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_com_construct);
  FN_ENTER(0x2b064u);
  com_construct();
  RET();
}

void netmsg_slot_clear_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_slot_clear);
  FN_ENTER(0x2b088u);
  netmsg_slot_clear((gptr)EAX);
  RET();
}

void recorder_exit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_recorder_exit);
  FN_ENTER(0x2b090u);
  EAX = (uint32_t)recorder_exit((gptr)EAX);
  RET();
}

void recording_open_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_recording_open);
  FN_ENTER(0x2b370u);
  recording_open((gptr)EAX, (gptr)EDX);
  RET();
}

void recording_create_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_recording_create);
  FN_ENTER(0x2b484u);
  recording_create((gptr)EAX, (gptr)EDX);
  RET();
}

void net_send_event_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_send_event);
  FN_ENTER(0x2b75cu);
  net_send_event((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void file_copy_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_file_copy);
  FN_ENTER(0x2ba04u);
  file_copy((gptr)EAX, (gptr)EDX);
  RET();
}

void recording_close_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_recording_close);
  FN_ENTER(0x2ba78u);
  recording_close((gptr)EAX);
  RET();
}

void recording_play_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_recording_play);
  FN_ENTER(0x2bde8u);
  recording_play((gptr)EAX);
  RET();
}

void net_record_message_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_record_message);
  FN_ENTER(0x2be68u);
  net_record_message((gptr)EAX, (gptr)EDX);
  RET();
}

void net_process_messages_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_process_messages);
  FN_ENTER(0x2bf8cu);
  net_process_messages((gptr)EAX, (int32_t)EDX);
  RET();
}

void net_count_left_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_count_left);
  FN_ENTER(0x2c0acu);
  net_count_left();
  RET();
}

void net_count_quit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_count_quit);
  FN_ENTER(0x2c1ecu);
  net_count_quit();
  RET();
}

void netmsg_process_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_process);
  FN_ENTER(0x2c31cu);
  netmsg_process((gptr)EAX);
  RET();
}

void netmsg_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_init);
  FN_ENTER(0x2cf70u);
  netmsg_init((gptr)EAX);
  RET();
}

void netmsg_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_free);
  FN_ENTER(0x2cf90u);
  EAX = (uint32_t)netmsg_free((gptr)EAX);
  RET();
}

void netmsg_record_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_record);
  FN_ENTER(0x2cfbcu);
  netmsg_record((gptr)EAX, (uint32_t)EDX);
  RET();
}

void netmsg_read_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_read);
  FN_ENTER(0x2d10cu);
  EAX = (uint32_t)netmsg_read((gptr)EAX, (uint32_t)EDX);
  RET();
}

void event_send_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_event_send);
  FN_ENTER(0x2d1f4u);
  event_send((uint32_t)EAX, (uint32_t)EDX, (gptr)EBX);
  RET();
}

void net_leave_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_leave);
  FN_ENTER(0x2d2e8u);
  net_leave();
  RET();
}

void net_start_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_start);
  FN_ENTER(0x2d330u);
  net_start();
  RET();
}

void net_talk_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_talk_init);
  FN_ENTER(0x2d3ecu);
  EAX = (uint32_t)net_talk_init((gptr)EAX);
  RET();
}

void net_talk_close_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_talk_close);
  FN_ENTER(0x2d428u);
  EAX = (uint32_t)net_talk_close((gptr)EAX);
  RET();
}

void net_talk_key_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_talk_key);
  FN_ENTER(0x2d478u);
  net_talk_key((gptr)EAX, (int32_t)EDX);
  RET();
}

void net_talk_open_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_talk_open);
  FN_ENTER(0x2d768u);
  net_talk_open((gptr)EAX, (int32_t)EDX, (uint32_t)EBX);
  RET();
}

void net_talk_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_talk);
  FN_ENTER(0x2d944u);
  net_talk();
  RET();
}

void net_receive_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_receive);
  FN_ENTER(0x2db18u);
  net_receive();
  RET();
}

void netmsg_queue_send_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_queue_send);
  FN_ENTER(0x2de5cu);
  netmsg_queue_send((gptr)EAX);
  RET();
}

void net_process_packets_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_process_packets);
  FN_ENTER(0x2df38u);
  net_process_packets();
  RET();
}

void netmsg_snapshot_players_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_snapshot_players);
  FN_ENTER(0x2df98u);
  netmsg_snapshot_players((gptr)EAX);
  RET();
}

void net_end_frame_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_end_frame);
  FN_ENTER(0x2e5c4u);
  AL = (uint8_t)net_end_frame();
  RET();
}

void net_options_write_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_options_write);
  FN_ENTER(0x2e6e0u);
  net_options_write((gptr)EAX);
  RET();
}

void recording_restore_options_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_recording_restore_options);
  FN_ENTER(0x2e8a0u);
  recording_restore_options((gptr)EAX);
  RET();
}

void message_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_message_show);
  FN_ENTER(0x2eac0u);
  message_show((gptr)EAX, (uint32_t)EDX);
  RET();
}

void netmsg_set_names_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_set_names);
  FN_ENTER(0x2eb3cu);
  netmsg_set_names((gptr)EAX, (uint32_t)EDX);
  RET();
}

void netmsg_store_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_store);
  FN_ENTER(0x2ebdcu);
  netmsg_store((gptr)EAX);
  RET();
}

void net_sync_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_sync_init);
  FN_ENTER(0x2ecb8u);
  EAX = (uint32_t)net_sync_init((gptr)EAX);
  RET();
}

void netmsg_count_local_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_count_local);
  FN_ENTER(0x2ecd4u);
  netmsg_count_local((gptr)EAX);
  RET();
}

void netmsg_count_remote_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_netmsg_count_remote);
  FN_ENTER(0x2ed10u);
  netmsg_count_remote((gptr)EAX);
  RET();
}

void net_send_health_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_send_health);
  FN_ENTER(0x2edacu);
  net_send_health();
  RET();
}

void net_wait_box_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_wait_box);
  FN_ENTER(0x2ef40u);
  net_wait_box((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void net_flush_frames_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_flush_frames);
  FN_ENTER(0x2f094u);
  net_flush_frames();
  RET();
}

void net_wait_ready_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_wait_ready);
  FN_ENTER(0x2f0b8u);
  net_wait_ready();
  RET();
}

void net_wait_reply_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_wait_reply);
  FN_ENTER(0x2f128u);
  net_wait_reply();
  RET();
}

void credits_frame_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_credits_frame);
  FN_ENTER(0x2f1c0u);
  credits_frame((uint32_t)EAX);
  RET();
}

void credits_play_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_credits_play);
  FN_ENTER(0x2f220u);
  credits_play();
  RET();
}

void ending_frame_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_ending_frame_draw);
  FN_ENTER(0x2f4e0u);
  ending_frame_draw();
  RET();
}

void str_first_line_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_first_line);
  FN_ENTER(0x2f558u);
  EAX = (uint32_t)str_first_line((gptr)EAX);
  RET();
}

void ending_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_ending_show);
  FN_ENTER(0x2f588u);
  ending_show();
  RET();
}

void health_bars_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_health_bars_draw);
  FN_ENTER(0x2fb00u);
  health_bars_draw();
  RET();
}

void stun_bars_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_stun_bars_draw);
  FN_ENTER(0x2ff24u);
  stun_bars_draw();
  RET();
}

void str_insert_char_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_insert_char);
  FN_ENTER(0x3057cu);
  str_insert_char((gptr)EAX, (uint32_t)EDX);
  RET();
}

void number_format_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_number_format);
  FN_ENTER(0x305b8u);
  number_format((gptr)EAX, (int32_t)EDX);
  RET();
}

void fight_photo_take_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_fight_photo_take);
  FN_ENTER(0x30608u);
  fight_photo_take();
  RET();
}

void fight_frame_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_fight_frame_show);
  FN_ENTER(0x30908u);
  fight_frame_show();
  RET();
}

void hars_check_hits_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_hars_check_hits);
  FN_ENTER(0x3092cu);
  hars_check_hits();
  RET();
}

void fight_run_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_fight_run);
  FN_ENTER(0x30c08u);
  EAX = (uint32_t)fight_run((int32_t)EAX);
  RET();
}

void file_exists_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_file_exists);
  FN_ENTER(0x33d00u);
  EAX = (uint32_t)file_exists((gptr)EAX);
  RET();
}

void font_draw_text8_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_font_draw_text8);
  FN_ENTER(0x33db0u);
  font_draw_text8((gptr)EAX, (gptr)EDX, (int32_t)EBX, (int32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void str_begins_with_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_begins_with);
  FN_ENTER(0x33ff8u);
  EAX = (uint32_t)str_begins_with((gptr)EAX, (gptr)EDX);
  RET();
}

void text_apply_tag_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_apply_tag);
  FN_ENTER(0x34038u);
  AX = (uint16_t)text_apply_tag((gptr)EAX);
  RET();
}

void text_width_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_width);
  FN_ENTER(0x34384u);
  EAX = (uint32_t)text_width((gptr)EAX, (int32_t)EDX);
  RET();
}

void text_draw_styled_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_draw_styled);
  FN_ENTER(0x34424u);
  text_draw_styled((gptr)EAX, (gptr)EDX, (int32_t)EBX, (int32_t)ECX);
  RET();
}

void text_draw_tagged_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_draw_tagged);
  FN_ENTER(0x345e8u);
  text_draw_tagged((gptr)EAX, (gptr)EDX, (int32_t)EBX, (int32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void font_draw_text_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_font_draw_text);
  FN_ENTER(0x3474cu);
  font_draw_text((gptr)EAX, (gptr)EDX, (int32_t)EBX, (int32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void text_line_break_pixels_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_line_break_pixels);
  FN_ENTER(0x34bb0u);
  AX = (uint16_t)text_line_break_pixels((gptr)EAX, (gptr)EDX, (int32_t)EBX);
  RET();
}

void str_remove_newlines_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_remove_newlines);
  FN_ENTER(0x34cc8u);
  str_remove_newlines((gptr)EAX, (int32_t)EDX);
  RET();
}

void str_trim_right_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_trim_right);
  FN_ENTER(0x34d14u);
  str_trim_right((gptr)EAX);
  RET();
}

void text_draw_lines_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_draw_lines);
  FN_ENTER(0x34d48u);
  text_draw_lines((gptr)EAX, (gptr)EDX, (int32_t)EBX, (int32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16));
  RET_N(16);
}

void text_draw_wrapped_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_draw_wrapped);
  FN_ENTER(0x34f24u);
  text_draw_wrapped((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (gptr)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16), (uint32_t)S32(ESP + 20), (uint32_t)S32(ESP + 24));
  RET_N(24);
}

void text_wrapped_height_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_wrapped_height);
  FN_ENTER(0x35258u);
  EAX = (uint32_t)text_wrapped_height((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (gptr)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16), (uint32_t)S32(ESP + 20), (uint32_t)S32(ESP + 24));
  RET_N(24);
}

void text_line_break_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_line_break);
  FN_ENTER(0x354f0u);
  EAX = (uint32_t)text_line_break((uint32_t)EAX, (gptr)EDX, (gptr)EBX, (uint32_t)ECX);
  RET();
}

void str_pad_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_pad);
  FN_ENTER(0x355a0u);
  str_pad((gptr)EAX, (gptr)EDX, (int32_t)EBX);
  RET();
}

void text_draw_page_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_draw_page);
  FN_ENTER(0x355e0u);
  text_draw_page((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16));
  RET_N(16);
}

void gtxt_font_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_gtxt_font_init);
  FN_ENTER(0x357d8u);
  EAX = (uint32_t)gtxt_font_init((gptr)EAX);
  RET();
}

void delay_short_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_delay_short);
  FN_ENTER(0x365d4u);
  delay_short();
  RET();
}

void text_draw_wrapped8_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_draw_wrapped8);
  FN_ENTER(0x365e0u);
  text_draw_wrapped8((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (gptr)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16), (uint32_t)S32(ESP + 20));
  RET_N(20);
}

void text_draw_shaded_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_draw_shaded);
  FN_ENTER(0x36938u);
  text_draw_shaded((gptr)EAX, (gptr)EDX, (int32_t)EBX, (int32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void text_input_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_input);
  FN_ENTER(0x36eb8u);
  EAX = (uint32_t)text_input((gptr)EAX, (gptr)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16));
  RET_N(16);
}

void help_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_help_show);
  FN_ENTER(0x37b80u);
  help_show((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void intro_frame_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_intro_frame);
  FN_ENTER(0x37e60u);
  intro_frame((uint32_t)EAX);
  RET();
}

void intro_play_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_intro_play);
  FN_ENTER(0x37ec0u);
  intro_play();
  RET();
}

void keyboard_interrupt_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_keyboard_interrupt);
  FN_ENTER(0x38170u);
  uint32_t saved_eax = EAX;
  keyboard_interrupt();
  EAX = saved_eax;
  cpu.ret = POP32(); cpu.cs = (uint16_t)POP32(); set_eflags(POP32());
}

void keyboard_install_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_keyboard_install);
  FN_ENTER(0x381c0u);
  EAX = (uint32_t)keyboard_install((gptr)EAX);
  RET();
}

void keyboard_uninstall_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_keyboard_uninstall);
  FN_ENTER(0x38208u);
  EAX = (uint32_t)keyboard_uninstall((gptr)EAX);
  RET();
}

void timer_interrupt_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_timer_interrupt);
  FN_ENTER(0x38228u);
  uint32_t saved_eax = EAX;
  timer_interrupt();
  EAX = saved_eax;
  cpu.ret = POP32(); cpu.cs = (uint16_t)POP32(); set_eflags(POP32());
}

void timer_install_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_timer_install);
  FN_ENTER(0x382a8u);
  EAX = (uint32_t)timer_install((gptr)EAX);
  RET();
}

void timer_uninstall_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_timer_uninstall);
  FN_ENTER(0x3830cu);
  EAX = (uint32_t)timer_uninstall((gptr)EAX);
  RET();
}

void main_construct_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_main_construct);
  FN_ENTER(0x38340u);
  main_construct();
  RET();
}

void read_setup_ini_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_read_setup_ini);
  FN_ENTER(0x383c8u);
  read_setup_ini();
  RET();
}

void main_menu_run_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_main_menu_run);
  FN_ENTER(0x384ecu);
  main_menu_run();
  RET();
}

void game_main_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_game_main);
  FN_ENTER(0x38df4u);
  EAX = (uint32_t)game_main((int32_t)EAX, (gptr)EDX);
  RET();
}

void fatal_message_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_fatal_message);
  FN_ENTER(0x39518u);
  fatal_message((int32_t)EAX, (int32_t)EDX, (gptr)EBX);
  RET();
}

void fatal_error_abi(void) {
  ORIGINAL_IF_CHOSEN(hook_fatal_error);
  FN_ENTER(0x39524u);
  fatal_error((gptr)EAX, (uint32_t)EDX, (gptr)EBX);
  RET();
}

void photo_array_exit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_photo_array_exit);
  FN_ENTER(0x39860u);
  photo_array_exit((gptr)EAX);
  RET();
}

void lab_robot_exit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_robot_exit);
  FN_ENTER(0x39880u);
  lab_robot_exit();
  RET();
}

void lab_robot_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_robot_init);
  FN_ENTER(0x3989cu);
  lab_robot_init();
  RET();
}

void tournament_enter_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_tournament_enter);
  FN_ENTER(0x398c0u);
  tournament_enter((gptr)EAX);
  RET();
}

void robot_has_file_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_robot_has_file);
  FN_ENTER(0x39f8cu);
  EAX = (uint32_t)robot_has_file((uint32_t)EAX);
  RET();
}

void robot_is_sold_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_robot_is_sold);
  FN_ENTER(0x39facu);
  EAX = (uint32_t)robot_is_sold((uint32_t)EAX);
  RET();
}

void rival_strength_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_rival_strength);
  FN_ENTER(0x39fccu);
  EAX = (uint32_t)rival_strength((gptr)EAX);
  RET();
}

void rival_value_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_rival_value);
  FN_ENTER(0x3a0c4u);
  EAX = (uint32_t)rival_value((gptr)EAX);
  RET();
}

void rival_spend_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_rival_spend);
  FN_ENTER(0x3a1a0u);
  rival_spend((gptr)EAX);
  RET();
}

void tournament_round_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_tournament_round);
  FN_ENTER(0x3adc0u);
  tournament_round((gptr)EAX, (uint32_t)EDX);
  RET();
}

void pilot_rank_rivals_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_rank_rivals);
  FN_ENTER(0x3b378u);
  pilot_rank_rivals((gptr)EAX);
  RET();
}

void rival_from_pilot_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_rival_from_pilot);
  FN_ENTER(0x3b400u);
  rival_from_pilot((gptr)EAX, (gptr)EDX);
  RET();
}

void opponent_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_opponent_load);
  FN_ENTER(0x3b644u);
  EAX = (uint32_t)opponent_load((gptr)EAX, (gptr)EDX);
  RET();
}

void pilot_from_rival_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_from_rival);
  FN_ENTER(0x3b834u);
  pilot_from_rival((gptr)EAX, (gptr)EDX);
  RET();
}

void mechlab_draw_disabled_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_draw_disabled);
  FN_ENTER(0x3ba50u);
  mechlab_draw_disabled((int32_t)EAX, (int32_t)EDX);
  RET();
}

void mechlab_start_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_start);
  FN_ENTER(0x3bac0u);
  mechlab_start();
  RET();
}

void palette_fade_toward_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_fade_toward);
  FN_ENTER(0x3bc20u);
  palette_fade_toward((uint32_t)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void mechlab_present_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_present);
  FN_ENTER(0x3bdbcu);
  mechlab_present();
  RET();
}

void mechlab_fade_out_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_fade_out);
  FN_ENTER(0x3bed8u);
  mechlab_fade_out();
  RET();
}

void mechlab_panel_fade_out_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_panel_fade_out);
  FN_ENTER(0x3bf30u);
  mechlab_panel_fade_out();
  RET();
}

void mechlab_panel_fade_in_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_panel_fade_in);
  FN_ENTER(0x3bf88u);
  mechlab_panel_fade_in();
  RET();
}

void robot_load_limits_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_robot_load_limits);
  FN_ENTER(0x3bfd8u);
  robot_load_limits((int32_t)EAX);
  RET();
}

void mechlab_draw_labels_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_draw_labels);
  FN_ENTER(0x3c0f0u);
  mechlab_draw_labels();
  RET();
}

void pilot_update_prices_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_update_prices);
  FN_ENTER(0x3c764u);
  pilot_update_prices((gptr)EAX);
  RET();
}

void pilot_sell_upgrade_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_sell_upgrade);
  FN_ENTER(0x3cbb0u);
  EAX = (uint32_t)pilot_sell_upgrade((gptr)EAX);
  RET();
}

void mechlab_update_enabled_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_update_enabled);
  FN_ENTER(0x3d140u);
  mechlab_update_enabled();
  RET();
}

void pilot_make_offers_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_make_offers);
  FN_ENTER(0x3d4fcu);
  pilot_make_offers((gptr)EAX);
  RET();
}

void pilot_drop_unaffordable_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_drop_unaffordable);
  FN_ENTER(0x3d5e4u);
  pilot_drop_unaffordable((gptr)EAX);
  RET();
}

void mechlab_press_button_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_press_button);
  FN_ENTER(0x3d718u);
  mechlab_press_button((int32_t)EAX, (uint32_t)EDX);
  RET();
}

void mechlab_select_button_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_select_button);
  FN_ENTER(0x3d798u);
  mechlab_select_button((int32_t)EAX);
  RET();
}

void lab_frame_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_frame);
  FN_ENTER(0x3d850u);
  lab_frame((gptr)EAX);
  RET();
}

void mechlab_draw_panel_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_draw_panel);
  FN_ENTER(0x3eeccu);
  mechlab_draw_panel();
  RET();
}

void lab_run_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_run);
  FN_ENTER(0x3f218u);
  lab_run();
  RET();
}

void mechlab_ask_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mechlab_ask);
  FN_ENTER(0x41be8u);
  EAX = (uint32_t)mechlab_ask();
  RET();
}

void lab_trade_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_trade);
  FN_ENTER(0x41f08u);
  lab_trade();
  RET();
}

void lab_upgrades_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_upgrades);
  FN_ENTER(0x4253cu);
  lab_upgrades((gptr)EAX);
  RET();
}

void gauge_draw_small_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_gauge_draw_small);
  FN_ENTER(0x43c70u);
  gauge_draw_small((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX);
  RET();
}

void gauge_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_gauge_draw);
  FN_ENTER(0x43e68u);
  gauge_draw((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX);
  RET();
}

void lab_show_pilot_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_show_pilot);
  FN_ENTER(0x4404cu);
  lab_show_pilot((gptr)EAX);
  RET();
}

void pilot_filename_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_filename);
  FN_ENTER(0x44878u);
  EAX = (uint32_t)pilot_filename((gptr)EAX, (gptr)EDX);
  RET();
}

void pilot_load_named_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_load_named);
  FN_ENTER(0x44930u);
  EAX = (uint32_t)pilot_load_named((gptr)EAX, (gptr)EDX);
  RET();
}

void pilot_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_load);
  FN_ENTER(0x44bd8u);
  EAX = (uint32_t)pilot_load((gptr)EAX, (gptr)EDX);
  RET();
}

void pilot_restore_rivals_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_restore_rivals);
  FN_ENTER(0x44e48u);
  pilot_restore_rivals((gptr)EAX);
  RET();
}

void pilot_save_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_save);
  FN_ENTER(0x450bcu);
  pilot_save((gptr)EAX);
  RET();
}

void lab_draw_typing_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_draw_typing);
  FN_ENTER(0x45340u);
  lab_draw_typing();
  RET();
}

void sprite_delete_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_delete);
  FN_ENTER(0x45348u);
  sprite_delete((gptr)EAX);
  RET();
}

void photo_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_photo_draw);
  FN_ENTER(0x4536cu);
  AX = (uint16_t)photo_draw((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX);
  RET();
}

void pilot_load_photo_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_load_photo);
  FN_ENTER(0x45670u);
  pilot_load_photo((gptr)EAX);
  RET();
}

void choose_photo_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_choose_photo);
  FN_ENTER(0x45760u);
  choose_photo((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void lab_show_tournament_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_show_tournament);
  FN_ENTER(0x45840u);
  lab_show_tournament((int32_t)EAX);
  RET();
}

void tournaments_sort_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_tournaments_sort);
  FN_ENTER(0x45d20u);
  tournaments_sort((int32_t)EAX);
  RET();
}

void choose_tournament_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_choose_tournament);
  FN_ENTER(0x45f10u);
  choose_tournament((gptr)EAX);
  RET();
}

void lab_scroll_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_scroll);
  FN_ENTER(0x4605cu);
  AX = (uint16_t)lab_scroll((uint32_t)EAX);
  RET();
}

void lab_new_tournament_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_new_tournament);
  FN_ENTER(0x46708u);
  AX = (uint16_t)lab_new_tournament((gptr)EAX, (uint32_t)EDX);
  RET();
}

void choose_saved_pilot_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_choose_saved_pilot);
  FN_ENTER(0x4733cu);
  choose_saved_pilot((gptr)EAX);
  RET();
}

void list_saved_pilots_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_list_saved_pilots);
  FN_ENTER(0x473a0u);
  AX = (uint16_t)list_saved_pilots();
  RET();
}

void robot_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_robot_free);
  FN_ENTER(0x480c0u);
  robot_free((gptr)EAX);
  RET();
}

void photo_slot_clear_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_photo_slot_clear);
  FN_ENTER(0x48120u);
  photo_slot_clear((gptr)EAX);
  RET();
}

void photo_slot_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_photo_slot_draw);
  FN_ENTER(0x48130u);
  photo_slot_draw((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void sprite_slot_clear_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_slot_clear);
  FN_ENTER(0x48148u);
  EAX = (uint32_t)sprite_slot_clear((gptr)EAX);
  RET();
}

void photo_slot_read_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_photo_slot_read);
  FN_ENTER(0x4816cu);
  photo_slot_read((gptr)EAX, (int32_t)EDX);
  RET();
}

void photo_slot_write_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_photo_slot_write);
  FN_ENTER(0x48240u);
  photo_slot_write((gptr)EAX, (int32_t)EDX);
  RET();
}

void pilot_card_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_card_draw);
  FN_ENTER(0x482dcu);
  pilot_card_draw((gptr)EAX, (int32_t)EDX, (uint32_t)EBX);
  RET();
}

void lab_show_opponents_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lab_show_opponents);
  FN_ENTER(0x48440u);
  lab_show_opponents((int32_t)EAX);
  RET();
}

void choose_opponent_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_choose_opponent);
  FN_ENTER(0x48c40u);
  choose_opponent((gptr)EAX);
  RET();
}

void disabled_shade_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_disabled_shade);
  FN_ENTER(0x48f94u);
  disabled_shade((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void robot_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_robot_load);
  FN_ENTER(0x49160u);
  robot_load((gptr)EAX, (uint32_t)EDX);
  RET();
}

void robot_save_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_robot_save);
  FN_ENTER(0x491c8u);
  robot_save((gptr)EAX, (uint32_t)EDX);
  RET();
}

void photo_cache_exit_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_photo_cache_exit);
  FN_ENTER(0x492b0u);
  photo_cache_exit((gptr)EAX);
  RET();
}

void stat_bar_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_stat_bar_draw);
  FN_ENTER(0x492d0u);
  stat_bar_draw((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void melee_opponents_beaten_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_opponents_beaten);
  FN_ENTER(0x49460u);
  EAX = (uint32_t)melee_opponents_beaten();
  RET();
}

void melee_set_traits_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_set_traits);
  FN_ENTER(0x494bcu);
  melee_set_traits((gptr)EAX, (int32_t)EDX);
  RET();
}

void melee_pulse_colors_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_pulse_colors);
  FN_ENTER(0x49db0u);
  melee_pulse_colors();
  RET();
}

void frame_replace_color_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_frame_replace_color);
  FN_ENTER(0x49fa4u);
  frame_replace_color((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void net_robots_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_robots_init);
  FN_ENTER(0x4a084u);
  net_robots_init((gptr)EAX, (gptr)EDX);
  RET();
}

void melee_dim_portrait_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_dim_portrait);
  FN_ENTER(0x4a24cu);
  melee_dim_portrait((int32_t)EAX);
  RET();
}

void melee_highlight_portrait_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_highlight_portrait);
  FN_ENTER(0x4a42cu);
  melee_highlight_portrait((int32_t)EAX);
  RET();
}

void melee_store_choices_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_store_choices);
  FN_ENTER(0x4a4b8u);
  melee_store_choices();
  RET();
}

void melee_shuffle_opponents_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_shuffle_opponents);
  FN_ENTER(0x4a4d0u);
  melee_shuffle_opponents();
  RET();
}

void melee_opponents_left_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_opponents_left);
  FN_ENTER(0x4a594u);
  EAX = (uint32_t)melee_opponents_left();
  RET();
}

void melee_reset_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_reset);
  FN_ENTER(0x4a5e8u);
  melee_reset();
  RET();
}

void melee_next_opponent_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_next_opponent);
  FN_ENTER(0x4a618u);
  melee_next_opponent();
  RET();
}

void news_continue_box_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_news_continue_box);
  FN_ENTER(0x4b3dcu);
  EAX = (uint32_t)news_continue_box();
  RET();
}

void melee_shade_table_build_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_shade_table_build);
  FN_ENTER(0x4b410u);
  melee_shade_table_build();
  RET();
}

void melee_show_screen_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_show_screen);
  FN_ENTER(0x4b594u);
  melee_show_screen((uint32_t)EAX);
  RET();
}

void melee_play_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_play);
  FN_ENTER(0x4bc84u);
  melee_play();
  RET();
}

void text_draw_outlined_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_draw_outlined);
  FN_ENTER(0x4d82cu);
  text_draw_outlined((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4));
  RET_N(4);
}

void draw_text_shadowed_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_draw_text_shadowed);
  FN_ENTER(0x4d8dcu);
  draw_text_shadowed((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4));
  RET_N(4);
}

void melee_name_upper_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_name_upper);
  FN_ENTER(0x4d940u);
  melee_name_upper((gptr)EAX);
  RET();
}

void text_draw_wrapped_shadowed_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_draw_wrapped_shadowed);
  FN_ENTER(0x4d984u);
  text_draw_wrapped_shadowed((int32_t)EAX, (int32_t)EDX, (gptr)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16), (uint32_t)S32(ESP + 20));
  RET_N(20);
}

void melee_run_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_melee_run);
  FN_ENTER(0x4dc30u);
  melee_run();
  RET();
}

void scale_by_factor_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_scale_by_factor);
  FN_ENTER(0x512b0u);
  EAX = (uint32_t)scale_by_factor((int32_t)EAX, (int32_t)EDX);
  RET();
}

void har_queue_mirrored_input_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_queue_mirrored_input);
  FN_ENTER(0x512f8u);
  har_queue_mirrored_input((gptr)EAX, (uint32_t)EDX);
  RET();
}

void har_queue_input_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_queue_input);
  FN_ENTER(0x51318u);
  har_queue_input((gptr)EAX, (uint32_t)EDX);
  RET();
}

void har_poll_input_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_poll_input);
  FN_ENTER(0x514f0u);
  har_poll_input((gptr)EAX, (uint32_t)EDX);
  RET();
}

void har_read_inputs_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_read_inputs);
  FN_ENTER(0x52f50u);
  har_read_inputs((gptr)EAX);
  RET();
}

void har_mirror_direction_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_mirror_direction);
  FN_ENTER(0x533e0u);
  har_mirror_direction((gptr)EAX, (gptr)EDX);
  RET();
}

void ai_answer_move_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_ai_answer_move);
  FN_ENTER(0x534a0u);
  ai_answer_move((gptr)EAX, (gptr)EDX);
  RET();
}

void har_press_keys_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_press_keys);
  FN_ENTER(0x53fd4u);
  har_press_keys((gptr)EAX, (gptr)EDX);
  RET();
}

void har_update_move_state_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_har_update_move_state);
  FN_ENTER(0x540d8u);
  har_update_move_state((gptr)EAX, (gptr)EDX);
  RET();
}

void money_format_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_money_format);
  FN_ENTER(0x557e8u);
  EAX = (uint32_t)money_format((int32_t)EAX);
  RET();
}

void pilot_apply_colors_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_pilot_apply_colors);
  FN_ENTER(0x55878u);
  pilot_apply_colors((gptr)EAX, (uint32_t)EDX);
  RET();
}

void robot_palette_build_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_robot_palette_build);
  FN_ENTER(0x559c8u);
  robot_palette_build((gptr)EAX, (uint32_t)EDX);
  RET();
}

void menu_read_players_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_read_players);
  FN_ENTER(0x55ae0u);
  AX = (uint16_t)menu_read_players((gptr)EAX, (gptr)EDX);
  RET();
}

void get_ticks_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_get_ticks);
  FN_ENTER(0x55b60u);
  EAX = (uint32_t)get_ticks();
  RET();
}

void delay_ticks_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_delay_ticks);
  FN_ENTER(0x55bfcu);
  delay_ticks((int32_t)EAX);
  RET();
}

void fixed_sqrt_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_fixed_sqrt);
  FN_ENTER(0x55c88u);
  EAX = (uint32_t)fixed_sqrt((int32_t)EAX);
  RET();
}

void data_checksum_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_data_checksum);
  FN_ENTER(0x55cc4u);
  EAX = (uint32_t)data_checksum((gptr)EAX, (int32_t)EDX);
  RET();
}

void fight_pause_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_fight_pause);
  FN_ENTER(0x55d00u);
  AX = (uint16_t)fight_pause();
  RET();
}

void blend_table_build_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_blend_table_build);
  FN_ENTER(0x55dd8u);
  blend_table_build();
  RET();
}

void round_lamps_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_round_lamps_show);
  FN_ENTER(0x55ee4u);
  round_lamps_show();
  RET();
}

void anim_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_init);
  FN_ENTER(0x56050u);
  EAX = (uint32_t)anim_init((gptr)EAX);
  RET();
}

void anim_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_free);
  FN_ENTER(0x56118u);
  EAX = (uint32_t)anim_free((gptr)EAX);
  RET();
}

void controls_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_controls_init);
  FN_ENTER(0x561a0u);
  EAX = (uint32_t)controls_init((gptr)EAX);
  RET();
}

void joystick_poll_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_joystick_poll);
  FN_ENTER(0x5627cu);
  joystick_poll((gptr)EAX);
  RET();
}

void settings_apply_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_settings_apply);
  FN_ENTER(0x56334u);
  settings_apply();
  RET();
}

void settings_set_defaults_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_settings_set_defaults);
  FN_ENTER(0x5639cu);
  settings_set_defaults((gptr)EAX);
  RET();
}

void settings_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_settings_load);
  FN_ENTER(0x56478u);
  settings_load((gptr)EAX);
  RET();
}

void settings_save_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_settings_save);
  FN_ENTER(0x56700u);
  settings_save((gptr)EAX);
  RET();
}

void screen_release_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_release);
  FN_ENTER(0x56854u);
  EAX = (uint32_t)screen_release((gptr)EAX);
  RET();
}

void screen_construct_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_construct);
  FN_ENTER(0x5689cu);
  EAX = (uint32_t)screen_construct((gptr)EAX);
  RET();
}

void screen_free_pixels_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_free_pixels);
  FN_ENTER(0x569e4u);
  screen_free_pixels((gptr)EAX);
  RET();
}

void screen_init_buffers_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_init_buffers);
  FN_ENTER(0x56a10u);
  screen_init_buffers((gptr)EAX);
  RET();
}

void set_video_mode_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_set_video_mode);
  FN_ENTER(0x56b34u);
  set_video_mode((gptr)EAX, (uint32_t)EDX);
  RET();
}

void saved_rect_create_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_saved_rect_create);
  FN_ENTER(0x56b50u);
  EAX = (uint32_t)saved_rect_create((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void saved_rect_restore_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_saved_rect_restore);
  FN_ENTER(0x56c18u);
  EAX = (uint32_t)saved_rect_restore((gptr)EAX);
  RET();
}

void keyboard_create_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_keyboard_create);
  FN_ENTER(0x56da4u);
  keyboard_create((gptr)EAX);
  RET();
}

void palette_build_luminance_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_build_luminance);
  FN_ENTER(0x56ddcu);
  palette_build_luminance((gptr)EAX);
  RET();
}

void joystick_calibrate_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_joystick_calibrate);
  FN_ENTER(0x56e54u);
  EAX = (uint32_t)joystick_calibrate((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void palette_compute_brightness_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_compute_brightness);
  FN_ENTER(0x570e4u);
  palette_compute_brightness((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void note_free_memory_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_note_free_memory);
  FN_ENTER(0x57220u);
  EAX = (uint32_t)note_free_memory();
  RET();
}

void palette_find_nearest_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_find_nearest);
  FN_ENTER(0x57238u);
  EAX = (uint32_t)palette_find_nearest((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4), (int32_t)S32(ESP + 8));
  RET_N(8);
}

void palette_noop_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_noop);
  FN_ENTER(0x57338u);
  EAX = (uint32_t)palette_noop((gptr)EAX);
  RET();
}

void ticks_since_last_frame_abi(void) {
  ORIGINAL_IF_CHOSEN(hook_ticks_since_last_frame);
  FN_ENTER(0x57370u);
  EAX = (uint32_t)ticks_since_last_frame((gptr)EAX, (uint32_t)EDX);
  RET();
}

void anim_recolor_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_recolor);
  FN_ENTER(0x573c8u);
  anim_recolor((gptr)EAX);
  RET();
}

void robot_reset_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_robot_reset);
  FN_ENTER(0x57400u);
  EAX = (uint32_t)robot_reset((gptr)EAX);
  RET();
}

void robot_clear_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_robot_clear);
  FN_ENTER(0x5765cu);
  EAX = (uint32_t)robot_clear((gptr)EAX);
  RET();
}

void game_create_globals_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_game_create_globals);
  FN_ENTER(0x57688u);
  game_create_globals();
  RET();
}

void game_free_globals_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_game_free_globals);
  FN_ENTER(0x577b0u);
  game_free_globals();
  RET();
}

void run_order_program_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_run_order_program);
  FN_ENTER(0x57884u);
  run_order_program();
  RET();
}

void menu_input_poll_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_input_poll);
  FN_ENTER(0x57970u);
  menu_input_poll((gptr)EAX);
  RET();
}

void menu_input_read_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_input_read);
  FN_ENTER(0x57d68u);
  AX = (uint16_t)menu_input_read((gptr)EAX, (uint32_t)EDX);
  RET();
}

void menu_cheats_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_menu_cheats);
  FN_ENTER(0x58034u);
  menu_cheats((gptr)EAX);
  RET();
}

void read_controls_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_read_controls);
  FN_ENTER(0x58148u);
  EAX = (uint32_t)read_controls((gptr)EAX, (uint32_t)EDX);
  RET();
}

void joystick_read_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_joystick_read);
  FN_ENTER(0x58448u);
  joystick_read((gptr)EAX);
  RET();
}

void joystick_direction_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_joystick_direction);
  FN_ENTER(0x586ecu);
  joystick_direction((gptr)EAX);
  RET();
}

void wait_key_release_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_wait_key_release);
  FN_ENTER(0x588b0u);
  wait_key_release((gptr)EAX);
  RET();
}

void str_capitalize_sentences_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_capitalize_sentences);
  FN_ENTER(0x589e0u);
  str_capitalize_sentences((gptr)EAX);
  RET();
}

void name_title_case_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_name_title_case);
  FN_ENTER(0x58a88u);
  EAX = (uint32_t)name_title_case((gptr)EAX);
  RET();
}

void news_text_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_news_text);
  FN_ENTER(0x58b4cu);
  news_text((int32_t)EAX, (gptr)EDX, (gptr)EBX);
  RET();
}

void news_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_news_show);
  FN_ENTER(0x58f30u);
  news_show((gptr)EAX, (gptr)EDX);
  RET();
}

void dirty_cells_clear_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_dirty_cells_clear);
  FN_ENTER(0x59fb0u);
  dirty_cells_clear();
  RET();
}

void dirty_mark_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_dirty_mark);
  FN_ENTER(0x59fc8u);
  dirty_mark((int32_t)S32(ESP + 4), (int32_t)S32(ESP + 8), (int32_t)S32(ESP + 12), (int32_t)S32(ESP + 16));
  RET_N(16);
}

void dirty_mark_rect_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_dirty_mark_rect);
  FN_ENTER(0x5a138u);
  dirty_mark_rect((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX);
  RET();
}

void remap_bytes_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_remap_bytes);
  FN_ENTER(0x5a158u);
  remap_bytes((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void remap_dithered_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_remap_dithered);
  FN_ENTER(0x5a188u);
  remap_dithered((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void blend_dithered_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_blend_dithered);
  FN_ENTER(0x5a214u);
  blend_dithered((uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (gptr)S32(ESP + 12), (gptr)S32(ESP + 16));
  RET_N(16);
}

void second_colors_copy_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_second_colors_copy);
  FN_ENTER(0x5a2b4u);
  second_colors_copy((uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (gptr)S32(ESP + 12), (gptr)S32(ESP + 16));
  RET_N(16);
}

void second_colors_copy_reversed_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_second_colors_copy_reversed);
  FN_ENTER(0x5a2d8u);
  second_colors_copy_reversed((uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (gptr)S32(ESP + 12), (gptr)S32(ESP + 16));
  RET_N(16);
}

void copy_dithered_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_copy_dithered);
  FN_ENTER(0x5a304u);
  copy_dithered((uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (gptr)S32(ESP + 12), (gptr)S32(ESP + 16));
  RET_N(16);
}

void copy_dithered_reversed_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_copy_dithered_reversed);
  FN_ENTER(0x5a35cu);
  copy_dithered_reversed((uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (gptr)S32(ESP + 12), (gptr)S32(ESP + 16));
  RET_N(16);
}

void mix_add_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mix_add);
  FN_ENTER(0x5a3d0u);
  mix_add((uint32_t)S32(ESP + 4), (gptr)S32(ESP + 8), (gptr)S32(ESP + 12));
  RET_N(12);
}

void mix_add_reversed_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mix_add_reversed);
  FN_ENTER(0x5a484u);
  mix_add_reversed((uint32_t)S32(ESP + 4), (gptr)S32(ESP + 8), (gptr)S32(ESP + 12));
  RET_N(12);
}

void shade_dithered_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_shade_dithered);
  FN_ENTER(0x5a4b8u);
  shade_dithered((uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (gptr)S32(ESP + 12), (gptr)S32(ESP + 16));
  RET_N(16);
}

void shade_dithered_reversed_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_shade_dithered_reversed);
  FN_ENTER(0x5a540u);
  shade_dithered_reversed((uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (gptr)S32(ESP + 12), (gptr)S32(ESP + 16));
  RET_N(16);
}

void sprite_draw_with_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_draw_with);
  FN_ENTER(0x5a5d8u);
  sprite_draw_with((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4));
  RET_N(4);
}

void sprite_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_draw);
  FN_ENTER(0x5aa3cu);
  sprite_draw((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void sprite_draw_plain_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_draw_plain);
  FN_ENTER(0x5b8c8u);
  sprite_draw_plain((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void sprite_draw_shadow_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_draw_shadow);
  FN_ENTER(0x5bc7cu);
  sprite_draw_shadow((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void record_write_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_record_write);
  FN_ENTER(0x5c834u);
  record_write((gptr)EAX, (int32_t)EDX);
  RET();
}

void record_read_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_record_read);
  FN_ENTER(0x5c870u);
  record_read((gptr)EAX, (int32_t)EDX);
  RET();
}

void draw_list_add_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_draw_list_add);
  FN_ENTER(0x5caa0u);
  EAX = (uint32_t)draw_list_add((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (gptr)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16), (uint32_t)S32(ESP + 20), (uint32_t)S32(ESP + 24), (uint32_t)S32(ESP + 28), (uint32_t)S32(ESP + 32), (uint32_t)S32(ESP + 36));
  RET_N(36);
}

void anim_table_new_frame_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_table_new_frame);
  FN_ENTER(0x5cd48u);
  anim_table_new_frame((gptr)EAX);
  RET();
}

void draw_message_box_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_draw_message_box);
  FN_ENTER(0x5cd80u);
  draw_message_box((gptr)EAX);
  RET();
}

void frame_present_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_frame_present);
  FN_ENTER(0x5cea8u);
  frame_present();
  RET();
}

void sprite_hit_test_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_hit_test);
  FN_ENTER(0x5cfa4u);
  EAX = (uint32_t)sprite_hit_test((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void sprite_present_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_present);
  FN_ENTER(0x5cfdcu);
  sprite_present((gptr)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void draw_list_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_draw_list_draw);
  FN_ENTER(0x5d0a0u);
  draw_list_draw((gptr)EAX, (uint32_t)EDX);
  RET();
}

void record_same_size_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_record_same_size);
  FN_ENTER(0x5d284u);
  EAX = (uint32_t)record_same_size((gptr)EAX, (gptr)EDX);
  RET();
}

void record_checksum_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_record_checksum);
  FN_ENTER(0x5d2a0u);
  EAX = (uint32_t)record_checksum((gptr)EAX);
  RET();
}

void colors_map_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_colors_map);
  FN_ENTER(0x5d2d0u);
  colors_map((gptr)EAX, (int32_t)EDX);
  RET();
}

void colors_blend_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_colors_blend);
  FN_ENTER(0x5d300u);
  colors_blend((gptr)EAX, (gptr)EDX, (int32_t)EBX);
  RET();
}

void colors_blend_reversed_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_colors_blend_reversed);
  FN_ENTER(0x5d338u);
  colors_blend_reversed((gptr)EAX, (gptr)EDX, (int32_t)EBX);
  RET();
}

void sprite_draw_reduced_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_draw_reduced);
  FN_ENTER(0x5d368u);
  sprite_draw_reduced((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4));
  RET_N(4);
}

void sprite_encode_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_encode);
  FN_ENTER(0x5daf8u);
  EAX = (uint32_t)sprite_encode((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void sprite_grab_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_grab);
  FN_ENTER(0x5df2cu);
  sprite_grab((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void sprite_draw_with2_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_draw_with2);
  FN_ENTER(0x5e0d8u);
  sprite_draw_with2((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4));
  RET_N(4);
}

void sprite_recolor_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_recolor);
  FN_ENTER(0x5e0e8u);
  sprite_recolor((gptr)EAX);
  RET();
}

void sprite_shift_colors_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_shift_colors);
  FN_ENTER(0x5e198u);
  sprite_shift_colors((gptr)EAX);
  RET();
}

void sprite_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_init);
  FN_ENTER(0x5e240u);
  EAX = (uint32_t)sprite_init((gptr)EAX);
  RET();
}

void sprite_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sprite_free);
  FN_ENTER(0x5e264u);
  EAX = (uint32_t)sprite_free((gptr)EAX);
  RET();
}

void anim_block_clear_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_anim_block_clear);
  FN_ENTER(0x5e284u);
  EAX = (uint32_t)anim_block_clear((gptr)EAX);
  RET();
}

void empty_function_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_empty_function);
  FN_ENTER(0x5e2a4u);
  empty_function();
  RET();
}

void random_below_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_random_below);
  FN_ENTER(0x5e2b0u);
  EAX = (uint32_t)random_below((uint32_t)EAX);
  RET();
}

void random_seed_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_random_seed);
  FN_ENTER(0x5e45cu);
  random_seed((uint32_t)EAX);
  RET();
}

void palette_set_all_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_set_all);
  FN_ENTER(0x5e500u);
  palette_set_all((gptr)EAX, (gptr)EDX);
  RET();
}

void set_palette_range_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_set_palette_range);
  FN_ENTER(0x5e588u);
  set_palette_range((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (gptr)ECX);
  RET();
}

void palette_set_level_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_set_level);
  FN_ENTER(0x5e630u);
  palette_set_level((gptr)EAX, (uint32_t)EDX);
  RET();
}

void palette_set_brightness_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_set_brightness);
  FN_ENTER(0x5e728u);
  palette_set_brightness((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void screen_get_pixel_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_get_pixel);
  FN_ENTER(0x5e888u);
  AL = (uint8_t)screen_get_pixel((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void screen_put_pixel_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_put_pixel);
  FN_ENTER(0x5e8c0u);
  screen_put_pixel((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX);
  RET();
}

void screen_remap_rect_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_remap_rect);
  FN_ENTER(0x5e8dcu);
  screen_remap_rect((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void screen_fill_rect_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_fill_rect);
  FN_ENTER(0x5e96cu);
  screen_fill_rect((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void screen_rect_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_rect);
  FN_ENTER(0x5ea24u);
  screen_rect((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void screen_line_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_line);
  FN_ENTER(0x5ea94u);
  screen_line((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8));
  RET_N(8);
}

void palette_tint_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_tint);
  FN_ENTER(0x5ec68u);
  palette_tint((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX, (int32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12), (uint32_t)S32(ESP + 16));
  RET_N(16);
}

void screen_copy_rect_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_copy_rect);
  FN_ENTER(0x5efbcu);
  screen_copy_rect((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void palette_present_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_present);
  FN_ENTER(0x5f0c4u);
  palette_present((gptr)EAX);
  RET();
}

void screen_present_all_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_present_all);
  FN_ENTER(0x5f274u);
  screen_present_all();
  RET();
}

void palette_fade_in_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_fade_in);
  FN_ENTER(0x5f298u);
  palette_fade_in((gptr)EAX);
  RET();
}

void palette_fade_out_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_fade_out);
  FN_ENTER(0x5f2c4u);
  palette_fade_out((gptr)EAX);
  RET();
}

void screen_set_scroll_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_set_scroll);
  FN_ENTER(0x5f380u);
  screen_set_scroll((uint32_t)EAX, (int32_t)EDX, (int32_t)EBX);
  RET();
}

void palette_pulse_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_pulse);
  FN_ENTER(0x5f434u);
  palette_pulse((gptr)EAX, (uint32_t)EDX);
  RET();
}

void progress_bar_update_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_progress_bar_update);
  FN_ENTER(0x5f48cu);
  progress_bar_update((gptr)EAX);
  RET();
}

void wait_retrace_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_wait_retrace);
  FN_ENTER(0x5f670u);
  wait_retrace();
  RET();
}

void screen_draw_grid_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_draw_grid);
  FN_ENTER(0x5f6a4u);
  screen_draw_grid((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX, (uint32_t)ECX, (uint32_t)S32(ESP + 4), (uint32_t)S32(ESP + 8), (uint32_t)S32(ESP + 12));
  RET_N(12);
}

void palette_fade_shades_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_palette_fade_shades);
  FN_ENTER(0x5f798u);
  palette_fade_shades((gptr)EAX, (uint32_t)EDX);
  RET();
}

void str_is_blank_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_is_blank);
  FN_ENTER(0x5f9e0u);
  EAX = (uint32_t)str_is_blank((gptr)EAX);
  RET();
}

void scores_clear_blank_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_scores_clear_blank);
  FN_ENTER(0x5fa1cu);
  scores_clear_blank();
  RET();
}

void scores_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_scores_draw);
  FN_ENTER(0x5fa7cu);
  scores_draw();
  RET();
}

void scores_sort_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_scores_sort);
  FN_ENTER(0x5fcf8u);
  EAX = (uint32_t)scores_sort((int32_t)EAX);
  RET();
}

void scores_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_scores_show);
  FN_ENTER(0x5fdc4u);
  scores_show((int32_t)EAX);
  RET();
}

void scores_enter_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_scores_enter);
  FN_ENTER(0x600f8u);
  scores_enter((gptr)EAX);
  RET();
}

void load_menu_strings_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_load_menu_strings);
  FN_ENTER(0x60310u);
  load_menu_strings((int32_t)EAX, (int32_t)EDX);
  RET();
}

void scores_name_upper_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_scores_name_upper);
  FN_ENTER(0x6036cu);
  scores_name_upper((gptr)EAX);
  RET();
}

void help_bar_draw_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_help_bar_draw);
  FN_ENTER(0x603b0u);
  help_bar_draw();
  RET();
}

void help_bar_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_help_bar_show);
  FN_ENTER(0x605c4u);
  help_bar_show((int32_t)EAX);
  RET();
}

void keys_menu_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_keys_menu);
  FN_ENTER(0x606e8u);
  keys_menu((int32_t)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (gptr)S32(ESP + 4));
  RET_N(4);
}

void video_menu_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_video_menu);
  FN_ENTER(0x608fcu);
  video_menu();
  RET();
}

void advanced_menu_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_advanced_menu);
  FN_ENTER(0x60e14u);
  advanced_menu();
  RET();
}

void gameplay_menu_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_gameplay_menu);
  FN_ENTER(0x6157cu);
  gameplay_menu();
  RET();
}

void joystick_menu_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_joystick_menu);
  FN_ENTER(0x62598u);
  joystick_menu((int32_t)EAX);
  RET();
}

void input_device_setup_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_input_device_setup);
  FN_ENTER(0x627e0u);
  input_device_setup((int32_t)EAX);
  RET();
}

void input_menu_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_input_menu);
  FN_ENTER(0x62904u);
  input_menu((int32_t)EAX);
  RET();
}

void config_menu_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_config_menu);
  FN_ENTER(0x62c24u);
  config_menu((uint32_t)EAX);
  RET();
}

void fight_menu_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_fight_menu);
  FN_ENTER(0x63314u);
  fight_menu((uint32_t)EAX);
  RET();
}

void sound_card_is_none_or_ultrasound_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_card_is_none_or_ultrasound);
  FN_ENTER(0x63874u);
  AX = (uint16_t)sound_card_is_none_or_ultrasound();
  RET();
}

void inputs_check_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_inputs_check);
  FN_ENTER(0x63884u);
  inputs_check();
  RET();
}

void repair_cost_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_repair_cost);
  FN_ENTER(0x63a90u);
  EAX = (uint32_t)repair_cost((gptr)EAX);
  RET();
}

void shop_run_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_shop_run);
  FN_ENTER(0x63bc8u);
  shop_run();
  RET();
}

void text_sound_schedule_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_sound_schedule);
  FN_ENTER(0x64fe8u);
  text_sound_schedule((int32_t)EAX);
  RET();
}

void text_sound_play_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_text_sound_play);
  FN_ENTER(0x6510cu);
  text_sound_play((uint32_t)S32(ESP + 4));
  RET_N(4);
}

void load_block_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_load_block);
  FN_ENTER(0x65250u);
  load_block((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void read_block_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_read_block);
  FN_ENTER(0x652c0u);
  read_block((gptr)EAX, (uint32_t)EDX);
  RET();
}

void write_string_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_write_string);
  FN_ENTER(0x65308u);
  write_string((gptr)EAX, (uint32_t)EDX);
  RET();
}

void str_assign_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_assign);
  FN_ENTER(0x65354u);
  str_assign((gptr)EAX, (gptr)EDX);
  RET();
}

void str_replace_char_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_replace_char);
  FN_ENTER(0x653c4u);
  str_replace_char((gptr)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void str_upper_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_upper);
  FN_ENTER(0x65404u);
  str_upper((gptr)EAX);
  RET();
}

void str_remove_char_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_remove_char);
  FN_ENTER(0x65448u);
  str_remove_char((gptr)EAX, (uint32_t)EDX);
  RET();
}

void str_has_prefix_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_has_prefix);
  FN_ENTER(0x654a0u);
  EAX = (uint32_t)str_has_prefix((gptr)EAX, (gptr)EDX);
  RET();
}

void lang_string_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_lang_string);
  FN_ENTER(0x654e4u);
  EAX = (uint32_t)lang_string((int32_t)EAX);
  RET();
}

void str_visible_length_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_visible_length);
  FN_ENTER(0x657d8u);
  EAX = (uint32_t)str_visible_length((gptr)EAX);
  RET();
}

void tournament_ending_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_tournament_ending_show);
  FN_ENTER(0x65820u);
  tournament_ending_show();
  RET();
}

void vs_random_dark_x_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_vs_random_dark_x);
  FN_ENTER(0x66100u);
  EAX = (uint32_t)vs_random_dark_x((int32_t)EAX, (int32_t)EDX);
  RET();
}

void vs_show_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_vs_show);
  FN_ENTER(0x66180u);
  vs_show((uint32_t)EAX);
  RET();
}

void voice_start_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_start);
  FN_ENTER(0x67f30u);
  EAX = (uint32_t)voice_start((gptr)EAX);
  RET();
}

void voice_set_rate_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_set_rate);
  FN_ENTER(0x67f54u);
  voice_set_rate((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void sound_update_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_update);
  FN_ENTER(0x67f78u);
  sound_update();
  RET();
}

void voice_set_volume_target_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_set_volume_target);
  FN_ENTER(0x68888u);
  voice_set_volume_target((int32_t)EAX, (uint32_t)EDX);
  RET();
}

void voice_set_fade_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_set_fade);
  FN_ENTER(0x68898u);
  voice_set_fade((int32_t)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void voice_set_pan_source_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_set_pan_source);
  FN_ENTER(0x688b8u);
  voice_set_pan_source((int32_t)EAX, (uint32_t)EDX);
  RET();
}

void voice_set_pan_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_set_pan);
  FN_ENTER(0x688c8u);
  voice_set_pan((uint32_t)EAX, (int32_t)EDX);
  RET();
}

void voice_stop_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_stop);
  FN_ENTER(0x68940u);
  voice_stop((uint32_t)EAX);
  RET();
}

void voice_set_volume_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_set_volume);
  FN_ENTER(0x68984u);
  voice_set_volume((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void voice_is_playing_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_is_playing);
  FN_ENTER(0x689b8u);
  EAX = (uint32_t)voice_is_playing((uint32_t)EAX);
  RET();
}

void music_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_music_load);
  FN_ENTER(0x689f4u);
  EAX = (uint32_t)music_load((uint32_t)EAX);
  RET();
}

void sample_load_masi_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sample_load_masi);
  FN_ENTER(0x68b50u);
  EAX = (uint32_t)sample_load_masi((uint32_t)EAX, (gptr)EDX);
  RET();
}

void sample_free_masi_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sample_free_masi);
  FN_ENTER(0x68b78u);
  sample_free_masi((gptr)EAX);
  RET();
}

void music_unload_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_music_unload);
  FN_ENTER(0x68b90u);
  music_unload((uint32_t)EAX);
  RET();
}

void music_play_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_music_play);
  FN_ENTER(0x68c30u);
  EAX = (uint32_t)music_play((uint32_t)EAX);
  RET();
}

void music_stop_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_music_stop);
  FN_ENTER(0x68d84u);
  music_stop((uint32_t)EAX);
  RET();
}

void music_set_volume_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_music_set_volume);
  FN_ENTER(0x68dfcu);
  music_set_volume((uint32_t)EAX);
  RET();
}

void sfx_set_volume_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sfx_set_volume);
  FN_ENTER(0x68e34u);
  sfx_set_volume((uint32_t)EAX);
  RET();
}

void music_reload_all_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_music_reload_all);
  FN_ENTER(0x68e50u);
  music_reload_all();
  RET();
}

void music_unload_unwanted_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_music_unload_unwanted);
  FN_ENTER(0x68e84u);
  music_unload_unwanted();
  RET();
}

void music_unload_all_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_music_unload_all);
  FN_ENTER(0x68eb0u);
  music_unload_all();
  RET();
}

void sound_card_is_none_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_card_is_none);
  FN_ENTER(0x68ee4u);
  EAX = (uint32_t)sound_card_is_none();
  RET();
}

void sound_card_is_ultrasound_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_card_is_ultrasound);
  FN_ENTER(0x68fc0u);
  EAX = (uint32_t)sound_card_is_ultrasound();
  RET();
}

void sample_reserve_buffers_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sample_reserve_buffers);
  FN_ENTER(0x69020u);
  sample_reserve_buffers();
  RET();
}

void voice_samples_release_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voice_samples_release);
  FN_ENTER(0x69068u);
  voice_samples_release();
  RET();
}

void sound_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_init);
  FN_ENTER(0x690acu);
  EAX = (uint32_t)sound_init();
  RET();
}

void sound_shutdown_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_shutdown);
  FN_ENTER(0x6922cu);
  sound_shutdown();
  RET();
}

void sound_entry_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_entry_free);
  FN_ENTER(0x6926cu);
  EAX = (uint32_t)sound_entry_free((gptr)EAX);
  RET();
}

void sounds_mark_wanted_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sounds_mark_wanted);
  FN_ENTER(0x692fcu);
  sounds_mark_wanted((gptr)EAX, (uint32_t)EDX);
  RET();
}

void sounds_wanted_size_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sounds_wanted_size);
  FN_ENTER(0x6933cu);
  EAX = (uint32_t)sounds_wanted_size();
  RET();
}

void sounds_load_wanted_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sounds_load_wanted);
  FN_ENTER(0x6937cu);
  sounds_load_wanted();
  RET();
}

void sound_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_load);
  FN_ENTER(0x69444u);
  sound_load((uint32_t)EAX);
  RET();
}

void sounds_unload_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sounds_unload);
  FN_ENTER(0x695ccu);
  sounds_unload();
  RET();
}

void sample_release_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sample_release);
  FN_ENTER(0x69648u);
  sample_release((gptr)EAX);
  RET();
}

void sample_alloc_descriptor_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sample_alloc_descriptor);
  FN_ENTER(0x69688u);
  sample_alloc_descriptor((gptr)EAX);
  RET();
}

void voices_stop_all_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voices_stop_all);
  FN_ENTER(0x696d0u);
  voices_stop_all();
  RET();
}

void voices_finish_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_voices_finish);
  FN_ENTER(0x69700u);
  voices_finish();
  RET();
}

void sound_entry_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_entry_init);
  FN_ENTER(0x69770u);
  EAX = (uint32_t)sound_entry_init((gptr)EAX);
  RET();
}

void sample_load_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sample_load);
  FN_ENTER(0x69788u);
  sample_load((gptr)EAX, (uint32_t)EDX);
  RET();
}

void screen_music_start_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_screen_music_start);
  FN_ENTER(0x698c8u);
  screen_music_start();
  RET();
}

void sound_play_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_play);
  FN_ENTER(0x69914u);
  EAX = (uint32_t)sound_play((gptr)EAX, (int32_t)EDX, (int32_t)EBX, (int32_t)ECX, (int32_t)S32(ESP + 4));
  RET_N(4);
}

void sound_apply_volumes_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_sound_apply_volumes);
  FN_ENTER(0x69d2cu);
  sound_apply_volumes();
  RET();
}

void masi_call_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_call);
  FN_ENTER(0x69d90u);
  masi_call((uint32_t)EAX);
  RET();
}

void masi_init_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_init);
  FN_ENTER(0x69e00u);
  masi_init();
  RET();
}

void masi_detect_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_detect);
  FN_ENTER(0x69e08u);
  EAX = (uint32_t)masi_detect();
  RET();
}

void masi_fn03_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_fn03);
  FN_ENTER(0x69e34u);
  masi_fn03();
  RET();
}

void masi_status_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_status);
  FN_ENTER(0x69e40u);
  EAX = (uint32_t)masi_status();
  RET();
}

void masi_fn05_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_fn05);
  FN_ENTER(0x69e5cu);
  masi_fn05();
  RET();
}

void masi_load_music_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_load_music);
  FN_ENTER(0x69e68u);
  EAX = (uint32_t)masi_load_music((gptr)EAX, (gptr)EDX, (uint32_t)EBX);
  RET();
}

void masi_free_music_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_free_music);
  FN_ENTER(0x69eccu);
  masi_free_music((gptr)EAX);
  RET();
}

void masi_load_sample_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_load_sample);
  FN_ENTER(0x69f00u);
  EAX = (uint32_t)masi_load_sample((gptr)EAX, (gptr)EDX, (uint32_t)EBX);
  RET();
}

void masi_free_sample_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_free_sample);
  FN_ENTER(0x69f8cu);
  masi_free_sample((gptr)EAX);
  RET();
}

void masi_samples_in_game_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_samples_in_game);
  FN_ENTER(0x69fc0u);
  AX = (uint16_t)masi_samples_in_game();
  RET();
}

void masi_fn0e_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_fn0e);
  FN_ENTER(0x6a034u);
  masi_fn0e((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void masi_play_music_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_play_music);
  FN_ENTER(0x6a050u);
  AL = (uint8_t)masi_play_music((gptr)EAX, (gptr)EDX);
  RET();
}

void masi_stop_music_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_stop_music);
  FN_ENTER(0x6a0a4u);
  masi_stop_music();
  RET();
}

void masi_play_sample_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_play_sample);
  FN_ENTER(0x6a0d8u);
  AX = (uint16_t)masi_play_sample((gptr)EAX);
  RET();
}

void masi_stop_channel_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_stop_channel);
  FN_ENTER(0x6a134u);
  masi_stop_channel((uint32_t)EAX);
  RET();
}

void masi_set_channel_volume_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_set_channel_volume);
  FN_ENTER(0x6a150u);
  masi_set_channel_volume((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void masi_set_channel_pan_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_set_channel_pan);
  FN_ENTER(0x6a170u);
  masi_set_channel_pan((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void masi_set_channel_rate_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_set_channel_rate);
  FN_ENTER(0x6a1b0u);
  masi_set_channel_rate((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void masi_set_music_volume_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_set_music_volume);
  FN_ENTER(0x6a1d0u);
  masi_set_music_volume((uint32_t)EAX);
  RET();
}

void masi_set_sfx_volume_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_set_sfx_volume);
  FN_ENTER(0x6a1ecu);
  masi_set_sfx_volume((uint32_t)EAX);
  RET();
}

void find_argument_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_find_argument);
  FN_ENTER(0x6a268u);
  EAX = (uint32_t)find_argument((gptr)EAX);
  RET();
}

void masi_parse_cmdline_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_masi_parse_cmdline);
  FN_ENTER(0x6a2b4u);
  masi_parse_cmdline();
  RET();
}

void dpmi_largest_free_block_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_dpmi_largest_free_block);
  FN_ENTER(0x6a300u);
  EAX = (uint32_t)dpmi_largest_free_block();
  RET();
}

void mem_alloc_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mem_alloc);
  FN_ENTER(0x6a354u);
  EAX = (uint32_t)mem_alloc((uint32_t)EAX);
  RET();
}

void mem_free_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mem_free);
  FN_ENTER(0x6a384u);
  mem_free((gptr)EAX);
  RET();
}

void mem_free_slot_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_mem_free_slot);
  FN_ENTER(0x6a390u);
  mem_free_slot((gptr)EAX);
  RET();
}

void str_scramble_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_scramble);
  FN_ENTER(0x6a3b0u);
  str_scramble((gptr)EAX, (uint32_t)EDX);
  RET();
}

void str_descramble_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_str_descramble);
  FN_ENTER(0x6a404u);
  str_descramble((gptr)EAX, (uint32_t)EDX);
  RET();
}

void net_driver_command_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_driver_command);
  FN_ENTER(0x6a4dau);
  EAX = (uint32_t)net_driver_command((uint32_t)EAX, (uint32_t)EDX);
  RET();
}

void net_hex_number_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_hex_number);
  FN_ENTER(0x6a549u);
  EAX = (uint32_t)net_hex_number((gptr)EAX);
  RET();
}

void net_time_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_time);
  FN_ENTER(0x6a617u);
  EAX = (uint32_t)net_time();
  RET();
}

void net_lib_start_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_lib_start);
  FN_ENTER(0x6a67du);
  EAX = (uint32_t)net_lib_start((int32_t)EAX, (int32_t)EDX, (gptr)EBX, (gptr)ECX);
  RET();
}

void net_lib_send_text_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_lib_send_text);
  FN_ENTER(0x6a837u);
  net_lib_send_text((gptr)EAX);
  RET();
}

void net_lib_poll_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_lib_poll);
  FN_ENTER(0x6a89fu);
  net_lib_poll();
  RET();
}

void net_send_packet_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_send_packet);
  FN_ENTER(0x6a8c7u);
  net_send_packet((uint32_t)EAX);
  RET();
}

void net_receive_packet_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_receive_packet);
  FN_ENTER(0x6a8f8u);
  EAX = (uint32_t)net_receive_packet((uint32_t)EAX);
  RET();
}

void net_has_left_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_has_left);
  FN_ENTER(0x6a92fu);
  EAX = (uint32_t)net_has_left((uint32_t)EAX);
  RET();
}

void net_send_numbered_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_send_numbered);
  FN_ENTER(0x6a967u);
  net_send_numbered((uint32_t)EAX, (uint8_t)EDX);
  RET();
}

void net_numbers_after_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_numbers_after);
  FN_ENTER(0x6a9e5u);
  EAX = (uint32_t)net_numbers_after((uint8_t)EAX, (uint32_t)EDX);
  RET();
}

void net_lib_exchange_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_lib_exchange);
  FN_ENTER(0x6aa38u);
  EAX = (uint32_t)net_lib_exchange((int32_t)EAX, (uint32_t)EDX, (uint32_t)EBX);
  RET();
}

void net_lib_wait_abi(void) {
  ORIGINAL_IF_CHOSEN(guest_net_lib_wait);
  FN_ENTER(0x6ad9du);
  net_lib_wait((uint32_t)EAX);
  RET();
}

