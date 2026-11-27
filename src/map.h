#ifndef MAP_H
#define MAP_H

#include "player.h"

struct Map {
  char** cells;
  int width, height;
  int floor_number;
};

void free_map(struct Map* map);
struct Map* generate_map(struct Player* player, int floor_number);
void map_import(void);
void adventures(struct Player* player, struct World* world);

#endif
