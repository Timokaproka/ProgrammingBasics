#include "map.h"
#include "utils.h"
#include <stdlib.h>

#define MAX_MAP_ROWS 64
#define MAX_MAP_COLS 128
#define MIN_TOWER_SIZE 5
#define MIN_OBJECT_PERCENT 15
#define MAX_OBJECT_PERCENT 30

void free_map(struct Map* map) {
  if (!map) {
    return;
  }
  for (int i = 0; i < map->height; i++) {
    free(map->cells[i]);
  }
  free_entities(map);
  free(map->cells);
  free_structure(map);
}

static struct Map* init_map(int rows, int columns) {
  struct Map* map = calloc(1, sizeof(struct Map));
  if (!map) {
    return NULL;
  }
  map->cells = calloc(rows, sizeof(char*));
  if (!map->cells) {
    free_structure(map);
    return NULL;
  }
  map->width = columns;
  for (int i = 0; i < rows; i++) {
    map->cells[i] = calloc(columns + 1, sizeof(char));
    if (!map->cells[i]) {
      free_map(map);
      return NULL;
    }
    map->height++;
  }
  return map;
}

static int rle_decode_line(const char* src, char* out) {
  int len = 0;
  while (*src != '\0' && *src != '\n' && *src != '\r') {
    char* end;
    long count = strtol(src, &end, 10);
    if (end == src || count <= 0 || count > MAX_MAP_COLS - len) {
      return -1;
    }
    char symbol = *end;
    if (symbol == '\0' || symbol == '\n' || symbol == '\r') {
      return -1;
    }
    for (int i = 0; i < count; i++) {
      out[len] = symbol;
      len++;
    }
    src = end + 1;
  }
  out[len] = '\0';
  return len;
}

static bool map_read(FILE* map_file, struct Map* map) {

  char line[2 * MAX_MAP_COLS + 3];
  int rows = 0;
  int cols = 0;

  while (fgets(line, sizeof(line), map_file) != NULL) {
    if (line[0] == '\n' || line[0] == '\r') {
      continue;
    }
    if (rows == MAX_MAP_ROWS) {
      fprintf(stderr, "Слишком много строк в карте\n");
      return false;
    }
    int len = rle_decode_line(line, map->cells[rows]);
    if (len <= 0) {
      fprintf(stderr, "Ошибка в строке: %s", line);
      return false;
    }
    if (rows > 0 && len != cols) {
      fprintf(stderr, "Ширина строки %d, а должна быть %d: %s", len, cols, line);
      return false;
    }
    cols = len;
    rows++;
  }

  if (ferror(map_file) || rows == 0) {
    fprintf(stderr, "Карта пустая\n");
    return false;
  }
  for (int i = rows; i < map->height; i++) {
    free(map->cells[i]);
  }
  map->height = rows;
  map->width = cols;
  return true;
}


void map_import(void) {
  FILE* input = fopen("input.txt", "r");
  if (!input) {
    perror("input.txt");
    return;
  }
  struct Map* map = init_map(MAX_MAP_ROWS, MAX_MAP_COLS);
  if (!map) {
    fclose(input);
    puts("Не хватило памяти для карты");
    return;
  }
  bool success = map_read(input, map);
  fclose(input);
  if (success) {
    printf("Карта загружена: %d x %d\n", map->width, map->height);
    FILE* output = fopen("output.txt", "w");
    for (int i = 0; i < map->height; i++) {
      puts(map->cells[i]);
      if (output) {
        fprintf(output, "%s\n", map->cells[i]);
      }
    }
    if (output) {
      bool failed = ferror(output);
      puts(fclose(output) || failed ? "Ошибка записи карты" : "Карта сохранена в output.txt");
    } else {
      perror("output.txt");
    }
  }
  free_map(map);
}

static void mark_free_cells(struct Map* map, int row, int column) {
  if (map->cells[row][column] != '.') {
    return;
  }

  map->cells[row][column] = '+';
  mark_free_cells(map, row - 1, column);
  mark_free_cells(map, row + 1, column);
  mark_free_cells(map, row, column - 1);
  mark_free_cells(map, row, column + 1);
}

static void fill_half(struct Map* map, int first_column) {
  int area = (map->height - 2) * (map->width - 2);
  int min_count = (area * MIN_OBJECT_PERCENT + 199) / 200;
  int max_count = area * MAX_OBJECT_PERCENT / 200;
  int count = min_count + rand() % (max_count - min_count + 1);

  while (count > 0) {
    int row = 1 + rand() % (map->height - 2);
    int column = first_column + rand() % (map->width / 2 - 1);
    if (map->cells[row][column] == '.') {
      map->cells[row][column] = rand() % 2 ? 'T' : 'R';
      count--;
    }
  }
}

static void fill_room(struct Map* map) {
  int middle = map->width / 2;
  for (int i = 0; i < map->height; i++) {
    for (int j = 0; j < map->width; j++) {
      if (i == 0 || i == map->height - 1 || j == 0 || j == middle || j == map->width - 1) {
        map->cells[i][j] = '#';
      } else {
        map->cells[i][j] = '.';
      }
    }
    map->cells[i][map->width] = '\0';
  }

  fill_half(map, 1);
  fill_half(map, middle + 1);
}

static bool place_exit(struct Map* map, const struct Loot* loot) {
  int first = map->width / 2 + 1;
  for (int i = 1; i < map->height - 1; i++) {
    mark_free_cells(map, i, first);
  }

  int count = 0, x = 0, y = 0;
  for (int i = 1; i < map->height - 1; i++) {
    for (int j = first; j < map->width - 1; j++) {
      if (map->cells[i][j] == '+') {
        map->cells[i][j] = '.';
        count++;
        if (rand() % count == 0) {
          x = j;
          y = i;
        }
      }
    }
  }
  if (!count) {
    return false;
  }
  map->cells[y][x] = 'U';

  if (loot && loot->x >= first) {
    mark_free_cells(map, loot->y, loot->x);
    bool reachable = false;
    for (int i = 1; i < map->height - 1; i++) {
      if (map->cells[i][first] == '+') {
        reachable = true;
      }
      for (int j = first; j < map->width - 1; j++) {
        if (map->cells[i][j] == '+') {
          map->cells[i][j] = '.';
        }
      }
    }
    return reachable;
  }
  return true;
}

static bool place_stairs(struct Map* map, struct Player* player, const struct Loot* loot) {
  int middle = map->width / 2;
  int row = 1 + rand() % (map->height - 2);
  mark_free_cells(map, row, middle - 1);

  if (loot && loot->x < middle && map->cells[loot->y][loot->x] != '+') {
    return false;
  }

  int count = 0;
  for (int i = 1; i < map->height - 1; i++) {
    for (int j = 1; j < middle; j++) {
      if (map->cells[i][j] == '+') {
        count++;
      }
    }
  }
  if (count < 2) {
    return false;
  }

  int start = rand() % count;
  int button = (start + 1 + rand() % (count - 1)) % count;
  int index = 0;
  for (int i = 1; i < map->height - 1; i++) {
    for (int j = 1; j < middle; j++) {
      if (map->cells[i][j] != '+') {
        continue;
      }
      map->cells[i][j] = '.';
      if (index == start) {
        player->y = i;
        player->x = j;
        map->cells[i][j] = 'D';
      } else if (index == button) {
        map->cells[i][j] = '!';
      }
      index++;
    }
  }
  return place_exit(map, loot);
}

struct Map* generate_map(struct Player* player, int floor_number, const struct Loot* loot) {
  int rows = MIN_TOWER_SIZE + rand() % (MAX_TOWER_SIZE - MIN_TOWER_SIZE + 1);
  int columns = MIN_TOWER_SIZE + 2 * (rand() % ((MAX_TOWER_SIZE - MIN_TOWER_SIZE) / 2 + 1));
  if (rows == MIN_TOWER_SIZE && columns == MIN_TOWER_SIZE) {
    rows++;
  }
  if (loot && loot->floor_number != floor_number) {
    loot = NULL;
  }
  if (loot) {
    const int min_width = 9;
    if (rows < loot->y + 2) {
      rows = loot->y + 2;
    }
    while (columns < min_width || columns <= loot->x + 1 || columns / 2 == loot->x) {
      columns = MIN_TOWER_SIZE + 2 * (rand() % ((MAX_TOWER_SIZE - MIN_TOWER_SIZE) / 2 + 1));
    }
  }
  struct Map* map = init_map(rows, columns);
  if (!map) {
    puts("Не хватило памяти для карты");
    return NULL;
  }
  map->floor_number = floor_number;
  map->mirror_active = true;
  do {
    fill_room(map);
  } while (!place_stairs(map, player, loot) || (loot && map->cells[loot->y][loot->x] != '.'));
  if (loot) {
    map->cells[loot->y][loot->x] = 'X';
  }
  if (!generate_entities(map)) {
    puts("Не удалось создать объекты этажа");
    free_map(map);
    return NULL;
  }
  return map;
}
