#include "entity.h"
#include "map.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>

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

#define ACTION_COST 2
#define HEAL_HP 25
#define HEAL_STAMINA 10
#define MONSTER_GOLD 15
#define TROPHY_CHANCE 35

static void collect(struct Player* player, const struct Items* items, int id, struct Trip* trip) {
  size_t used = strlen(trip->event);
  if (add_item(player, id)) {
    snprintf(trip->event + used, EVENT_SIZE - used, " Получено: %s", items->names[id]);
  } else {
    snprintf(trip->event + used, EVENT_SIZE - used, " Рюкзак полон!");
  }
}

static int damage(int attack, int defense) {
  int hit = attack - defense / 2;
  return hit > 0 ? hit : 1;
}

static void fight(struct Map* map, struct Player* player, struct Entity* enemy,
                  const struct Items* items, struct Trip* trip) {
  int hit = damage(player->attack, enemy->defense);
  if (hit > player->stats.max_hit) {
    player->stats.max_hit = hit;
  }
  enemy->hp -= hit;
  if (enemy->hp <= 0) {
    player->gold += MONSTER_GOLD;
    trip->monsters++;
    player->stats.monsters++;
    snprintf(trip->event, EVENT_SIZE, "Урон %d. Монстр побеждён! +%d золота.", hit, MONSTER_GOLD);
    if (rand() % 100 < TROPHY_CHANCE) {
      collect(player, items, enemy->drop_item_id, trip);
    }
    return;
  }
  int lost = 0;
  const char* message = "";
  if (map->shield == SHIELD_ACTIVE) {
    map->shield = SHIELD_USED;
    message = " Щит заблокировал удар!";
  } else {
    lost = damage(enemy->attack, player->defense);
    if (lost > player->hp) {
      lost = player->hp;
    }
    player->hp -= lost;
    if (lost > player->stats.max_lost) {
      player->stats.max_lost = lost;
    }
    if (player->hp > 0 && 2 * player->hp < player->max_hp && map->shield == SHIELD_READY) {
      map->shield = SHIELD_ACTIVE;
      message = " Щит защитит от следующего удара!";
    }
  }
  snprintf(trip->event, EVENT_SIZE, "Урон %d. У монстра %d/%d HP. Потеряно %d HP.%s",
           hit, enemy->hp, enemy->max_hp, lost, message);
}

static void heal(struct Player* player, struct Entity* entity, struct Trip* trip) {
  player->x = entity->x;
  player->y = entity->y;
  int hp = player->max_hp - player->hp;
  int stamina = player->max_stamina - player->stamina;
  if (hp > HEAL_HP) {
    hp = HEAL_HP;
  }
  if (stamina > HEAL_STAMINA) {
    stamina = HEAL_STAMINA;
  }
  player->hp += hp;
  player->stamina += stamina;
  entity->hp = 0;
  snprintf(trip->event, EVENT_SIZE, "Аптечка: +%d HP, +%d выносливости.", hp, stamina);
}

void interact(struct Map* map, struct Player* player, struct Entity* entity,
              const struct Items* items, struct Trip* trip) {
  if (!entity->is_alive) {
    return;
  }
  player->stamina -= ACTION_COST;
  if (player->stamina < 0) {
    player->stamina = 0;
  }
  if (entity->type == ENT_HEAL) {
    heal(player, entity, trip);
    player->stats.heals++;
  } else if (entity->type == ENT_MONSTER) {
    fight(map, player, entity, items, trip);
  } else {
    entity->hp -= player->attack;
    if (entity->hp > 0) {
      snprintf(trip->event, EVENT_SIZE, "%s: урон %d, прочность %d/%d.",
               items->names[entity->drop_item_id], player->attack, entity->hp, entity->max_hp);
    } else {
      trip->resources++;
      if (entity->type == ENT_TREE) {
        player->stats.trees++;
      } else {
        player->stats.rocks++;
      }
      snprintf(trip->event, EVENT_SIZE, "Урон %d. Ресурс добыт.", player->attack);
      collect(player, items, entity->drop_item_id, trip);
    }
  }
  if (entity->hp <= 0) {
    entity->hp = 0;
    entity->is_alive = false;
    map->cells[entity->y][entity->x] = '.';
  }
}
