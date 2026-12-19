#ifndef MAP_H
#define MAP_H

#include "entity.h"
#include "loot.h"

#define MAX_TOWER_SIZE 30

struct Map {
  char** cells;
  int width, height;
  int floor_number;
  bool mirror_active;
  struct Entity* entities;
  int entity_count;
  enum ShieldState shield;
};

void free_map(struct Map* map);
struct Map* generate_map(struct Player* player, int floor_number, const struct Loot* loot);
void map_import(void);
void adventures(struct Player* player, struct World* world, const struct Items* items);

#endif
