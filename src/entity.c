#include "entity.h"
#include "map.h"
#include "utils.h"
#include <stdlib.h>

#define LEVEL_MULTIPLIER 1.15
#define TREE_HP 8
#define ROCK_HP 12
#define MONSTER_HP 16
#define MONSTER_ATTACK 12
#define MONSTER_DEFENSE 2
#define CELLS_PER_MONSTER 25
#define CELLS_PER_HEAL 40

static int level_stat(int value, int floor_number) {
  for (int i = 1; i < floor_number; i++) {
    int next = (int)(value * LEVEL_MULTIPLIER);
    value = next > value ? next : value + 1;
  }
  return value;
}

static void add_entity(struct Map* map, int x, int y, enum EntityType type) {
  const char symbols[] = {'T', 'R', '+', 'M'};
  const int drops[] = {WOOD, ROCK, EMPTY_SLOT, IRON};
  const int health[] = {TREE_HP, ROCK_HP, 1, MONSTER_HP};
  struct Entity* entity = &map->entities[map->entity_count++];
  entity->type = type;
  entity->x = x;
  entity->y = y;
  entity->symbol = symbols[type];
  entity->is_alive = true;
  entity->drop_item_id = drops[type];
  entity->max_hp = type == ENT_HEAL ? 1 : level_stat(health[type], map->floor_number);
  entity->hp = entity->max_hp;
  if (type == ENT_MONSTER) {
    entity->attack = level_stat(MONSTER_ATTACK, map->floor_number);
    entity->defense = level_stat(MONSTER_DEFENSE, map->floor_number);
  }
  map->cells[y][x] = entity->symbol;
}

bool generate_entities(struct Map* map) {
  int resources = 0, empty = 0;
  for (int y = 1; y < map->height - 1; y++) {
    for (int x = 1; x < map->width - 1; x++) {
      char cell = map->cells[y][x];
      if (cell == 'T' || cell == 'R') {
        resources++;
      } else if (cell == '.') {
        empty++;
      }
    }
  }
  int monsters = 1 + empty / CELLS_PER_MONSTER;
  int heals = 1 + empty / CELLS_PER_HEAL;
  if (empty < monsters + heals) {
    return false;
  }
  map->entities = calloc(resources + monsters + heals, sizeof(struct Entity));
  if (!map->entities) {
    return false;
  }
  for (int y = 1; y < map->height - 1; y++) {
    for (int x = 1; x < map->width - 1; x++) {
      char cell = map->cells[y][x];
      if (cell == 'T' || cell == 'R') {
        add_entity(map, x, y, cell == 'T' ? ENT_TREE : ENT_ROCK);
      } else if (cell == '.') {
        int choice = rand() % empty;
        if (choice < monsters) {
          add_entity(map, x, y, ENT_MONSTER);
          monsters--;
        } else if (choice < monsters + heals) {
          add_entity(map, x, y, ENT_HEAL);
          heals--;
        }
        empty--;
      }
    }
  }
  return true;
}

struct Entity* find_entity(struct Map* map, int x, int y) {
  for (int i = 0; i < map->entity_count; i++) {
    struct Entity* entity = &map->entities[i];
    if (entity->is_alive && entity->x == x && entity->y == y) {
      return entity;
    }
  }
  return NULL;
}

void free_entities(struct Map* map) {
  if (map->entities) {
    char address[BUFFER_SIZE];
    snprintf(address, sizeof(address), "%p", (void*)map->entities);
    free(map->entities);
    map->entities = NULL;
    map->entity_count = 0;
    printf("Память массива сущностей по адресу %s освобождена\n", address);
  }
}
