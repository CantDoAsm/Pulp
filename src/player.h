#ifndef PLAYER_H
#define PLAYER_H
#include "asset.h"

#include <math.h>
#include <raylib.h>
#include <stdbool.h>
#define GRAVITY 2000.0f
#define PLAYER_DASH_TIME 0.25f
#define PLAYER_DASH_COOLDOWN 0.5f
#define PLAYER_DASH_SPEED 250.0f
#define PLAYER_HITBOX_OFFSET_X 3.0f
#define PLAYER_HITBOX_OFFSET_Y 1.0f
#define PLAYER_HITBOX_WIDTH 9.0f
#define PLAYER_HITBOX_HEIGHT 15.0f
#define PLAYER_SPEED_X 150
#define PLAYER_SPEED_Y 438.17f // pixels per second,
//top height (v = sqrt(2(gravity . height))) == ~47
#define INIT_PLAYER                                                  \
  (Player) {                                                         \
    .dest_rec = {20, 20, 16, 16}, .src_rec = {0, 0, 16, 16},         \
    .vel = {0, 0}, .spd = {PLAYER_SPEED_X, PLAYER_SPEED_Y},          \
    .direction = 1,                                                  \
    .jumps = 1, .double_jump_unlocked = false,                       \
    .frame_index = 0, .can_wall_jump = 1,                            \
    .animation_timer = 0.0f, .animation_speed = 0.12f,               \
    .cooldown = 0.0f, .dash_time = 0.0f, .is_dashing = false,        \
    .is_down = false,                                                \
    .coins = 0, .coyote_time = 0.1f, .jump_buffer_time = 0.1f,       \
    .low_jump_mult = 0.5f, .jump_buffer_timer = 0.1f,                \
    .ground_accel = 900.0f, .left_col = 0, .right_col = 0,           \
    .ground_decel = 1200.0f, .air_accel = 600.0f,                    \
    .air_decel = 300.0f, .on_ground = 0, .coyote_timer = 0.0f,       \
    .sfx_on = true,                                                  \
    .texture = LoadTexture(ASSET("sprites/player.png")),             \
    .walk_texture = LoadTexture(ASSET("sprites/player_walk.png")),   \
    .jump_texture = LoadTexture(ASSET("sprites/player_jump.png")),   \
    .dash_texture = LoadTexture(ASSET("sprites/player_dash.png")),   \
    .dead_texture = LoadTexture(ASSET("sprites/player_dead.png")),   \
    .down_texture = LoadTexture(ASSET("sprites/player_down.png")),   \
    .jump_sound = LoadSound(ASSET("audio/jump.wav")),                \
    .coin_sound = LoadSound(ASSET("audio/coin.wav")),                \
    .dash_sound = LoadSound(ASSET("audio/dash.wav")),                \
    .died_sound = LoadSound(ASSET("audio/died.wav")),                \
  }
#include <raylib.h>

typedef struct {
  Rectangle dest_rec;
  Rectangle src_rec;
  Vector2 vel;
  Vector2 spd;
  int direction;
  int jumps;
  int can_wall_jump;
  int left_col;
  int right_col;
  int frame_index;
  int coins;
  int on_ground;
  bool double_jump_unlocked;
  float ground_accel;
  float ground_decel;
  float air_accel;
  float air_decel;
  float animation_timer;
  float animation_speed;
  float cooldown;
  float dash_time;
  float coyote_time;
  float coyote_timer;
  float jump_buffer_timer;
  float jump_buffer_time;
  float low_jump_mult;
  bool is_dashing;
  bool is_dead;
  bool is_down;
  bool show_hitbox;
  // plays the sound effects of the player
  bool sfx_on;
  Texture2D texture;
  Texture2D walk_texture;
  Texture2D jump_texture;
  Texture2D dash_texture;
  Texture2D dead_texture;
  Texture2D down_texture;
  Sound jump_sound;
  Sound coin_sound;
  Sound dash_sound;
  Sound died_sound;
} Player;

void move_player(Player *p, float dt);
void apply_gravity(Player *p, float dt);
void apply_velocity_x(Player *p, float dt);
void apply_velocity_y(Player *p, float dt);
Rectangle player_hitbox(const Player *p);
void toggle_player_hitbox_debug(Player *p);
void draw_player(Player p);
void apply_collision_x(Player *p, Rectangle rec);
void apply_collision_y(Player *p, Rectangle rec);
void update_player_animation(Player *p, float dt);
void apply_dash(Player *p, float dt);
#endif
