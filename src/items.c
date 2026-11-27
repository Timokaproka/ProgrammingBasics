#include "items.h"
#include "utils.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static bool items_list_export(void) {
  const char* names[STANDARD_ITEMS] = {
    "Пусто", "Дерево", "Камень", "Семена", "Железо",
    "Яблоко", "Деньга", "Палка", "Веревка", "Удочка"
  };
  FILE* file = fopen("items.txt", "w");
  if (!file) {
    return false;
  }
  for (int i = 0; i < STANDARD_ITEMS; i++) {
    fprintf(file, "%d %s\n", i, names[i]);
  }
  return fclose(file) == 0;
}

void free_items_names(struct Items* items) {
  for (int i = 0; i < items->count; i++) {
    free(items->names[i]);
  }
  free(items->names);
  *items = (struct Items){0};
}

static bool save_item(struct Items* items, char* line) {
  char* end;
  errno = 0;
  long id = strtol(line, &end, 10);
  if (errno || end == line || id < 0 || id >= items->count || items->names[id] ||
      (*end != ' ' && *end != '\t')) {
    return false;
  }
  end += strspn(end, " \t");
  end[strcspn(end, "\r\n")] = '\0';
  if (!*end) {
    return false;
  }
  int size = (int)strlen(end) + 1;
  if (size > items->name_size) {
    items->name_size = size;
  }
  items->names[id] = strdup(end);
  return items->names[id] != NULL;
}

static bool read_items(FILE* file, struct Items* items) {
  int c, last = '\n', count = 0;
  while ((c = fgetc(file)) != EOF) {
    if (last == '\n') {
      count++;
    }
    last = c;
  }
  if (ferror(file) || count < STANDARD_ITEMS) {
    return false;
  }
  rewind(file);
  items->names = calloc(count, sizeof(char*));
  if (!items->names) {
    return false;
  }
  items->count = count;
  int size = BUFFER_SIZE;
  char* line = malloc(size);
  int loaded = 0;
  while (line && fgets(line, size, file)) {
    while (!strchr(line, '\n') && !feof(file)) {
      if (size > INT_MAX / 2) {
        free(line);
        return false;
      }
      char* temp = realloc(line, size * 2);
      if (!temp) {
        free(line);
        return false;
      }
      line = temp;
      size *= 2;
      int length = (int)strlen(line);
      if (!fgets(line + length, size - length, file)) {
        break;
      }
    }
    if (!save_item(items, line)) {
      break;
    }
    loaded++;
  }
  free(line);
  return loaded == count && !ferror(file);
}

bool items_list_import(struct Items* items) {
  FILE* file = fopen("items.txt", "r");
  if (!file && errno == ENOENT && items_list_export()) {
    file = fopen("items.txt", "r");
  }
  if (!file) {
    perror("items.txt");
    return false;
  }
  bool success = read_items(file, items);
  fclose(file);
  if (!success) {
    free_items_names(items);
    puts("Не удалось загрузить items.txt. Проверь названия и ID предметов.");
  }
  return success;
}
