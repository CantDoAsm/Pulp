#include "player.h"
#include <math.h>
#include <raylib.h>
static int player_jumps = 1;
void move_player(Player *p) {
  p->vel.x = 0;
  int gamepad_left = (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X) <= -0.5f ||
                      IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT))
                         ? 1
                         : 0;
  int gamepad_right = (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X) >= 0.5f ||
                       IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT))
                          ? 1
                          : 0;
  if (IsKeyDown(KEY_A) || gamepad_left) {
    p->direction = -1;
    p->vel.x += -p->spd.x;
  }
  if (IsKeyDown(KEY_D) || gamepad_right) {
    p->direction = 1;
    p->vel.x += p->spd.x;
  }
  if (IsKeyPressed(KEY_SPACE) ||
      IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) {
    if (p->jumps > 0) {
      p->vel.y = -p->spd.y;
      p->jumps--;
    }
  }
}
void apply_gravity(Player *p, float dt) { p->vel.y += 500 * dt; }
void apply_velocity_x(Player *p, float dt) { p->dest_rec.x += p->vel.x * dt; }
void apply_velocity_y(Player *p, float dt) { p->dest_rec.y += p->vel.y * dt; }
void draw_player(Player p) {
  Rectangle src_rec = p.src_rec;
  Texture2D active_texture = p.texture;
  bool jumping = fabsf(p.vel.y) > 0.01f;

  if (p.is_dashing) {
    active_texture = p.dash_texture;
  } else if (jumping) {
    active_texture = p.jump_texture;
  } else if (fabsf(p.vel.x) > 0.01f) {
    active_texture = p.walk_texture;
  }

  if (p.direction < 0) {
    src_rec.x += src_rec.width;
    src_rec.width = -src_rec.width;
  }
  DrawTexturePro(active_texture, src_rec, p.dest_rec, (Vector2){0, 0}, 0,
                 WHITE);
}
void apply_collision_x(Player *p, Rectangle rec) {
  if (CheckCollisionRecs(p->dest_rec, rec)) {
    if (p->vel.x > 0) {
      p->dest_rec.x = rec.x - p->dest_rec.width;
    } else if (p->vel.x < 0) {
      p->dest_rec.x = rec.x + rec.width;
    }
    p->vel.x = 0;
  }
}
void apply_collision_y(Player *p, Rectangle rec) {
  if (CheckCollisionRecs(p->dest_rec, rec)) {
    if (p->vel.y > 0) {
      p->dest_rec.y = rec.y - p->dest_rec.height;
      p->jumps = player_jumps;
    } else if (p->vel.y < 0) {
      p->dest_rec.y = rec.y + rec.height;
    }
    p->vel.y = 0;
  }
}
void draw_player_pro(Player *p, float dt) {
  const int frame_width = 16;
  const int frame_height = 16;
  bool jumping = fabsf(p->vel.y) > 0.01f;

  if (p->is_dashing) {
    p->frame_index = 0;
    p->animation_timer = 0.0f;
  } else if (jumping) {
    p->animation_timer = 0.0f;
    p->frame_index = (p->vel.y > 0.0f) ? 1 : 0;
  } else if (fabsf(p->vel.x) > 0.01f) {
    int walk_frames = 1;
    if (p->walk_texture.width > 0) {
      walk_frames = p->walk_texture.width / frame_width;
    }
    if (walk_frames <= 0) {
      walk_frames = 1;
    }
    p->animation_timer += dt;
    if (p->animation_timer >= p->animation_speed) {
      p->animation_timer = 0.0f;
      p->frame_index = (p->frame_index + 1) % walk_frames;
    }
  } else {
    p->frame_index = 0;
    p->animation_timer = 0.0f;
  }
  p->src_rec = (Rectangle){(float)(p->frame_index * frame_width), 0.0f,
                           (float)frame_width, (float)frame_height};
}

void apply_dash(Player *p) {
  bool can_dash = (p->cooldown <= 0);
  if (p->cooldown > 0)
    p->cooldown -= GetFrameTime();
  else if (p->cooldown < 0)
    p->cooldown = 0;

  bool dash_key = (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT) ||
                   IsKeyPressed(KEY_LEFT_SHIFT));

  if (dash_key && !p->is_dashing && can_dash) {
    p->is_dashing = true;
    p->dash_time = PLAYER_DASH_TIME;
    p->cooldown = PLAYER_DASH_COOLDOWN;
  }

  if (p->is_dashing) {
    p->vel.x = (float)p->direction * PLAYER_DASH_SPEED;
    p->vel.y = 0;
    p->dash_time -= GetFrameTime();
    if (p->dash_time <= 0.0f) {
      p->is_dashing = false;
      p->vel.x = 0.0f;
    }
  }
}
