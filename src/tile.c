#include "tile.h"

#include "asset.h"
#include "asset.h"
#include <errno.h>
#include <math.h>
#include <raylib.h>
#include <stdint.h>  // SIZE_MAX
#include <stdlib.h>
#include <string.h>
#define TILE_EMPTY -1
#define MIN_VER 1
#define CUR_VER 5
/*
 * rawmap versions
 * RAWMAP 1 added tiles and tile layers with vesrion & metadata
 * RAWMAP 2 added object support with only signs
 * RAWMAP 3 added object support for other types, currently moving
 * platforms RAWMAP 4 added explicit tile layer types
 * RAWMAP 5 added external decoration images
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
      fprintf(
        stderr, "error: tile layer count overflow in %s\n", path);
      return false;
    }
    map->layer_types =
      malloc(map->layer_count * sizeof(*map->layer_types));
    if (!map->layer_types) {
      fprintf(
        stderr, "%s:%d: allocation failure\n", __FILE__, __LINE__);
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
        .src = (Rectangle){.x = (float)((current_tile % tiles_per_row)
                                        * SPR_SIZE),
                           .y = (float)(source_row * SPR_SIZE),
                           .width = SPR_SIZE,
                           .height = SPR_SIZE},
        .layer = map->layer_types ? map->layer_types[layer]
                                  : (layer_t)(layer + LR_TILES)};
    }
  }
  return true;
}
static bool read_object_common(FILE *in_file,
                               int version,
                               int *type,
                               size_t *layer,
                               int *src,
                               float *x,
                               float *y,
                               float *w,
                               float *h) {
  if (version >= 3)
    return fscanf(in_file,
                  " %d %zu %d %f %f %f %f",
                  type,
                  layer,
                  src,
                  x,
                  y,
                  w,
                  h)
           == 7;

  *layer = 0;
  return fscanf(in_file, " %d %d %f %f %f %f", type, src, x, y, w, h)
         == 6;
}

static void skip_line(FILE *in_file) {
  int c = fgetc(in_file);
  while (c != '\n' && c != EOF)
    c = fgetc(in_file);
}
static bool
read_map_objects(FILE *in_file, Map *map, const char *path) {
  if (fscanf(in_file, "%zu", &map->object_count) != 1) {
    fprintf(
      stderr, "error: failed to read object count in %s\n", path);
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
      fprintf(
        stderr, "error: failed to locate objects in %s\n", path);
      return false;
    }
    skip_line(in_file);
    if (!fgets(object_line, sizeof(object_line), in_file)) {
      fprintf(
        stderr, "error: failed to read object header in %s\n", path);
      return false;
    }
    if (map->ver >= 3) {
      legacy_sign_records = sscanf(object_line,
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
      fprintf(stderr,
              "error: failed to restore object position in %s\n",
              path);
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
            fprintf(stderr,
                    "%s:%d allocation failure\n",
                    __FILE__,
                    __LINE__);
            return false;
          }
          if (fread(message, 1, msg_len, in_file) != msg_len) {
            fprintf(
              stderr,
              "error: failed to read object %zu message in %s\n",
              i,
              path);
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

        if (fscanf(in_file,
                   " (%f, %f) (%f, %f) %f %f %d",
                   &point_a.x,
                   &point_a.y,
                   &point_b.x,
                   &point_b.y,
                   &speed_a_b,
                   &speed_b_a,
                   &moving_a_b)
            != 7) {
          fprintf(stderr,
                  "error: failed to read platform %zu in %s\n",
                  i,
                  path);
          return false;
        }
        map->objects[i] =
          (MapObj){.type = MO_PLATFORM,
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
      case MO_DECORATION: {
        size_t image_path_len;
        if (fscanf(in_file, " %zu", &image_path_len) != 1
            || image_path_len == 0
            || image_path_len > SIZE_MAX - sizeof(ROOT_DIR)) {
          fprintf(stderr,
                  "error: failed to read decoration %zu image path in %s\n",
                  i,
                  path);
          return false;
        }
        skip_line(in_file);
        char *image_path = malloc(image_path_len + 1);
        if (!image_path) {
          fprintf(stderr, "%s:%d allocation failure\n", __FILE__, __LINE__);
          return false;
        }
        if (fread(image_path, 1, image_path_len, in_file)
            != image_path_len) {
          fprintf(stderr,
                  "error: failed to read decoration %zu image path in %s\n",
                  i,
                  path);
          free(image_path);
          return false;
        }
        image_path[image_path_len] = '\0';
        skip_line(in_file);

        size_t asset_path_len = sizeof(ROOT_DIR) - 1 + image_path_len;
        char *asset_path = malloc(asset_path_len + 1);
        if (!asset_path) {
          fprintf(stderr, "%s:%d allocation failure\n", __FILE__, __LINE__);
          free(image_path);
          return false;
        }
        memcpy(asset_path, ROOT_DIR, sizeof(ROOT_DIR) - 1);
        memcpy(asset_path + sizeof(ROOT_DIR) - 1,
               image_path,
               image_path_len + 1);
        Texture2D texture = LoadTexture(asset_path);
        if (!IsTextureValid(texture)) {
          fprintf(stderr,
                  "error: failed to load decoration image '%s' in %s\n",
                  image_path,
                  path);
          free(asset_path);
          free(image_path);
          return false;
        }
        free(asset_path);
        free(image_path);
        SetTextureFilter(texture, TEXTURE_FILTER_POINT);
        Rectangle decoration_dest = dest;
        decoration_dest.y += decoration_dest.height - texture.height;
        decoration_dest.width = (float)texture.width;
        decoration_dest.height = (float)texture.height;
        map->objects[i] = (MapObj){
          .type = MO_DECORATION,
          .src = src,
          .layer = layer,
          .src_rec = {0, 0, (float)texture.width, (float)texture.height},
          .dest = decoration_dest,
          .texture = texture};
        break;
      }
      case MO_FRUIT: {
        Texture2D fruit_texture =
          LoadTexture(ASSET("sprites/fruit.png"));
        if (!IsTextureValid(fruit_texture)) {
          fprintf(stderr,
                  "error: failed to load fruit texture in %s\n",
                  path);
          return false;
        }
        SetTextureFilter(fruit_texture, TEXTURE_FILTER_POINT);
        Rectangle fruit_dest = dest;
        fruit_dest.width = (float)fruit_texture.width;
        fruit_dest.height = (float)fruit_texture.height;
        map->objects[i] = (MapObj){
          .type = MO_FRUIT,
          .src = src,
          .layer = layer,
          .src_rec = {0,
                      0,
                      (float)fruit_texture.width,
                      (float)fruit_texture.height},
          .dest = fruit_dest,
          .texture = fruit_texture};
        break;
      }
      default:
        fprintf(stderr,
                "error: unknown object type %d (object %zu) in %s\n",
                type,
                i,
                path
              );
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

  // open in read binary mode because windows gets a stroke
  in_file = fopen(path, "rb");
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
    if (map->objects[i].type == MO_DECORATION
        && IsTextureValid(map->objects[i].texture)) {
      UnloadTexture(map->objects[i].texture);
    }
    if (map->objects[i].type == MO_FRUIT
        && IsTextureValid(map->objects[i].texture)) {
      UnloadTexture(map->objects[i].texture);
    }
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
    const MapObj *current_obj = &map->objects[i];
    switch (current_obj->type) {
      case MO_SIGN:
      case MO_PLATFORM:
        if (current_obj->src_rec.width > 0
            && current_obj->src_rec.height > 0
            && current_obj->dest.width > 0
            && current_obj->dest.height > 0) {
          DrawTexturePro(texture,
                         current_obj->src_rec,
                         current_obj->dest,
                         (Vector2){0, 0},
                         0,
                         WHITE);
        }
        break;
      case MO_DECORATION:
      case MO_FRUIT:
        if (current_obj->type == MO_FRUIT
            && current_obj->Fruit.collected) {
          break;
        }
        if (current_obj->dest.width > 0
            && current_obj->dest.height > 0) {
          DrawTexturePro(current_obj->texture,
                         current_obj->src_rec,
                         current_obj->dest,
                         (Vector2){0, 0},
                         0,
                         WHITE);
        }
        break;
    }
  }
}

static float get_overlap_area(Rectangle first, Rectangle second) {
  float overlap_x =
    fmaxf(0.0f,
          fminf(first.x + first.width, second.x + second.width)
            - fmaxf(first.x, second.x));
  float overlap_y =
    fmaxf(0.0f,
          fminf(first.y + first.height, second.y + second.height)
            - fmaxf(first.y, second.y));
  return overlap_x * overlap_y;
}

static bool platform_hits_solid(const Map *map,
                                Rectangle previous,
                                Rectangle candidate) {
  size_t tiles_per_layer = map->width * map->height;
  for (size_t i = 0; i < tiles_per_layer * map->layer_count; ++i) {
    const Tile *tile = &map->tiles[i];
    if (tile->layer != LR_TILES
        || !CheckCollisionRecs(candidate, tile->dest))
      continue;

    if (get_overlap_area(candidate, tile->dest)
        >= get_overlap_area(previous, tile->dest) - 0.001f)
      return true;
  }
  return false;
}

static size_t find_platform_group(size_t *groups, size_t index) {
  size_t root = index;
  while (groups[root] != root)
    root = groups[root];
  while (groups[index] != index) {
    size_t next = groups[index];
    groups[index] = root;
    index = next;
  }
  return root;
}

static bool platforms_touch(Rectangle first, Rectangle second) {
  const float tolerance = 0.01f;
  float overlap_x =
    fminf(first.x + first.width, second.x + second.width)
    - fmaxf(first.x, second.x);
  float overlap_y =
    fminf(first.y + first.height, second.y + second.height)
    - fmaxf(first.y, second.y);
  return overlap_x >= -tolerance && overlap_y >= -tolerance
         && (overlap_x > tolerance || overlap_y > tolerance);
}

static bool platforms_share_motion(const MapObj *first,
                                  const MapObj *second) {
  if (first->Platform.moving_a_to_b
      != second->Platform.moving_a_to_b) {
    return false;
  }

  float first_speed = first->Platform.moving_a_to_b
                        ? first->Platform.speed_a_to_b
                        : first->Platform.speed_b_to_a;
  float second_speed = second->Platform.moving_a_to_b
                         ? second->Platform.speed_a_to_b
                         : second->Platform.speed_b_to_a;
  if (!(first_speed > 0.0f) || !(second_speed > 0.0f)
      || !isfinite(first_speed) || !isfinite(second_speed)
      || fabsf(first_speed - second_speed) > 0.01f) {
    return false;
  }

  Vector2 first_target = first->Platform.moving_a_to_b
                           ? first->Platform.point_b
                           : first->Platform.point_a;
  Vector2 second_target = second->Platform.moving_a_to_b
                            ? second->Platform.point_b
                            : second->Platform.point_a;
  float first_dx = first_target.x - first->dest.x;
  float first_dy = first_target.y - first->dest.y;
  float second_dx = second_target.x - second->dest.x;
  float second_dy = second_target.y - second->dest.y;
  return (fabsf(first_target.x - second_target.x) <= 0.01f
          && fabsf(first_target.y - second_target.y) <= 0.01f)
         || (fabsf(first_dx - second_dx) <= 0.01f
             && fabsf(first_dy - second_dy) <= 0.01f);
}

static void reverse_platform_group(Map *map,
                                   const size_t *groups,
                                   size_t leader) {
  for (size_t i = 0; i < map->object_count; ++i) {
    MapObj *object = &map->objects[i];
    if (object->type != MO_PLATFORM || groups[i] != leader
        || object->Platform.blocked
        || (object->Platform.frame_delta.x == 0.0f
            && object->Platform.frame_delta.y == 0.0f)) {
      continue;
    }
    object->Platform.blocked = true;
    object->Platform.moving_a_to_b =
      !object->Platform.moving_a_to_b;
  }
}

void update_map_objects(Map *map, float dt) {
  if (!map || dt <= 0.0f || map->object_count == 0)
    return;

  size_t *groups = calloc(map->object_count, sizeof(*groups));
  if (!groups) {
    fprintf(stderr, "update_map_objects: failed to allocate platform groups\n");
    return;
  }

  for (size_t i = 0; i < map->object_count; ++i) {
    groups[i] = i;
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
      object->Platform.reaches_endpoint = true;
      continue;
    }

    float travel = fminf(distance, speed * dt);
    object->Platform.frame_delta =
      (Vector2){dx / distance * travel, dy / distance * travel};
    object->Platform.reaches_endpoint = travel >= distance;
  }

  for (size_t i = 0; i < map->object_count; ++i) {
    MapObj *first = &map->objects[i];
    if (first->type != MO_PLATFORM)
      continue;
    for (size_t j = i + 1; j < map->object_count; ++j) {
      MapObj *second = &map->objects[j];
      if (second->type != MO_PLATFORM
          || !platforms_touch(first->Platform.frame_start,
                              second->Platform.frame_start)
          || !platforms_share_motion(first, second)) {
        continue;
      }

      size_t first_group = find_platform_group(groups, i);
      size_t second_group = find_platform_group(groups, j);
      if (first_group != second_group) {
        size_t leader = first_group < second_group
                          ? first_group
                          : second_group;
        size_t other = first_group < second_group
                         ? second_group
                         : first_group;
        groups[other] = leader;
      }
    }
  }

  for (size_t i = 0; i < map->object_count; ++i)
    groups[i] = find_platform_group(groups, i);

  float max_travel = 0.0f;
  for (size_t i = 0; i < map->object_count; ++i) {
    MapObj *object = &map->objects[i];
    if (object->type != MO_PLATFORM)
      continue;

    size_t leader = groups[i];
    if (leader != i) {
      MapObj *leader_object = &map->objects[leader];
      object->Platform.frame_delta =
        leader_object->Platform.frame_delta;
      object->Platform.reaches_endpoint =
        leader_object->Platform.reaches_endpoint;
    }
    float travel =
      sqrtf(object->Platform.frame_delta.x * object->Platform.frame_delta.x
            + object->Platform.frame_delta.y
                * object->Platform.frame_delta.y);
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
      if (platform_hits_solid(map, object->dest, candidate)) {
        reverse_platform_group(map, groups, groups[i]);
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
        if (second->type != MO_PLATFORM || groups[i] == groups[j])
          continue;
        Rectangle second_candidate = second->dest;
        if (!second->Platform.blocked) {
          second_candidate = second->Platform.frame_start;
          second_candidate.x +=
            second->Platform.frame_delta.x * fraction;
          second_candidate.y +=
            second->Platform.frame_delta.y * fraction;
        }
        if (!CheckCollisionRecs(first_candidate, second_candidate))
          continue;
        if (get_overlap_area(first_candidate, second_candidate)
            <= get_overlap_area(first->dest, second->dest) + 0.001f)
          continue;

        reverse_platform_group(map, groups, groups[i]);
        reverse_platform_group(map, groups, groups[j]);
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
    if (object->type != MO_PLATFORM || groups[i] != i)
      continue;
    if (!object->Platform.blocked
        && object->Platform.reaches_endpoint) {
      Vector2 target = object->Platform.moving_a_to_b
                         ? object->Platform.point_b
                         : object->Platform.point_a;
      object->dest.x = target.x;
      object->dest.y = target.y;
      for (size_t j = 0; j < map->object_count; ++j) {
        MapObj *member = &map->objects[j];
        if (member->type != MO_PLATFORM || groups[j] != i || j == i)
          continue;
        member->dest.x =
          target.x + member->Platform.frame_start.x
            - object->Platform.frame_start.x;
        member->dest.y =
          target.y + member->Platform.frame_start.y
            - object->Platform.frame_start.y;
      }
      for (size_t j = 0; j < map->object_count; ++j) {
        if (map->objects[j].type == MO_PLATFORM && groups[j] == i) {
          map->objects[j].Platform.moving_a_to_b =
            !map->objects[j].Platform.moving_a_to_b;
        }
      }
    }
  }

  for (size_t i = 0; i < map->object_count; ++i) {
    MapObj *object = &map->objects[i];
    if (object->type != MO_PLATFORM)
      continue;
    object->Platform.velocity = (Vector2){
      (object->dest.x - object->Platform.frame_start.x) / dt,
      (object->dest.y - object->Platform.frame_start.y) / dt};
  }
  free(groups);
}
