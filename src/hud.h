#ifndef HUD_H
#define HUD_H
#include "menu.h"
#include "player.h"

#include <raylib.h>

void draw_coin_hud(const Player *player,
                   const Texture2D sprite_sheet,
                   const Font font);
void draw_dash_hud(const Player *player);
void draw_sign_text_box(const char *message,
                        const Player *player,
                        int padding,
                        int font_size,
                        Font font);
void draw_pause_overlay(const Menu *menu,
                        Font font,
                        bool is_paused,
                        const char *title);

#endif
