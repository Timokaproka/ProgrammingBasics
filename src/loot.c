#include "loot.h"
#include "save.h"
#include "map.h"
#include <errno.h>
#include <limits.h>
#include <string.h>

#define LOOT_FILE "corpse.dat"
#define LOOT_TEMP LOOT_FILE ".tmp"

bool read_loot(struct Loot* loot, const struct Player* player, const struct Items* items) {
  FILE* file = fopen(LOOT_FILE, "r");
  if (!file) {
    if (errno != ENOENT) {
      perror(LOOT_FILE);
    }
    return false;
  }
  char owner[NAME_LENGTH + 1];
  int fields[5];
  bool valid = read_line(file, owner, sizeof(owner)) &&
               read_numbers(file, fields, sizeof(fields) / sizeof(fields[0])) && end_of_file(file);
  fclose(file);
  if (!valid || fields[0] < 1 || fields[1] < 1 || fields[1] > MAX_TOWER_SIZE - 3 ||
      fields[2] < 1 || fields[2] > MAX_TOWER_SIZE - 2 || fields[3] < 0 ||
      fields[4] < EMPTY_SLOT || fields[4] >= items->count) {
    puts("Не удалось прочитать данные рюкзака в corpse.dat");
    return false;
  }
  if (strcmp(owner, player->name)) {
    return false;
  }
  *loot = (struct Loot){fields[0], fields[1], fields[2], fields[3], fields[4]};
  return true;
}

void drop_loot(struct Player* player, int floor_number) {
  int slot = INVENTORY_SIZE - 1;
  while (slot >= 0 && player->inventory[slot] == EMPTY_SLOT) {
    slot--;
  }
  int item = slot >= 0 ? player->inventory[slot] : EMPTY_SLOT;
  int gold = player->gold / 2;
  if (!gold && item == EMPTY_SLOT) {
    return;
  }
  FILE* file = fopen(LOOT_TEMP, "w");
  if (!file) {
    perror(LOOT_TEMP);
    return;
  }
  fprintf(file, "%s\n%d %d %d %d %d\n", player->name, floor_number, player->x, player->y, gold, item);
  if (!finish_file(file, LOOT_TEMP, LOOT_FILE)) {
    puts("Не удалось сохранить рюкзак. Добыча осталась у тебя.");
    return;
  }
  player->gold -= gold;
  if (slot >= 0) {
    player->inventory[slot] = EMPTY_SLOT;
  }
  printf("Рюкзак остался на этаже %d (%d, %d). В нём %d золота.\n",
         floor_number, player->x, player->y, gold);
}

bool take_loot(struct Player* player, const struct Loot* loot, const struct Items* items, char* event) {
  int slot = 0;
  if (loot->item != EMPTY_SLOT) {
    while (slot < INVENTORY_SIZE && player->inventory[slot] != EMPTY_SLOT) {
      slot++;
    }
    if (slot == INVENTORY_SIZE) {
      strcpy(event, "Нет места. Рюкзак остался на карте.");
      return false;
    }
  }
  if (player->gold > INT_MAX - loot->gold || remove(LOOT_FILE) != 0) {
    strcpy(event, "Не удалось забрать рюкзак.");
    return false;
  }
  player->gold += loot->gold;
  if (loot->item != EMPTY_SLOT) {
    player->inventory[slot] = loot->item;
  }
  snprintf(event, EVENT_SIZE, "Рюкзак найден! +%d золота. Предмет: %s", loot->gold, items->names[loot->item]);
  return true;
}
