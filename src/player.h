#ifndef PLAYER_H
#define PLAYER_H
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
