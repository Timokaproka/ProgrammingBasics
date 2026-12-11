#include "player.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>

#define START_HP 100
#define START_STAMINA 50

#define START_ATTACK 5
#define START_DEFENSE 2

long long play_time(const struct Player* player) {
  double elapsed = difftime(time(NULL), player->session_start);
  return player->stats.seconds + (elapsed > 0 ? (long long)elapsed : 0);
}

void show_statistics(const struct Player* player) {
  const struct Stats* stats = &player->stats;
  printf("\n=== Статистика | %s ===\n", player->name);
  printf("Шагов: %d | Максимальный этаж: %d\n", stats->steps, stats->max_floor);
  printf("Деревьев: %d | Камней: %d | Аптечек: %d\n", stats->trees, stats->rocks, stats->heals);
  printf("Побеждено монстров: %d\n", stats->monsters);
  printf("Максимальный урон | Нанесено: %d | Получено: %d\n", stats->max_hit, stats->max_lost);
  if (stats->best_seconds < 0) {
    puts("Пока нет пройденных этажей");
  } else {
    printf("Рекорд этажа: %d сек.\n", stats->best_seconds);
  }
  printf("Всего в игре: %lld сек.\n", play_time(player));
}

void free_player(struct Player* player) {
  if (player) {
    show_statistics(player);
    free_structure(player);
  }
}

bool add_item(struct Player* player, int id) {
  for (int i = 0; i < INVENTORY_SIZE; i++) {
    if (player->inventory[i] == EMPTY_SLOT) {
      player->inventory[i] = id;
      return true;
    }
  }
  return false;
}

void create_player(struct Player** player) {
  if (*player) {
    puts("Удалить старого персонажа? 1 - да, 0 - нет");
    if (interval(0, 1) != 1) {
      return;
    }
  }
  struct Player start = {
    .hp = START_HP, .max_hp = START_HP,
    .stamina = START_STAMINA, .max_stamina = START_STAMINA,
    .attack = START_ATTACK, .defense = START_DEFENSE,
    .inventory = {STICK, ROCK, ROD, EMPTY_SLOT, IRON, WOOD, ROPE, SEEDS, MONEY, EMPTY_SLOT}
  };
  printf("Введите имя (до %d байтов): ", NAME_LENGTH);
  if (!read_text(start.name, sizeof(start.name))) {
    return;
  }
  free_player(*player);
  *player = malloc(sizeof(struct Player));
  if (!*player) {
    puts("Не хватило памяти для персонажа");
    return;
  }
  start.stats.best_seconds = -1;
  start.session_start = time(NULL);
  **player = start;
  printf("Создан персонаж %s\n", start.name);
}

void show_stats(const struct Player* player) {
  printf("Атака: %d | Защита: %d\n", player->attack, player->defense);
  printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d\n",
         player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold);
}

static void view_inventory(FILE* out, const struct Player* player, const struct Items* items) {
  for (int i = 0; i < INVENTORY_SIZE; i++) {
    int id = player->inventory[i];
    fprintf(out, "Слот[%d]: %s (%d)\n", i, items->names[id], id);
  }
}

void player_card(const struct Player* player, const struct Items* items, const struct World* world) {
  printf("=== %s ===\n", player->name);
  show_stats(player);
  show_time(world);
  puts("\nИНВЕНТАРЬ");
  view_inventory(stdout, player, items);
}

void change_time(struct Player* player, struct World* world) {
  show_time(world);
  puts("[0] Назад\n[1] Посмотреть на часы\n[2] Ждать\n[3] Лечь спать");
  int choice = interval(0, 3);
  if (choice == 2) {
    int limit = hours_left(world);
    if (!limit) {
      puts("Уже два часа ночи. Пора спать");
      return;
    }
    printf("Сколько часов ждать (1-%d)? ", limit);
    wait_hours(world, interval(1, limit));
  } else if (choice == 3) {
    next_day(world);
    player->hp = player->max_hp;
    player->stamina = player->max_stamina;
    show_stats(player);
  } else if (choice != 1) {
    return;
  }
  show_time(world);
}

void change_slot(struct Player* player, const struct Items* items, bool remove_item) {
  printf("Введите номер слота (0-%d): ", INVENTORY_SIZE - 1);
  int slot = interval(0, INVENTORY_SIZE - 1);
  if (slot < 0) {
    return;
  }
  int id = EMPTY_SLOT;
  if (!remove_item) {
    printf("Введите ID предмета (0-%d): ", items->count - 1);
    id = interval(0, items->count - 1);
  }
  if (id >= 0) {
    player->inventory[slot] = id;
    printf("Слот[%d]: %s\n", slot, items->names[id]);
  }
}

void items_is_neighbours(const struct Player* player, const struct Items* items) {
  printf("Первый ID (0-%d): ", items->count - 1);
  int first = interval(0, items->count - 1);
  printf("Второй ID (0-%d): ", items->count - 1);
  int second = interval(0, items->count - 1);
  bool found = false;
  for (int i = 0; i < INVENTORY_SIZE - 1; i++) {
    int a = player->inventory[i], b = player->inventory[i + 1];
    if ((a == first && b == second) || (a == second && b == first)) {
      printf("Найдены слоты: %d, %d\n", i, i + 1);
      found = true;
    }
  }
  if (!found) {
    puts("Предметы не лежат рядом");
  }
}

void find_item_by_name(const struct Player* player, const struct Items* items) {
  char* name = malloc(items->name_size);
  if (!name) {
    puts("Не хватило памяти для поиска");
    return;
  }
  printf("Введите название предмета: ");
  bool found = false;
  if (read_text(name, items->name_size)) {
    for (int i = 0; i < INVENTORY_SIZE; i++) {
      if (strcmp(items->names[player->inventory[i]], name) == 0) {
        printf("Найден слот: %d\n", i);
        found = true;
      }
    }
  }
  free(name);
  if (!found) {
    puts("Нет такого предмета в инвентаре");
  }
}

void diary_export(const struct Player* player, const struct Items* items, const struct World* world) {
  FILE* file = fopen("diary.txt", "a");
  if (!file) {
    perror("diary.txt");
    return;
  }
  fprintf(file, "---\nИмя фермера: %s\nДень %d, %02d:00\n", player->name, world->day, world->hour);
  view_inventory(file, player, items);
  bool failed = ferror(file);
  if (fclose(file) || failed) {
    puts("Ошибка записи в дневник");
  } else {
    puts("Запись добавлена в diary.txt");
  }
}
