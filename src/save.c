#include "save.h"
#include "utils.h"
#include "map.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define SAVE_TEMP SAVE_FILE ".tmp"
#define SAVE_VERSION "FARM 1"
#define MAX_STAT 1000000000
#define MAX_ATTRIBUTE 1000000
#define SECONDS_PER_HOUR 3600

bool read_line(FILE* file, char* line, int size) {
  int length = 0, c;
  while ((c = fgetc(file)) != EOF && c != '\n') {
    if ((c < ' ' && c != '\t') || length >= size - 1) {
      return false;
    }
    line[length++] = (char)c;
  }
  line[length] = '\0';
  return length > 0 && !ferror(file);
}

bool read_numbers(FILE* file, int* numbers, int count) {
  char line[BUFFER_SIZE];
  if (!read_line(file, line, sizeof(line))) {
    return false;
  }
  char* next = line;
  for (int i = 0; i < count; i++) {
    char* end;
    errno = 0;
    long value = strtol(next, &end, 10);
    if (errno || end == next || value < INT_MIN || value > INT_MAX || (*end && *end != ' ')) {
      return false;
    }
    numbers[i] = (int)value;
    next = end;
  }
  return !*next;
}

bool end_of_file(FILE* file) {
  return fgetc(file) == EOF && !ferror(file);
}

bool finish_file(FILE* file, const char* temp, const char* path) {
  bool failed = ferror(file);
  if (fclose(file) || failed || !MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING)) {
    remove(temp);
    return false;
  }
  return true;
}

void save_game(const struct Player* p, const struct World* w) {
  FILE* file = fopen(SAVE_TEMP, "w");
  if (!file) {
    perror(SAVE_TEMP);
    return;
  }
  const struct Stats* s = &p->stats;
  long long seconds = play_time(p);
  fprintf(file, SAVE_VERSION "\n%s\n", p->name);
  fprintf(file, "%d %d %d %d %d %d %d %d %d\n", p->hp, p->max_hp, p->stamina,
          p->max_stamina, p->attack, p->defense, p->gold, p->x, p->y);
  for (int i = 0; i < INVENTORY_SIZE; i++) {
    fprintf(file, "%d%c", p->inventory[i], i == INVENTORY_SIZE - 1 ? '\n' : ' ');
  }
  fprintf(file, "%d %d %d %d %d\n", w->day, w->hour, w->weather.type,
          w->weather.temperature, w->weather.wind);
  fprintf(file, "%d %d %d %d %d %d %d %d %d %lld %lld\n", s->steps, s->trees, s->rocks,
          s->heals, s->monsters, s->max_floor, s->max_hit, s->max_lost, s->best_seconds,
          seconds / SECONDS_PER_HOUR, seconds % SECONDS_PER_HOUR);
  puts(finish_file(file, SAVE_TEMP, SAVE_FILE) ? "Персонаж сохранён в save.txt" : "Ошибка сохранения");
}

#define READ_GROUP(file, group) read_numbers(file, group, sizeof(group) / sizeof((group)[0]))

static bool read_game(FILE* file, struct Player* p, struct World* w, const struct Items* items) {
  char version[BUFFER_SIZE];
  int hero[9], world[5], stats[11];
  if (!read_line(file, version, sizeof(version)) || strcmp(version, SAVE_VERSION) ||
      !read_line(file, p->name, sizeof(p->name)) || !p->name[strspn(p->name, " \t")] ||
      !READ_GROUP(file, hero) || !READ_GROUP(file, p->inventory) ||
      !READ_GROUP(file, world) || !READ_GROUP(file, stats) || !end_of_file(file)) {
    return false;
  }
  for (int i = 0; i < INVENTORY_SIZE; i++) {
    if (p->inventory[i] < 0 || p->inventory[i] >= items->count) {
      return false;
    }
  }
  for (size_t i = 0; i < sizeof(hero) / sizeof(hero[0]); i++) {
    if (hero[i] < 0 || hero[i] > (i == 6 ? MAX_STAT : MAX_ATTRIBUTE)) {
      return false;
    }
  }
  if (!hero[0] || hero[0] > hero[1] || !hero[3] || hero[2] > hero[3] || !hero[4] ||
      hero[7] > MAX_TOWER_SIZE - 3 || hero[8] > MAX_TOWER_SIZE - 2 ||
      world[0] < 1 || world[0] > MAX_STAT || world[1] < 0 || world[1] >= HOURS_IN_DAY ||
      world[2] < 0 || world[2] >= WEATHER_COUNT || world[3] < 5 || world[3] > 30 ||
      world[4] < 0 || world[4] > 45) {
    return false;
  }
  for (size_t i = 0; i < sizeof(stats) / sizeof(stats[0]); i++) {
    if (stats[i] < (i == 8 ? -1 : 0) || stats[i] > MAX_STAT) {
      return false;
    }
  }
  if (stats[10] >= SECONDS_PER_HOUR) {
    return false;
  }
  p->hp = hero[0];
  p->max_hp = hero[1];
  p->stamina = hero[2];
  p->max_stamina = hero[3];
  p->attack = hero[4];
  p->defense = hero[5];
  p->gold = hero[6];
  p->x = hero[7];
  p->y = hero[8];
  *w = (struct World){world[0], world[1], {world[2], world[3], world[4]}};
  p->stats = (struct Stats){stats[0], stats[1], stats[2], stats[3], stats[4], stats[5],
                            stats[6], stats[7], stats[8], (long long)stats[9] * SECONDS_PER_HOUR + stats[10]};
  return true;
}

bool load_game(const char* path, struct Player** player, struct World* world, const struct Items* items) {
  FILE* file = fopen(path, "r");
  if (!file) {
    perror(path);
    return false;
  }
  struct Player loaded = {0};
  struct World saved_world;
  bool valid = read_game(file, &loaded, &saved_world, items);
  fclose(file);
  if (!valid) {
    puts("Файл сохранения повреждён или несовместим с каталогом предметов");
    return false;
  }
  struct Player* replacement = malloc(sizeof(*replacement));
  if (!replacement) {
    puts("Не хватило памяти для загрузки");
    return false;
  }
  free_player(*player);
  loaded.session_start = time(NULL);
  *replacement = loaded;
  *player = replacement;
  *world = saved_world;
  printf("Загружен персонаж %s\n", loaded.name);
  return true;
}
