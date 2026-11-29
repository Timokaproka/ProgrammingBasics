#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"

struct Map;

enum EntityType { ENT_TREE, ENT_ROCK, ENT_HEAL, ENT_MONSTER };
enum ShieldState { SHIELD_READY, SHIELD_ACTIVE, SHIELD_USED };

struct Entity {
  enum EntityType type;
  char symbol;
  int x, y;
  int hp, max_hp;
  int attack, defense;
  int drop_item_id;
  bool is_alive;
};

#define EVENT_SIZE 512

struct Trip {
  int resources, monsters;
  char event[EVENT_SIZE];
};

void interact(struct Map* map, struct Player* player, struct Entity* entity,
              const struct Items* items, struct Trip* trip);
bool generate_entities(struct Map* map);
void free_entities(struct Map* map);
struct Entity* find_entity(struct Map* map, int x, int y);

#endif
