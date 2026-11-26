#include "game.h"
#include "level.h"
#include "player.h"
#include "res.h"

#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#define MENU_FONT_SIZE 80
#define SETTINGS_MENU_FONT_SIZE 40
bool init_game(Game *game) {
  Level *levels = malloc(sizeof(Level) * 4);
  if (!levels) {
    fprintf(stderr, "couldn't allocate levels!\n");
    return false;
  }
  levels[0] = (Level){.starting_pos = (Vector2){0, 148},
                      .path = ASSET("maps/one.map"),
                      .track = LoadMusicStream(ASSET("audio/level_one.ogg"))};
  levels[1] = (Level){.starting_pos = (Vector2){0, 265},
                      .path = ASSET("maps/two.map"),
                      .track = LoadMusicStream(ASSET("audio/level_two.ogg"))};
  levels[2] = (Level){
    .starting_pos = (Vector2){0, -10},
    .path = ASSET("maps/three.map"),
    .track = LoadMusicStream(ASSET("audio/level_three.ogg")),
  };
  levels[3] = (Level){.starting_pos = (Vector2){3, 3},
                      .path = ASSET("maps/four.map"),
                      .track = LoadMusicStream(ASSET("audio/level_four.ogg"))};
  *game =
    (Game){
      .alpha = 0,
      .current_level = 0,
      .state = ST_MAIN_MENU,
      .gs = GS_NORMAL,
      .is_paused = false,
      .save_loaded = false,
      .should_close = false,
      .main_menu = (Menu){.font_size = MENU_FONT_SIZE,
                          .index = 0,
                          .item_count = 3,
                          .items = {(MenuItem){.text = "START",
                                               .color = WHITE,
                                               .type = MI_START},
                                    (MenuItem){.text = "SETTINGS",
                                               .color = WHITE,
                                               .type = MI_SETTINGS},
                                    (MenuItem){
                                      .text = "EXIT",
                                      .color = WHITE,
                                      .type = MI_EXIT,
                                    }}},
      .pause_menu = (Menu){.font_size = MENU_FONT_SIZE,
                           .index = 0,
                           .item_count = 3,
                           .items = {(MenuItem){.text = "CONTINUE",
                                                .color = WHITE,
                                                .type = MI_CONTINUE},
                                     (MenuItem){.text = "SETTINGS",
                                                .color = WHITE,
                                                .type = MI_SETTINGS},
                                     (MenuItem){.text = "EXIT",
                                                .color = WHITE,
                                                .type = MI_EXIT}}},
      .save_menu = (Menu){.font_size = 80,
                          .index = 0,
                          .item_count = 4,
                          .items = {(MenuItem){.text = "SLOT ONE",
                                               .color = WHITE,
                                               .type = MI_SLOT_ONE},
                                    (MenuItem){.text = "SLOT TWO",
                                               .color = WHITE,
                                               .type = MI_SLOT_TWO},
                                    (MenuItem){.text = "SLOT THREE",
                                               .color = WHITE,
                                               .type = MI_SLOT_THREE},
                                    (MenuItem){.text = "EXIT",
                                               .color = WHITE,
                                               .type = MI_EXIT}}

      },
      .settings_menu =
        (Menu){.font_size = SETTINGS_MENU_FONT_SIZE,
               .index = 0,
               .item_count = 5,
               .items = {(MenuItem){.text = "SFX: ON",
                                    .color = WHITE,
                                    .type = MI_SFX},
                         (MenuItem){.text = "MUSIC: ON",
                                    .color = WHITE,
                                    .type = MI_MUSIC},
                         (MenuItem){.text = "DEATH MENU: ON",
                                    .color = WHITE,
                                    .type = MI_DEATH_MENU},
                         (MenuItem){.text = "HUD: ON",
                                    .color = WHITE,
                                    .type = MI_HUD},
                         (MenuItem){.text = "BACK",
                                    .color = WHITE,
                                    .type = MI_BACK}}},
      .levels = levels,
      .sprite_sheet = LoadTexture(ASSET("sprites/main_sheet.png")),
      .background_texture =
        LoadTexture(ASSET("sprites/background.png")),
      .menu_background =
        LoadTexture(ASSET("sprites/menu_background.png")),
      .camera = (Camera2D){.rotation = 0, .zoom = CAMERA_ZOOM},
      .p = INIT_PLAYER,
      .map = load_map_from_file(levels[0].path),
      .font = LoadFont(ASSET("fonts/font.fnt")),
      .menu_select_sound = LoadSound(ASSET("audio/select.wav")),
      .fruit_pickup_sound = LoadSound(ASSET("audio/pickup.wav")),
      .settings =
        (Config){
          .sfx_on = true,
          .hud_on = true,
          .music_on = true,
          .death_menu = true,
        },
      .music_playing = false,
      .ending_track = LoadMusicStream(ASSET("audio/ending.ogg")),
      .ending_music_playing = false,
      .music_fading_to_ending = false,
      .ending_music_fade_progress = 0.0f,
      .music_level = -1,
      .music_fade_level = -1,
      .music_fade_progress = 0.0f,
      .double_jump_notification_timer = 0.0f,
      .ending_phase = ENDING_NONE,
      .ending_timer = 0.0f,
      .ending_position = {0.0f, 0.0f},
      .ending_tree_texture =
        LoadTexture(ASSET("sprites/tree.png")),
      .in_settings = false,
      .active_sign_text = {0},
  };
  init_grass_shader(&game->grass_shader);
  for (int i = 0; i < LEVEL_COUNT; ++i)
    SetMusicVolume(game->levels[i].track, MUSIC_VOLUME);
  SetMusicVolume(game->ending_track, MUSIC_VOLUME);
  SetTextureFilter(game->sprite_sheet, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.dash_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.jump_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.walk_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.dead_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->p.down_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->ending_tree_texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->font.texture, TEXTURE_FILTER_POINT);

  game->target = LoadRenderTexture(INTERNAL_WIDTH, INTERNAL_HEIGHT);
  SetTextureFilter(game->target.texture, TEXTURE_FILTER_POINT);

  // the settings are shared by all the save slots and are kept
  // between the sessions of the game
  if (FileExists(SETTINGS_SAVE_PATH)) {
    load_settings(&game->settings, SETTINGS_SAVE_PATH);
  } else {
    save_settings(game->settings, SETTINGS_SAVE_PATH);
  }

  if (!game->map || !IsTextureValid(game->sprite_sheet)
      || !IsTextureValid(game->background_texture)
      || !IsTextureValid(game->p.texture)
      || !IsTextureValid(game->p.walk_texture)
      || !IsTextureValid(game->p.jump_texture)
      || !IsTextureValid(game->p.dash_texture)
      || !IsTextureValid(game->p.dead_texture)
      || !IsTextureValid(game->p.down_texture)
      || !IsTextureValid(game->ending_tree_texture)
      || !IsTextureValid(game->font.texture)
      || !IsTextureValid(game->target.texture)
      || !IsMusicValid(game->levels[0].track)
      || !IsMusicValid(game->levels[1].track)
      || !IsMusicValid(game->levels[2].track)
      || !IsMusicValid(game->levels[3].track)
      || !IsMusicValid(game->ending_track)
      || !IsSoundValid(game->menu_select_sound)
      || !IsSoundValid(game->fruit_pickup_sound)
      || !IsSoundValid(game->p.dash_sound)
      || !IsSoundValid(game->p.died_sound)) {
    fprintf(stderr, "Game resource initialisation failed\n");
    free_game(game);
    return false;
  }

  SetSoundVolume(game->p.jump_sound, 0.3f);
  return true;
}
void free_game(Game *game) {
  free_map(game->map);
  for (int i = 0; i < LEVEL_COUNT; ++i)
    UnloadMusicStream(game->levels[i].track);
  UnloadMusicStream(game->ending_track);
  free(game->levels);
  UnloadTexture(game->sprite_sheet);
  UnloadTexture(game->background_texture);
  UnloadTexture(game->p.texture);
  UnloadTexture(game->p.dash_texture);
  UnloadTexture(game->p.jump_texture);
  UnloadTexture(game->p.walk_texture);
  UnloadTexture(game->p.dead_texture);
  UnloadTexture(game->p.down_texture);
  UnloadTexture(game->ending_tree_texture);
  UnloadTexture(game->menu_background);
  UnloadSound(game->p.jump_sound);
  UnloadSound(game->p.coin_sound);
  UnloadSound(game->p.dash_sound);
  UnloadSound(game->p.died_sound);
  UnloadSound(game->menu_select_sound);
  UnloadSound(game->fruit_pickup_sound);
  UnloadShader(game->grass_shader.shader);
  UnloadFont(game->font);
  UnloadRenderTexture(game->target);
}
