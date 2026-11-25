#ifndef TILE_H
#define TILE_H
#include <raylib.h>
#include <stdio.h>
#include <stdbool.h>
#define SPR_SIZE 16
#define MAG_NUM "RAWMAP"
typedef enum { 
  LR_UNSEEN, // background element no interaction with anything, drawn after background
  LR_TILES, 
  LR_COINS, 
  LR_FLAG, 
  LR_HAZARDS,
  LR_PLANTS,
  LR_CHECKPT,
  LR_EMPTY = -1,
} layer_t;

/*
  Map format:
  magic number
  newline
  width height layer_count tiles_per_row
  newline
  RAWMAP 4+ layer type ids, in tile layer order
  newline
  the tilemap of each layer with an integer representing its src_rec
  newline and the other layer's tilemap if there is
  objects with their position, src_rec and variable(string or number)
  if present
*/
typedef struct {
  Rectangle dest;
  Rectangle src;
  layer_t layer;
} Tile;

typedef enum {
  MO_SIGN,
  MO_PLATFORM,
  MO_DECORATION,
  MO_FRUIT,
} mapobj_t;

typedef struct {
  int src;  // used to calcualte the source rectangle
  mapobj_t type;
  size_t layer;
  Rectangle src_rec;
  Rectangle dest;
  Texture2D texture;
  union {
    struct {
      char *message;
    } Sign;
    struct {
      bool collected;
    } Fruit;
    struct {
      Vector2 point_a;
      Vector2 point_b;
      float speed_a_to_b;
      float speed_b_to_a;
      Vector2 velocity;
      Rectangle frame_start;
      Vector2 frame_delta;
      bool blocked;
      bool reaches_endpoint;
      bool moving_a_to_b;
    } Platform;
  };

} MapObj;
typedef struct {
  size_t width;
  size_t height;
  size_t layer_count;
  size_t tiles_per_row;
  size_t object_count;
  Tile *tiles;
  layer_t *layer_types;
  MapObj *objects;
  int ver;
} Map;
Map *load_map_from_file(const char *path);
void free_map(Map *map);
void draw_all_tiles(Map *map, Texture2D texture);
void update_map_objects(Map *map, float dt);

#endif
