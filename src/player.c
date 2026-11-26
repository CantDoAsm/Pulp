#include "player.h"

#include <math.h>
#include <raylib.h>

static int get_max_jumps(const Player *p) {
  return p->double_jump_unlocked ? 2 : 1;
}

void update_player_timers(Player *p, float dt) {
  if (p->on_ground) {
    p->coyote_timer = 0.0f;
  } else {
    p->coyote_timer += dt;
  }

  int jump_pressed =
    IsKeyPressed(KEY_SPACE)
    || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);

  if (jump_pressed) {
    p->jump_buffer_timer = 0.0f;
  } else {
    p->jump_buffer_timer += dt;
  }
}

void move_player(Player *p, float dt) {
  if (p->is_down)
    return;

  int gamepad_left =
    (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X) <= -0.5f
     || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT));
  int gamepad_right =
    (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X) >= 0.5f
     || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT));
  int left = IsKeyDown(KEY_A) || gamepad_left;
  int right = IsKeyDown(KEY_D) || gamepad_right;

  float accel = p->on_ground ? p->ground_accel : p->air_accel;
  float decel = p->on_ground ? p->ground_decel : p->air_decel;

  if (left) {
    p->direction = -1;
    p->vel.x -= accel * dt;
    if (p->vel.x < -p->spd.x)
      p->vel.x = -p->spd.x;
  } else if (right) {
    p->direction = 1;
    p->vel.x += accel * dt;
    if (p->vel.x > p->spd.x)
      p->vel.x = p->spd.x;
  } else {
    if (p->vel.x > 0)
      p->vel.x = fmaxf(0, p->vel.x - decel * dt);
    else if (p->vel.x < 0)
      p->vel.x = fminf(0, p->vel.x + decel * dt);
  }

  update_player_timers(p, dt);

  int can_jump = p->on_ground || (p->coyote_timer < p->coyote_time);
  int can_double_jump =
    p->double_jump_unlocked && p->jumps < get_max_jumps(p);
  int wants_jump = p->jump_buffer_timer < p->jump_buffer_time;

  if (wants_jump && p->jumps > 0
      && (can_jump || can_double_jump)) {
    p->vel.y = -p->spd.y;
    p->jumps--;
    p->coyote_timer = p->coyote_time;
    p->jump_buffer_timer = p->jump_buffer_time;

    if (p->sfx_on) {
      PlaySound(p->jump_sound);
    }
  } else if (wants_jump && p->can_wall_jump && p->jumps <= 0
             && !p->on_ground) {
    if (p->left_col) {
      p->vel.x = p->spd.x;
      p->vel.y = -p->spd.y;
      p->can_wall_jump = false;
      p->jump_buffer_timer = p->jump_buffer_time;
      if (p->sfx_on) {
        PlaySound(p->jump_sound);
      }
    } else if (p->right_col) {
      p->vel.x = -p->spd.x;
      p->vel.y = -p->spd.y;
      p->can_wall_jump = false;
      p->jump_buffer_timer = p->jump_buffer_time;
      if (p->sfx_on) {
        PlaySound(p->jump_sound);
      }
    }
  }

  int jump_released =
    IsKeyReleased(KEY_SPACE)
    || IsGamepadButtonReleased(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
  if (jump_released && p->vel.y < 0) {
    p->vel.y *= p->low_jump_mult;
  }
}
void apply_gravity(Player *p, float dt) {
  p->vel.y += GRAVITY * dt;
}
void apply_velocity_x(Player *p, float dt) {
  p->dest_rec.x += p->vel.x * dt;
}
void apply_velocity_y(Player *p, float dt) {
  p->dest_rec.y += p->vel.y * dt;
}

Rectangle player_hitbox(const Player *p) {
  return (Rectangle){.x = p->dest_rec.x + PLAYER_HITBOX_OFFSET_X,
                     .y = p->dest_rec.y + PLAYER_HITBOX_OFFSET_Y,
                     .width = PLAYER_HITBOX_WIDTH,
                     .height = PLAYER_HITBOX_HEIGHT};
}

void toggle_player_hitbox_debug(Player *p) {
  p->show_hitbox = !p->show_hitbox;
}

static void draw_player_hitbox(const Player *p) {
  if (p->show_hitbox)
    DrawRectangleRec(player_hitbox(p), (Color){0, 255, 0, 96});
}

void draw_player(Player p) {
  Rectangle src_rec = p.src_rec;
  Texture2D active_texture = p.texture;
  bool jumping = fabsf(p.vel.y) > 0.01f;
  if (p.is_dead) {
    // the dead sprite only has a single frame
    active_texture = p.dead_texture;
    src_rec = (Rectangle){0.0f, 0.0f, 16.0f, 16.0f};
  } else if (p.is_down) {
    active_texture = p.down_texture;
    src_rec = (Rectangle){0.0f, 0.0f, 16.0f, 16.0f};
  } else if (p.is_dashing) {
    active_texture = p.dash_texture;
  } else if (jumping) {
    active_texture = p.jump_texture;
  } else if (fabsf(p.vel.x) > 0.01f) {
    active_texture = p.walk_texture;
  }

  if (p.direction < 0) {
    src_rec.width = -fabsf(src_rec.width);
  } else {
    src_rec.width = fabsf(src_rec.width);
  }

  Rectangle draw_rec = p.dest_rec;

  DrawTexturePro(
    active_texture, src_rec, draw_rec, (Vector2){0, 0}, 0, WHITE);
  draw_player_hitbox(&p);
}
void apply_collision_x(Player *p, Rectangle rec) {
  Rectangle hitbox = player_hitbox(p);
  if (CheckCollisionRecs(hitbox, rec)) {
    if (p->vel.x > 0) {
      p->dest_rec.x =
        rec.x - PLAYER_HITBOX_OFFSET_X - PLAYER_HITBOX_WIDTH;
      p->right_col = 1;
    } else if (p->vel.x < 0) {
      p->dest_rec.x = rec.x + rec.width - PLAYER_HITBOX_OFFSET_X;
      p->left_col = 1;
    }
    p->vel.x = 0;
  }
}

void apply_collision_y(Player *p, Rectangle rec) {
  Rectangle hitbox = player_hitbox(p);
  if (CheckCollisionRecs(hitbox, rec)) {
    if (p->vel.y > 0) {
      p->dest_rec.y =
        rec.y - PLAYER_HITBOX_OFFSET_Y - PLAYER_HITBOX_HEIGHT;
      p->jumps = get_max_jumps(p);
      p->on_ground = 1;  // landed on top of something
      p->can_wall_jump = 1;
    } else if (p->vel.y < 0) {
      p->dest_rec.y = rec.y + rec.height - PLAYER_HITBOX_OFFSET_Y;
    }
    p->vel.y = 0;
  }
}
void update_player_animation(Player *p, float dt) {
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
  p->src_rec = (Rectangle){(float)(p->frame_index * frame_width),
                           0.0f,
                           (float)frame_width,
                           (float)frame_height};
}

void apply_dash(Player *p, float dt) {
  bool can_dash = (p->cooldown <= 0);
  if (p->cooldown > 0)
    p->cooldown -= dt;
  else if (p->cooldown < 0)
    p->cooldown = 0;

  bool dash_key =
    (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT)
     || IsKeyPressed(KEY_LEFT_SHIFT));

  if (dash_key && !p->is_dashing && can_dash) {
    p->is_dashing = true;
    p->dash_time = PLAYER_DASH_TIME;
    p->cooldown = PLAYER_DASH_COOLDOWN;
    if (p->sfx_on) {
      PlaySound(p->dash_sound);
    }
  }

  if (p->is_dashing) {
    p->vel.x = (float)p->direction * PLAYER_DASH_SPEED;
    p->vel.y = 0;
    p->dash_time -= dt;
    if (p->dash_time <= 0.0f) {
      p->is_dashing = false;
      p->vel.x = 0.0f;
    }
  }
}
