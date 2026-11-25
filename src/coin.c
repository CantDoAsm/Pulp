#include "coin.h"

#include <raylib.h>
void apply_coin_player_collision(Player *p, Tile *c) {
  if (CheckCollisionRecs(player_hitbox(p), c->dest)) {
    ++p->coins;
    if (p->sfx_on) {
      float pitch = 1.0f + (float)GetRandomValue(-4, 4) / 100.0f;
      SetSoundPitch(p->coin_sound, pitch);
      PlaySound(p->coin_sound);
    }
    c->layer = -1;
  }
}
