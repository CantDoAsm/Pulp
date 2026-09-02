#ifndef TILE_H
#define TILE_H
#include <raylib.h>
#include <stdio.h>
#define SPR_SIZE 16
#define MAG_NUM "RAWMAP"
// clang-format off
typedef enum { 
  LR_TILES, 
  LR_COINS, 
  LR_FLAG, 
  LR_HAZARDS, 
  LR_SIGNS,
  LR_EMPTY = -1,
} layer_t;
// clang-format on

/*
  Map format:
  magic number
  newline
  width height layer_count tiles_per_row
  newline
  the tilemap of each layer with an integer representing its src_rec
  newline and the other layer's tilemap if there is
  objects with their position, src_rec and variable(string or number)
*/
typedef struct {
  Rectangle dest;
  Rectangle src;
  layer_t layer;
} Tile;
typedef struct {
  int src; // used to calcualte the source rectangle
  Rectangle dest;
  char *message;
} MapObj;
typedef struct {
  size_t width;
  size_t height;
  size_t layer_count;
  size_t tiles_per_row;
  size_t object_count;
  Tile *tiles;
  MapObj *objects;
  int ver;
} Map;
Map *load_map_from_file(const char *path);
void free_map(Map *map);
void draw_all_tiles(Map *map, Texture2D texture);
size_t count_layer_instances(layer_t layer, Map *m);
/*get what index is an instance in its layer from its index in the tilemap*/
size_t get_instance_index(layer_t layer, Map *m, size_t instance_index);
#endif
