#ifndef PLAYER_H
#define PLAYER_H

#include "items.h"
#include "world.h"

#define INVENTORY_SIZE 10
#define NAME_LENGTH 32

struct Player {
  char name[NAME_LENGTH + 1];
  int hp, max_hp;
  int stamina, max_stamina;
  int attack, defense;
  int gold;
  int x, y;
  int inventory[INVENTORY_SIZE];
};

bool add_item(struct Player* player, int id);
void create_player(struct Player** player);
void player_card(const struct Player* player, const struct Items* items, const struct World* world);
void change_time(struct Player* player, struct World* world);
void change_slot(struct Player* player, const struct Items* items, bool remove_item);
void items_is_neighbours(const struct Player* player, const struct Items* items);
void find_item_by_name(const struct Player* player, const struct Items* items);
void diary_export(const struct Player* player, const struct Items* items, const struct World* world);
void show_stats(const struct Player* player);

#endif
