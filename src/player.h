#ifndef PLAYER_H
#define PLAYER_H
#include "asset.h"
#define INIT_PLAYER                                                            \
  (Player){.dest_rec = {100, -100, 16, 16},                                    \
           .src_rec = {0, 0, 16, 16},                                          \
           .vel = {0, 0},                                                      \
           .spd = {200, 200},                                                  \
           .direction = 1,                                                     \
           .texture = LoadTexture(ASSET("sprites/player.png"))};
#include <raylib.h>
typedef struct {
  Rectangle dest_rec;
  Rectangle src_rec;
  Vector2 vel;
  Vector2 spd;
  int direction;
  Texture2D texture;
} Player;

void move_player(Player *p);
void apply_gravity(Player *p, float dt);
void apply_velocity_x(Player *p, float dt);
void apply_velocity_y(Player *p, float dt);
void draw_player(Player p);
void apply_collision_x(Player *p, Rectangle rec);
void apply_collision_y(Player *p, Rectangle rec);
#endif
