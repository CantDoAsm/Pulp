#include "coin.h"

#include <raylib.h>
void apply_coin_player_collision(Player *p, Tile *c) {
  if (CheckCollisionRecs(player_hitbox(p), c->dest)) {
    ++p->coins;
    if (p->sfx_on) {
      PlaySound(p->coin_sound);
    }
    c->layer = -1;
  }
}
