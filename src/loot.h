#ifndef LOOT_H
#define LOOT_H

#include "player.h"

struct Loot {
  int floor_number, x, y, gold, item;
};

bool read_loot(struct Loot* loot, const struct Player* player, const struct Items* items);
void drop_loot(struct Player* player, int floor_number);
bool take_loot(struct Player* player, const struct Loot* loot, const struct Items* items, char* event);

#endif
