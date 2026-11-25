#include "menu.h"
#include "player.h"
#include "res.h"
#include "save.h"
#include "state.h"

#include <raylib.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#define TITLE_SIZE 180
#define ITEM_SIZE 80
#define TARGET_RES_RECT                                              \
  (Rectangle) {                                                      \
    0, 0, INTERNAL_WIDTH, INTERNAL_HEIGHT                            \
  }
#define CUR_RES_RECT                                                 \
  (Rectangle) {                                                      \
    0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()          \
  }

static MenuItem *find_menu_item(Menu *m, menu_item_t type) {
  for (int i = 0; i < m->item_count; ++i) {
    if (m->items[i].type == type) {
      return &m->items[i];
    }
  }
  return NULL;
}

static void
set_toggle_text(MenuItem *item, const char *label, bool value) {
  snprintf(item->text,
           sizeof(item->text),
           "%s: %s",
           label,
           value ? "ON" : "OFF");
}

static void update_toggle_item(Menu *m,
                               menu_item_t type,
                               const char *label,
                               bool value) {
  MenuItem *item = find_menu_item(m, type);
  if (item) {
    set_toggle_text(item, label, value);
  }
}

static void
toggle_setting(Menu *m, menu_item_t type, Config *config) {
  switch (type) {
    case MI_SFX:
      config->sfx_on = !config->sfx_on;
      update_toggle_item(m, type, "SFX", config->sfx_on);
      break;
    case MI_MUSIC:
      config->music_on = !config->music_on;
      update_toggle_item(m, type, "MUSIC", config->music_on);
      break;
    case MI_DEATH_MENU:
      config->death_menu = !config->death_menu;
      update_toggle_item(m, type, "DEATH MENU", config->death_menu);
      break;
    case MI_HUD:
      config->hud_on = !config->hud_on;
      update_toggle_item(m, type, "HUD", config->hud_on);
      break;
    default:
      return;
  }
  save_settings(*config, SETTINGS_SAVE_PATH);
}

void refresh_settings_menu(Menu *m, const Config *config) {
  if (!m || !config) {
    return;
  }
  update_toggle_item(m, MI_SFX, "SFX", config->sfx_on);
  update_toggle_item(m, MI_MUSIC, "MUSIC", config->music_on);
  update_toggle_item(
    m, MI_DEATH_MENU, "DEATH MENU", config->death_menu);
  update_toggle_item(m, MI_HUD, "HUD", config->hud_on);
}

void restart_player(Player *p,
                    Vector2 starting_pos,
                    MenuItemArg *arg) {
  if (!p) {
    fprintf(stderr, "Player not provided to restart function!");
    exit(1);
  }
  p->dest_rec.x = starting_pos.x;
  p->dest_rec.y = starting_pos.y;
  p->is_dead = false;
  if (arg && arg->gs) {
    *arg->gs = GS_OVER_FADE_IN;
  } else if (arg && arg->state) {
    *arg->state = ST_GAMEPLAY;
  }
}
void update_menu(Menu *m,
                 MenuItemArg *arg,
                 Save *s,
                 Player *p,
                 Vector2 starting_pos,
                 Sound select_sound) {
  int gamepad_next =
    (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y) >= 0.5f ||

     IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN));
  int gamepad_enter =
    IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
  int gamepad_prev =
    (GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y) <= -0.5f
     || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_UP));
  if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN) || gamepad_next) {
    m->index = (m->index + 1) % m->item_count;
    if (arg && arg->config && arg->config->sfx_on) {
      PlaySound(select_sound);
    }
  }
  if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP) || gamepad_prev) {
    m->index = (m->index - 1 + m->item_count) % m->item_count;
    if (arg && arg->config && arg->config->sfx_on) {
      PlaySound(select_sound);
    }
  }

  if (IsKeyPressed(KEY_ENTER) || gamepad_enter) {
    if (arg && arg->config && arg->config->sfx_on) {
      PlaySound(select_sound);
    }
    switch (m->items[m->index].type) {
      case MI_START:
        if (arg && arg->state) {
          *arg->state = ST_GAMEPLAY;
        }
        break;
      case MI_EXIT:
        if (arg && arg->should_close) {
          *arg->should_close = true;
        }
        break;
      case MI_CONTINUE:
        if (arg && arg->is_paused) {
          *arg->is_paused = !*arg->is_paused;
        }
        break;
      case MI_SLOT_ONE:
        load_save_from_file(s, "saves/slot_one.sav");
        s->slot = 1;
        break;
      case MI_SLOT_TWO:
        load_save_from_file(s, "saves/slot_two.sav");
        s->slot = 2;
        break;
      case MI_SLOT_THREE:
        load_save_from_file(s, "saves/slot_three.sav");
        s->slot = 3;
        break;
      case MI_RESTART:
        restart_player(p, starting_pos, arg);
        break;
      case MI_SETTINGS:
        if (arg && arg->settings_open) {
          *arg->settings_open = true;
        }
        break;
      case MI_BACK:
        if (arg && arg->settings_open) {
          *arg->settings_open = false;
        }
        break;
      case MI_SFX:
      case MI_MUSIC:
      case MI_DEATH_MENU:
      case MI_HUD:
        if (arg && arg->config) {
          toggle_setting(m, m->items[m->index].type, arg->config);
        }
        break;
      default:
        puts("don't know what to do");
        break;
    }
  }
}
void draw_menu(Menu m,
               Font font,
               Texture2D background,
               const char *title) {
  Color color = BLACK;
  float title_font_size = TITLE_SIZE;
  ClearBackground(BLACK);
  DrawTexturePro(background,
                 TARGET_RES_RECT,
                 CUR_RES_RECT,
                 (Vector2){0, 0},
                 0,
                 WHITE);
  Vector2 title_width =
    MeasureTextEx(font, title, title_font_size, 1);
  DrawTextEx(
    font,
    title,
    (Vector2){((float)GetScreenWidth() / 2) - (title_width.x / 2),
              ((float)GetScreenHeight() / 6) - (title_width.y / 2)},
    title_font_size,
    1,
    WHITE);
  for (int i = 0; i < m.item_count; ++i) {
    if (m.index == i) {
      color = WHITE;
    } else {
      color = DARKGRAY;
    }
    Vector2 item_width =
      MeasureTextEx(font, m.items[i].text, (float)m.font_size, 1);
    float item_x =
      ((float)GetScreenWidth() / 2.0f) - (item_width.x / 2.0f);
    float item_y = ((float)GetScreenHeight() / 2.0f)
                   + ((float)i * (float)m.font_size);
    DrawTextEx(font,
               m.items[i].text,
               (Vector2){(float)item_x, (float)item_y},
               (float)m.font_size,
               1,
               color);
  }
}
