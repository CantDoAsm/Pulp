#ifndef PLAYER_H
#define PLAYER_H
#include "asset.h"
#include <stdbool.h>
#define PLAYER_DASH_TIME 0.15f
#define PLAYER_DASH_COOLDOWN 0.5f
#define PLAYER_DASH_SPEED 400.0f
#define INIT_PLAYER                                                            \
  (Player){.dest_rec = {20, 100, 16, 16},                                    \
           .src_rec = {0, 0, 16, 16},                                          \
           .vel = {0, 0},                                                      \
           .spd = {200, 200},                                                  \
           .direction = 1,                                                     \
           .jumps = 2,                                                         \
           .frame_index = 0,                                                   \
           .animation_timer = 0.0f,                                            \
           .animation_speed = 0.12f,                                           \
           .cooldown = 0.0f,                                                   \
           .dash_time = 0.0f,                                                  \
           .is_dashing = false,                                                 \
           .texture = LoadTexture(ASSET("sprites/player.png")),                \
           .walk_texture = LoadTexture(ASSET("sprites/player_walk.png")),      \
           .walk_up_texture = LoadTexture(ASSET("sprites/player_walk_up.png")),\
           .walk_down_texture = LoadTexture(ASSET("sprites/player_walk_down.png")),\
           .jump_texture = LoadTexture(ASSET("sprites/player_jump.png")),      \
           .dash_texture = LoadTexture(ASSET("sprites/player_dash.png"))};
#include <raylib.h>
typedef struct {
  Rectangle dest_rec;
  Rectangle src_rec;
  Vector2 vel;
  Vector2 spd;
  int direction;
  int jumps;
  int frame_index;
  float animation_timer;
  float animation_speed;
  float cooldown;
  float dash_time;
  bool is_dashing;
  Texture2D texture;
  Texture2D walk_texture;
  Texture2D walk_up_texture;
  Texture2D walk_down_texture;
  Texture2D jump_texture;
  Texture2D dash_texture;
} Player;

void move_player(Player *p);
void apply_gravity(Player *p, float dt);
void apply_velocity_x(Player *p, float dt);
void apply_velocity_y(Player *p, float dt);
void draw_player(Player p);
void apply_collision_x(Player *p, Rectangle rec);
void apply_collision_y(Player *p, Rectangle rec);
void draw_player_pro(Player *p, float dt);
void apply_dash(Player *p);
#endif
