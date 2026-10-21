#ifndef GAME_H
#define GAME_H
#include "camera.h"
#include "menu.h"
#include "player.h"
#include "raylib.h"
#include "shader.h"
#include "tile.h"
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
  Gameplay_State gs;
  state_t state;
  Menu main_menu;
  Menu pause_menu;
  Menu save_menu;
  Menu loss_menu;
  Camera2D camera;
  Texture2D sprite_sheet;
  Texture2D background_texture;
  Texture2D menu_background;
  RenderTexture2D target;
  Font font;
  Sound menu_select_sound;
  const char *active_sign_text;
} Game;
bool init_game(Game *game);
void free_game(Game *game);
#endif
