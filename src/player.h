#ifndef PLAYER_H
#define PLAYER_H
#include "asset.h"
#include <stdbool.h>
#define INIT_PLAYER                                                            \
  (Player){.dest_rec = {100, -100, 16, 16},                                    \
           .src_rec = {0, 0, 16, 16},                                          \
           .vel = {0, 0},                                                      \
           .spd = {200, 200},                                                  \
           .direction = 1,                                                     \
           .jumps = 2,                                                         \
           .frame_index = 0,                                                   \
           .animation_timer = 0.0f,                                            \
           .animation_speed = 0.12f,                                           \
           .texture = LoadTexture(ASSET("sprites/player.png")),                \
           .walk_texture = LoadTexture(ASSET("sprites/player_walk.png")),      \
           .jump_texture = LoadTexture(ASSET("sprites/player_jump.png"))};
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
  Texture2D texture;
  Texture2D walk_texture;
  Texture2D jump_texture;
} Player;

void move_player(Player *p);
void apply_gravity(Player *p, float dt);
void apply_velocity_x(Player *p, float dt);
void apply_velocity_y(Player *p, float dt);
void draw_player(Player p);
void apply_collision_x(Player *p, Rectangle rec);
void apply_collision_y(Player *p, Rectangle rec);
void draw_player_pro(Player *p, float dt);
#endif
