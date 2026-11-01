#include "tile.h"
#include <errno.h>
#include <math.h>
#include <raylib.h>
#include <stdint.h>  // SIZE_MAX
#include <stdlib.h>
#include <string.h>
#define TILE_EMPTY -1
#define MIN_VER 1
#define CUR_VER 4
/*
 * rawmap versions
 * RAWMAP 1 added tiles and tile layers with vesrion & metadata
 * RAWMAP 2 added object support with only signs
 * RAWMAP 3 added object support for other types, currently moving platforms
 * RAWMAP 4 added explicit tile layer types
 */
static bool
read_map_header(FILE *in_file, Map *map, const char *path) {
  char magic_number[16] = {0};

  if (fscanf(in_file, "%15s %d", magic_number, &map->ver) != 2) {
    fprintf(
      stderr, "error: failed to read map header from %s\n", path);
    return false;
  }
  if (map->ver < MIN_VER || map->ver > CUR_VER) {
    fprintf(stderr,
            "error: unsupported version %d (supported versions are "
            "%d-%d)\n",
            map->ver,
            MIN_VER,
            CUR_VER);
    return false;
  }
  if (strncmp(magic_number, MAG_NUM, 6) != 0) {
    fprintf(stderr, "error: invalid map file format: %s\n", path);
    return false;
  }
  if (fscanf(in_file,
             "%zu %zu %zu %zu",
             &map->width,
             &map->height,
             &map->layer_count,
             &map->tiles_per_row)
      != 4) {
    fprintf(
      stderr, "error: failed to read map metadata from %s\n", path);
    return false;
  }
  if (map->width == 0 || map->height == 0 || map->layer_count == 0
      || map->tiles_per_row == 0) {
    fprintf(stderr, "error: invalid map metadata in %s\n", path);
    return false;
  }
  if (map->ver >= 4) {
    if (map->layer_count > SIZE_MAX / sizeof(*map->layer_types)) {
      fprintf(stderr, "error: tile layer count overflow in %s\n", path);
      return false;
    }
    map->layer_types =
      malloc(map->layer_count * sizeof(*map->layer_types));
    if (!map->layer_types) {
      fprintf(stderr, "%s:%d: allocation failure\n", __FILE__, __LINE__);
      return false;
    }
    for (size_t i = 0; i < map->layer_count; ++i) {
      int layer_type;
      if (fscanf(in_file, "%d", &layer_type) != 1
          || layer_type < LR_UNSEEN || layer_type > LR_CHECKPT) {
        fprintf(stderr,
                "error: invalid tile layer type at index %zu in %s\n",
                i,
                path);
        return false;
      }
      map->layer_types[i] = (layer_t)layer_type;
    }
  }
  return true;
}

static bool
read_map_tiles(FILE *in_file, Map *map, const char *path) {
  if (map->width > SIZE_MAX / map->height) {
    fprintf(stderr, "error: map dimensions overflow in %s\n", path);
    return false;
  }
  size_t tile_count = map->width * map->height;
  if (tile_count > SIZE_MAX / map->layer_count) {
    fprintf(stderr, "error: map dimensions overflow in %s\n", path);
    return false;
  }
  tile_count *= map->layer_count;

  map->tiles = calloc(tile_count, sizeof(Tile));
  if (!map->tiles) {
    fprintf(
      stderr, "%s:%d: allocation failure\n", __FILE__, __LINE__);
    return false;
  }

  for (size_t layer = 0; layer < map->layer_count; ++layer) {
    for (size_t index = 0; index < map->width * map->height;
         ++index) {
      int current_tile;
      if (fscanf(in_file, "%d", &current_tile) != 1) {
        fprintf(stderr,
                "error: failed to read tile data at layer %zu index "
                "%zu in %s\n",
                layer,
                index,
                path);
        return false;
      }
      size_t tile_row = index / map->width;
      size_t tile_index = layer * map->width * map->height + index;
      if (current_tile == TILE_EMPTY) {
        map->tiles[tile_index].layer = LR_EMPTY;
        continue;
      }

      int tiles_per_row = (int)map->tiles_per_row;
      int source_row = current_tile / tiles_per_row;
      map->tiles[tile_index] = (Tile){
        .dest =
          (Rectangle){.x = (float)(index % map->width) * SPR_SIZE,
                      .y = (float)tile_row * SPR_SIZE,
                      .width = SPR_SIZE,
                      .height = SPR_SIZE},
        .src =
          (Rectangle){
            .x = (float)((current_tile % tiles_per_row) * SPR_SIZE),
            .y = (float)(source_row * SPR_SIZE),
            .width = SPR_SIZE,
            .height = SPR_SIZE},
        .layer = map->layer_types
                   ? map->layer_types[layer]
                   : (layer_t)(layer + LR_TILES)};
    }
  }
  return true;
}
static bool read_object_common(FILE *in_file, int version, int *type,
                               size_t *layer, int *src, float *x,
                               float *y, float *w, float *h) {
  if (version >= 3)
    return fscanf(in_file, " %d %zu %d %f %f %f %f",
                  type, layer, src, x, y, w, h) == 7;

  *layer = 0;
  return fscanf(in_file, " %d %d %f %f %f %f",
                type, src, x, y, w, h) == 6;
}

static void skip_line(FILE *in_file) {
  int c = fgetc(in_file);
  while (c != '\n' && c != EOF)
    c = fgetc(in_file);
}
static bool
read_map_objects(FILE *in_file, Map *map, const char *path) {
  if (fscanf(in_file, "%zu", &map->object_count) != 1) {
    fprintf(stderr, "error: failed to read object count in %s\n", path);
    return false;
  }
  map->objects = calloc(map->object_count, sizeof(MapObj));
  if (!map->objects && map->object_count > 0) {
    fprintf(stderr, "%s:%d allocation failure\n", __FILE__, __LINE__);
    return false;
  }

  bool legacy_sign_records = false;
  if (map->ver >= 2 && map->object_count > 0) {
    fpos_t object_start;
    char object_line[256];
    int type, src;
    size_t layer;
    float x, y, w, h;

    if (fgetpos(in_file, &object_start) != 0) {
      fprintf(stderr, "error: failed to locate objects in %s\n", path);
      return false;
    }
    skip_line(in_file);
    if (!fgets(object_line, sizeof(object_line), in_file)) {
      fprintf(stderr, "error: failed to read object header in %s\n", path);
      return false;
    }
    if (map->ver >= 3) {
      legacy_sign_records =
        sscanf(object_line,
               "%d %zu %d %f %f %f %f",
               &type,
               &layer,
               &src,
               &x,
               &y,
               &w,
               &h)
        != 7;
    } else {
      legacy_sign_records =
        sscanf(object_line, "%d", &type) != 1
        || (type != MO_SIGN && type != MO_PLATFORM);
    }
    if (fsetpos(in_file, &object_start) != 0) {
      fprintf(stderr, "error: failed to restore object position in %s\n", path);
      return false;
    }
    if (legacy_sign_records)
      skip_line(in_file);
  }

  for (size_t i = 0; i < map->object_count; ++i) {
    int type, src;
    size_t layer;
    float x, y, w, h;
    size_t legacy_msg_len = 0;

    if (legacy_sign_records) {
      char object_line[256];
      if (!fgets(object_line, sizeof(object_line), in_file)) {
        fprintf(stderr,
                "error: failed to read object %zu header in %s\n",
                i,
                path);
        return false;
      }
      if (sscanf(object_line,
                 "%d %f %f %f %f %zu",
                 &src,
                 &x,
                 &y,
                 &w,
                 &h,
                 &legacy_msg_len)
          != 6) {
        fprintf(stderr,
                "error: failed to read legacy sign %zu in %s\n",
                i,
                path);
        return false;
      }
      type = MO_SIGN;
      layer = 0;
    } else if (!read_object_common(in_file,
                                   map->ver,
                                   &type,
                                   &layer,
                                   &src,
                                   &x,
                                   &y,
                                   &w,
                                   &h)) {
      fprintf(stderr,
              "error: failed to read object %zu header in %s: %s\n",
              i,
              path,
              strerror(errno));
      return false;
    }

    Rectangle src_rec = {0};
    if (src >= 0) {
      int src_row = src / (int)map->tiles_per_row;
      src_rec = (Rectangle){
        .x = (float)(src % (int)map->tiles_per_row) * SPR_SIZE,
        .y = (float)src_row * SPR_SIZE,
        .width = SPR_SIZE,
        .height = SPR_SIZE};
    }
    Rectangle dest = {.x = x, .y = y, .width = w, .height = h};

    switch (type) {
      case MO_SIGN: {
        size_t msg_len = legacy_msg_len;
        if (!legacy_sign_records) {
          if (fscanf(in_file, " %zu", &msg_len) != 1) {
            fprintf(stderr,
                    "error: failed to read sign %zu length in %s\n",
                    i,
                    path);
            return false;
          }
          skip_line(in_file);
        }

        char *message = NULL;
        if (msg_len > 0) {
          message = malloc(msg_len + 1);
          if (!message) {
            fprintf(stderr, "%s:%d allocation failure\n", __FILE__, __LINE__);
            return false;
          }
          if (fread(message, 1, msg_len, in_file) != msg_len) {
            fprintf(stderr, "error: failed to read object %zu message in %s\n", i, path);
            free(message);
            return false;
          }
          message[msg_len] = '\0';
        }
        skip_line(in_file);

        map->objects[i] = (MapObj){.type = MO_SIGN,
                                   .src = src,
                                   .layer = layer,
                                   .src_rec = src_rec,
                                   .dest = dest,
                                   .Sign.message = message};
        break;
      }
      case MO_PLATFORM: {
        Vector2 point_a, point_b;
        float speed_a_b, speed_b_a;
        int moving_a_b;  // read as int, then convert

        if (fscanf(in_file, " (%f, %f) (%f, %f) %f %f %d",
                   &point_a.x, &point_a.y, &point_b.x, &point_b.y,
                   &speed_a_b, &speed_b_a, &moving_a_b) != 7) {
          fprintf(stderr, "error: failed to read platform %zu in %s\n", i, path);
          return false;
        }
        map->objects[i] = (MapObj){.type = MO_PLATFORM,
                                   .src = src,
                                   .layer = layer,
                                   .src_rec = src_rec,
                                   .dest = dest,
                                   .Platform.point_a = point_a,
                                   .Platform.point_b = point_b,
                                   .Platform.speed_a_to_b = speed_a_b,
                                   .Platform.speed_b_to_a = speed_b_a,
                                   .Platform.moving_a_to_b = moving_a_b != 0};
        break;
      }
      default:
        fprintf(stderr, "error: unknown object type %d (object %zu) in %s\n", type, i, path);
        return false;
    }
  }
  return true;
}

Map *load_map_from_file(const char *path) {
  Map *map = calloc(1, sizeof(Map));
  FILE *in_file = NULL;

  if (!map) {
    fprintf(stderr, "%s:%d: calloc failed\n", __FILE__, __LINE__);
    return NULL;
  }
  if (!path) {
    fprintf(stderr, "load_map_from_file: path is NULL\n");
    free(map);
    return NULL;
  }

  in_file = fopen(path, "r");
  if (!in_file) {
    perror(path);
    free(map);
    return NULL;
  }
  if (!read_map_header(in_file, map, path)
      || !read_map_tiles(in_file, map, path)
      || (map->ver >= 2 && !read_map_objects(in_file, map, path))) {
    fclose(in_file);
    free_map(map);
    return NULL;
  }
  fclose(in_file);
  return map;
}
void free_map(Map *map) {
  if (!map)
    return;
for (size_t i = 0; i < map->object_count; ++i) {
  if (map->objects[i].type == MO_SIGN)
    free(map->objects[i].Sign.message);
}
  free(map->objects);
  free(map->layer_types);
  free(map->tiles);
  free(map);
}
void draw_all_tiles(Map *map, Texture2D texture) {
  for (size_t i = 0;
       i < (map->width * map->height) * map->layer_count;
       ++i) {
    Tile current_tile = map->tiles[i];
    if (current_tile.layer != LR_EMPTY
        && current_tile.layer != LR_PLANTS)
      DrawTexturePro(texture,
                     current_tile.src,
                     current_tile.dest,
                     (Vector2){0, 0},
                     0,
                     WHITE);
  }
  for (size_t i = 0; i < map->object_count; ++i) {
    MapObj current_obj = map->objects[i];
    if (map->objects[i].dest.width > 0) {
      DrawTexturePro(texture,
                     current_obj.src_rec,
                     current_obj.dest,
                     (Vector2){0, 0},
                     0,
                     WHITE);
    }
  }
}

static bool
platform_hits_solid(const Map *map, Rectangle candidate) {
  size_t tiles_per_layer = map->width * map->height;
  for (size_t i = 0; i < tiles_per_layer * map->layer_count; ++i) {
    const Tile *tile = &map->tiles[i];
    if (tile->layer == LR_TILES
        && CheckCollisionRecs(candidate, tile->dest))
      return true;
  }
  return false;
}

void update_map_objects(Map *map, float dt) {
  if (!map || dt <= 0.0f)
    return;

  float max_travel = 0.0f;
  for (size_t i = 0; i < map->object_count; ++i) {
    MapObj *object = &map->objects[i];
    if (object->type != MO_PLATFORM)
      continue;

    object->Platform.frame_start = object->dest;
    object->Platform.frame_delta = (Vector2){0};
    object->Platform.blocked = false;
    object->Platform.reaches_endpoint = false;
    Vector2 target = object->Platform.moving_a_to_b
                       ? object->Platform.point_b
                       : object->Platform.point_a;
    float speed = object->Platform.moving_a_to_b
                    ? object->Platform.speed_a_to_b
                    : object->Platform.speed_b_to_a;
    if (!(speed > 0.0f) || !isfinite(speed)) {
      object->Platform.velocity = (Vector2){0};
      continue;
    }

    float dx = target.x - object->dest.x;
    float dy = target.y - object->dest.y;
    float distance = sqrtf(dx * dx + dy * dy);
    if (distance <= 0.001f) {
      object->dest.x = target.x;
      object->dest.y = target.y;
      object->Platform.moving_a_to_b =
        !object->Platform.moving_a_to_b;
      object->Platform.velocity = (Vector2){0};
      continue;
    }

    float travel = fminf(distance, speed * dt);
    object->Platform.frame_delta =
      (Vector2){dx / distance * travel, dy / distance * travel};
    object->Platform.reaches_endpoint = travel >= distance;
    max_travel = fmaxf(max_travel, travel);
  }

  int steps = (int)ceilf(max_travel / 4.0f);
  for (int step = 1; step <= steps; ++step) {
    float fraction = (float)step / (float)steps;
    for (size_t i = 0; i < map->object_count; ++i) {
      MapObj *object = &map->objects[i];
      if (object->type != MO_PLATFORM || object->Platform.blocked)
        continue;
      Rectangle candidate = object->Platform.frame_start;
      candidate.x += object->Platform.frame_delta.x * fraction;
      candidate.y += object->Platform.frame_delta.y * fraction;
      if (platform_hits_solid(map, candidate)) {
        object->Platform.blocked = true;
        object->Platform.moving_a_to_b =
          !object->Platform.moving_a_to_b;
      }
    }

    for (size_t i = 0; i < map->object_count; ++i) {
      MapObj *first = &map->objects[i];
      if (first->type != MO_PLATFORM)
        continue;
      Rectangle first_candidate = first->dest;
      if (!first->Platform.blocked) {
        first_candidate = first->Platform.frame_start;
        first_candidate.x += first->Platform.frame_delta.x * fraction;
        first_candidate.y += first->Platform.frame_delta.y * fraction;
      }

      for (size_t j = i + 1; j < map->object_count; ++j) {
        MapObj *second = &map->objects[j];
        if (second->type != MO_PLATFORM)
          continue;
        Rectangle second_candidate = second->dest;
        if (!second->Platform.blocked) {
          second_candidate = second->Platform.frame_start;
          second_candidate.x += second->Platform.frame_delta.x * fraction;
          second_candidate.y += second->Platform.frame_delta.y * fraction;
        }
        if (!CheckCollisionRecs(first_candidate, second_candidate))
          continue;

        if (!first->Platform.blocked
            && (first->Platform.frame_delta.x != 0.0f
                || first->Platform.frame_delta.y != 0.0f)) {
          first->Platform.blocked = true;
          first->Platform.moving_a_to_b =
            !first->Platform.moving_a_to_b;
        }
        if (!second->Platform.blocked
            && (second->Platform.frame_delta.x != 0.0f
                || second->Platform.frame_delta.y != 0.0f)) {
          second->Platform.blocked = true;
          second->Platform.moving_a_to_b =
            !second->Platform.moving_a_to_b;
        }
      }
    }

    for (size_t i = 0; i < map->object_count; ++i) {
      MapObj *object = &map->objects[i];
      if (object->type != MO_PLATFORM || object->Platform.blocked)
        continue;
      object->dest = object->Platform.frame_start;
      object->dest.x += object->Platform.frame_delta.x * fraction;
      object->dest.y += object->Platform.frame_delta.y * fraction;
    }
  }

  for (size_t i = 0; i < map->object_count; ++i) {
    MapObj *object = &map->objects[i];
    if (object->type != MO_PLATFORM)
      continue;
    if (!object->Platform.blocked
        && object->Platform.reaches_endpoint) {
      object->dest = object->Platform.moving_a_to_b
                       ? (Rectangle){object->Platform.point_b.x,
                                     object->Platform.point_b.y,
                                     object->dest.width,
                                     object->dest.height}
                       : (Rectangle){object->Platform.point_a.x,
                                     object->Platform.point_a.y,
                                     object->dest.width,
                                     object->dest.height};
      object->Platform.moving_a_to_b =
        !object->Platform.moving_a_to_b;
    }
    object->Platform.velocity =
      (Vector2){(object->dest.x - object->Platform.frame_start.x) / dt,
                (object->dest.y - object->Platform.frame_start.y) / dt};
  }
}
