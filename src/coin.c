#include "coin.h"
#include <raylib.h>
void apply_coin_player_collision(Player *p, Tile *c) {
  if (CheckCollisionRecs(p->dest_rec, c->dest)) {
    ++p->coins;
    c->layer = -1;
  }
}
