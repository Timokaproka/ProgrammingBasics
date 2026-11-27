#include "map.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>

#define FLOOR_COST 5
#define GOLD_MULTIPLIER 10
#define HURRICANE_CHANCE 20
#define RAIN_COST 2
#define DIRECTIONS 4

static void show_floor(const struct Map* map, const struct Player* player, const struct World* world) {
  system("cls");
  printf("Башня. Этаж %d\n", map->floor_number);
  show_stats(player);
  show_time(world);
  for (int i = 0; i < map->height; i++) {
    for (int j = 0; j < map->width; j++) {
      if (i == player->y && j == player->x) {
        putchar('@');
      } else {
        putchar(map->cells[i][j]);
      }
    }
    putchar('\n');
  }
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
  return cell != '#' && cell != 'R' && cell != 'T';
}

static bool move_player(struct Map* map, struct Player* player, enum WeatherType weather, int key) {
  const char keys[] = "wasd";
  const int dy[] = {-1, 0, 1, 0};
  const int dx[] = {0, -1, 0, 1};
  const char* pressed = strchr(keys, key);
  if (!key || !pressed) {
    return false;
  }
  int direction = (int)(pressed - keys);
  if (weather == HURRICANE && rand() % 100 < HURRICANE_CHANCE) {
    int available[DIRECTIONS];
    int count = 0;
    for (int i = 0; i < DIRECTIONS; i++) {
      if (i != direction && can_move(map, player->y + dy[i], player->x + dx[i])) {
        available[count++] = i;
      }
    }
    if (count) {
      direction = available[rand() % count];
    }
  }

  int row = player->y + dy[direction];
  int column = player->x + dx[direction];
  if (!can_move(map, row, column)) {
    return false;
  }
  player->x = column;
  player->y = row;
  if (map->cells[row][column] == '!') {
    map->cells[row][column] = '.';
    for (int i = 1; i < map->height - 1; i++) {
      map->cells[i][map->width / 2] = '.';
    }
  }
  player->stamina -= weather == RAIN ? RAIN_COST : 1;
  return true;
}

static bool exhausted(const struct Player* player, const struct World* world) {
  return player->stamina <= 0 || world->hour == NIGHT;
}

static void rescue(struct Player* player) {
  if (player->stamina < 0) {
    player->stamina = 0;
  }
  int cost = player->gold / 2;
  player->gold -= cost;
  printf("Обморок! Спасатели доставили тебя домой за %d золота. Осталось %d.\n", cost, player->gold);
}

void adventures(struct Player* player, struct World* world) {
  if (!player || exhausted(player, world)) {
    puts("Для похода нужен отдохнувший персонаж. После 02:00 пора спать.");
    return;
  }
  struct Map* map = generate_map(player, 1);
  while (map) {
    change_weather(world);
    while (true) {
      show_floor(map, player, world);
      int key = read_direction();
      if (key == 'q' && map->cells[player->y][player->x] == 'D') {
        free_map(map);
        return;
      }
      if (!move_player(map, player, world->weather.type, key)) {
        continue;
      }
      if (exhausted(player, world) || map->cells[player->y][player->x] == 'U') {
        break;
      }
    }
    int next_floor = map->floor_number + 1;
    free_map(map);
    if (player->stamina > 0) {
      player->stamina -= FLOOR_COST;
      player->gold += GOLD_MULTIPLIER * next_floor;
      wait_hours(world, 1);
    }
    if (exhausted(player, world)) {
      rescue(player);
      return;
    }
    map = generate_map(player, next_floor);
  }
}
