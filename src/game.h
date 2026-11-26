#ifndef GAME_H
#define GAME_H
#include "camera.h"
#include "config.h"
#include "menu.h"
#include "player.h"
#include "raylib.h"
#include "shader.h"
#include "tile.h"

#include <stdbool.h>
// Maximum length of the text displayed by a sign, messages longer
// than this are truncated
#define SIGN_TEXT_MAX 256
// The volume of the background music
#define MUSIC_VOLUME 0.5f
#define CAMERA_ZOOM 3.0f
#define ENDING_CAMERA_ZOOM 4.5f
#define ENDING_CREDITS_SPEED 100.0f
#define ENDING_CREDITS_CONTENT_HEIGHT 520.0f
typedef enum {
  ENDING_NONE,
  ENDING_SINK,
  ENDING_TREE,
  ENDING_CREDITS,
  ENDING_FINISHED,
} ending_phase_t;
typedef struct {
  float alpha;
  bool is_paused;
  bool save_loaded;
  bool should_close;
  GrassShader grass_shader;
  Player p;
  Map *map;
  int current_level;
  Level *levels;
  gameplay_state_t gs;
  state_t state;
  Menu main_menu;
  Menu pause_menu;
  Menu save_menu;
  Menu loss_menu;
  Menu settings_menu;
  Camera2D camera;
  Texture2D sprite_sheet;
  Texture2D background_texture;
  Texture2D menu_background;
  RenderTexture2D target;
  Font font;
  Sound menu_select_sound;
  Sound fruit_pickup_sound;
  Config settings;
  bool music_playing;
  Music ending_track;
  bool ending_music_playing;
  bool music_fading_to_ending;
  float ending_music_fade_progress;
  int music_level;
  int music_fade_level;
  float music_fade_progress;
  float double_jump_notification_timer;
  ending_phase_t ending_phase;
  float ending_timer;
  Vector2 ending_position;
  Vector2 ending_eye_offset;
  Texture2D ending_tree_texture;
  // the settings menu is shown instead of the menu of the current
  // state
  bool in_settings;

  char active_sign_text[SIGN_TEXT_MAX];
} Game;
bool init_game(Game *game);
void free_game(Game *game);
#endif
