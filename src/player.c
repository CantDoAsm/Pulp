#include "player.h"
#include <raylib.h>

void move_player(Player *p) {
  p->vel.x = 0;
  if (IsKeyDown(KEY_A)) {
    p->direction = -1;
    p->vel.x += -p->spd.x;
  }
  if (IsKeyDown(KEY_D)) {
    p->direction = 1;
    p->vel.x += p->spd.x;
  }
  if (IsKeyPressed(KEY_SPACE)) {
    p->vel.y = -p->spd.y;
  }
}
void apply_gravity(Player *p, float dt) { p->vel.y += 500 * dt; }
void apply_velocity_x(Player *p, float dt) { p->dest_rec.x += p->vel.x * dt; }
void apply_velocity_y(Player *p, float dt) { p->dest_rec.y += p->vel.y * dt; }
void draw_player(Player p) {
  p.src_rec.width = p.src_rec.width * (float)p.direction;
  DrawTexturePro(p.texture, p.src_rec, p.dest_rec, (Vector2){0, 0}, 0, WHITE);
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
    } else if (p->vel.y < 0) {
      p->dest_rec.y = rec.y + rec.height;
    }
    p->vel.y = 0;
  }
}
/*

def apply_collision_y(p: Player, tile) -> None:
    if check_collision_recs(
        p.rect, Rectangle(tile.rect[0], tile.rect[1], tile.rect[2],
tile.rect[3])
    ):
        if p.vel[1] > 0:
            p.y = tile.rect[1] - p.h
        elif p.vel[1] < 0:
            p.y = tile.rect[1] + tile.rect[3]
        p.vel[1] = 0
 */
