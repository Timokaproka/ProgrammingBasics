#include "map.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>

#define FLOOR_COST 5
#define GOLD_MULTIPLIER 10
#define HURRICANE_CHANCE 20
#define RAIN_COST 2
#define DIRECTIONS 4

static char visible_cell(const struct Map* map, const struct Player* player, int row, int column) {
  if (map->mirror_active && column > map->width / 2) {
    column = map->width - 1 - column;
  }
  if (row == player->y && column == player->x) {
    return '@';
  }
  return map->cells[row][column];
}

static void show_floor(const struct Map* map, const struct Player* player, const struct World* world, const struct Trip* trip) {
  system("cls");
  printf("Башня. Этаж %d\n", map->floor_number);
  show_stats(player);
  show_time(world);
  for (int i = 0; i < map->height; i++) {
    for (int j = 0; j < map->width; j++) {
      putchar(visible_cell(map, player, i, j));
    }
    putchar('\n');
  }
  const char* shields[] = {"готов", "активен", "израсходован"};
  printf("Щит: %s | Добыто: %d | Побеждено: %d\n", shields[map->shield], trip->resources, trip->monsters);
  printf("Последнее событие: %s\n", trip->event);
  puts("X - вернуть потерянный рюкзак");
  puts("T/R - добыча, M - бой, + - аптечка. Иди в сторону объекта.");
  puts("WASD - ходить, ! - убрать зеркало, U - наверх, D - домой по Q");
  if (map->cells[player->y][player->x] == 'D') {
    puts("Стоишь на лестнице вниз. Нажми Q, чтобы вернуться домой.");
  }
}

static bool can_move(const struct Map* map, int row, int column) {
  if (row < 0 || column < 0 || row >= map->height || column >= map->width) {
    return false;
  }
  char cell = map->cells[row][column];
  return cell != '#' && cell != 'R' && cell != 'T' && cell != 'M';
}

static bool move_player(struct Map* map, struct Player* player, enum WeatherType weather, int key,
                        const struct Items* items, struct Trip* trip) {
  const char keys[] = "wasd";
  const int dy[] = {-1, 0, 1, 0};
  const int dx[] = {0, -1, 0, 1};
  const char* pressed = strchr(keys, key);
  if (!key || !pressed) {
    return false;
  }
  int direction = (int)(pressed - keys);
  struct Entity* entity = find_entity(map, player->x + dx[direction], player->y + dy[direction]);
  if (entity) {
    interact(map, player, entity, items, trip);
    return true;
  }
  bool blown = false;
  if (weather == HURRICANE && rand() % 100 < HURRICANE_CHANCE) {
    int available[DIRECTIONS];
    int count = 0;
    for (int i = 0; i < DIRECTIONS; i++) {
      if (i != direction && can_move(map, player->y + dy[i], player->x + dx[i])) {
        available[count++] = i;
      }
    }
    if (count) {
      blown = true;
      direction = available[rand() % count];
    }
  }

  int row = player->y + dy[direction];
  int column = player->x + dx[direction];
  if (blown && (entity = find_entity(map, column, row))) {
    interact(map, player, entity, items, trip);
    return true;
  }
  if (!can_move(map, row, column)) {
    return false;
  }
  player->x = column;
  player->y = row;
  if (blown) {
    strcpy(trip->event, "Ураган сдул тебя в сторону!");
  }
  if (map->cells[row][column] == '!') {
    strcpy(trip->event, "Зеркало исчезло.");
    map->mirror_active = false;
    map->cells[row][column] = '.';
    for (int i = 1; i < map->height - 1; i++) {
      map->cells[i][map->width / 2] = '.';
    }
  }
  player->stamina -= weather == RAIN ? RAIN_COST : 1;
  return true;
}

static bool exhausted(const struct Player* player, const struct World* world) {
  return player->hp <= 0 || player->stamina <= 0 || world->hour == NIGHT;
}

static void trip_report(const struct Trip* trip, const struct Player* player,
                        const struct World* world, int floor_number) {
  FILE* file = fopen("diary.txt", "a");
  if (!file) {
    perror("diary.txt");
    return;
  }
  int result = fprintf(file, "---\nПоход: %s | День %d, %02d:00 | Этаж %d | %s\n"
                       "Добыто ресурсов: %d | Побеждено монстров: %d\n",
                       player->name, world->day, world->hour, floor_number,
                       exhausted(player, world) ? "Обморок" : "Возвращение домой",
                       trip->resources, trip->monsters);
  if (fclose(file) || result < 0) {
    puts("Не удалось записать отчёт в diary.txt");
  }
}

static void rescue(struct Player* player, struct World* world) {
  next_day(world);
  player->hp = player->max_hp;
  player->stamina = player->max_stamina;
  puts("Обморок! Спасатели доставили тебя домой.");
  show_time(world);
}

void adventures(struct Player* player, struct World* world, const struct Items* items) {
  if (!player || exhausted(player, world)) {
    puts("Для похода нужен отдохнувший персонаж. После 02:00 пора спать.");
    return;
  }
  struct Trip trip = {.event = "Начало похода."};
  struct Loot loot = {0};
  if (read_loot(&loot, player, items)) {
    snprintf(trip.event, EVENT_SIZE, "Рюкзак на этаже %d (%d, %d)", loot.floor_number, loot.x, loot.y);
  }
  struct Map* map = generate_map(player, 1, &loot);
  if (!map) {
    return;
  }
  time_t entered = time(NULL);
  if (!player->stats.max_floor) {
    player->stats.max_floor = 1;
  }
  change_weather(world);
  while (true) {
    show_floor(map, player, world, &trip);
    int key = read_direction();
    if (key == 'q' && map->cells[player->y][player->x] == 'D') {
      break;
    }
    int old_x = player->x, old_y = player->y;
    if (!move_player(map, player, world->weather.type, key, items, &trip)) {
      continue;
    }
    if (old_x != player->x || old_y != player->y) {
      player->stats.steps++;
      if (map->cells[player->y][player->x] == 'X' && take_loot(player, &loot, items, trip.event)) {
        map->cells[player->y][player->x] = '.';
        loot.floor_number = 0;
      }
    }
    if (exhausted(player, world)) {
      break;
    }
    if (map->cells[player->y][player->x] == 'U') {
      int next_floor = map->floor_number + 1;
      int elapsed = (int)difftime(time(NULL), entered);
      if (elapsed >= 0 && (player->stats.best_seconds < 0 || elapsed < player->stats.best_seconds)) {
        player->stats.best_seconds = elapsed;
      }
      if (next_floor > player->stats.max_floor) {
        player->stats.max_floor = next_floor;
      }
      player->stamina -= FLOOR_COST;
      player->gold += GOLD_MULTIPLIER * next_floor;
      wait_hours(world, 1);
      snprintf(trip.event, EVENT_SIZE, "Этаж %d. +%d золота.", next_floor, GOLD_MULTIPLIER * next_floor);
      if (exhausted(player, world)) {
        map->floor_number = next_floor;
        break;
      }
      free_map(map);
      map = generate_map(player, next_floor, &loot);
      if (!map) {
        return;
      }
      entered = time(NULL);
      change_weather(world);
    }
  }
  printf("Последнее событие: %s\n", trip.event);
  trip_report(&trip, player, world, map->floor_number);
  if (exhausted(player, world)) {
    drop_loot(player, map->floor_number);
    rescue(player, world);
  }
  free_map(map);
}
