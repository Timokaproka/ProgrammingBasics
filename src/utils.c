#include "utils.h"
#include <ctype.h>
#include <conio.h>
#include <errno.h>
#include <process.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void init_random(void) {
  struct timespec ts;
  uint64_t seed;

  if (timespec_get(&ts, TIME_UTC) == TIME_UTC) {
    seed = (uint64_t)ts.tv_sec ^ (uint64_t)ts.tv_nsec;
  } else {
    seed = (uint64_t)time(NULL);
  }

  seed ^= ((uint64_t)_getpid() << 16);

  srand((unsigned int)seed);
}

int read_direction(void) {
  int key = _getch();
  if (key == 0 || key == 224) {
    _getch();
    return 0;
  }
  return tolower((unsigned char)key);
}

void pause_screen(void) {
  puts("\nНажми любую клавишу...");
  read_direction();
}

bool read_text(char* text, int size) {
  while (fgets(text, size, stdin)) {
    size_t length = strcspn(text, "\r\n");
    if (text[length] == '\0') {
      int next = getchar();
      if (next != '\n' && next != EOF) {
        while (next != '\n' && next != EOF) {
          next = getchar();
        }
        puts("Слишком длинная строка. Введи ещё раз");
        continue;
      }
    }
    text[length] = '\0';
    if (strspn(text, " \t") < length) {
      return true;
    }
    puts("Пустая строка. Введи ещё раз");
  }
  return false;
}

int interval(int min, int max) {
  char line[BUFFER_SIZE];
  while (read_text(line, sizeof(line))) {
    char* end;
    errno = 0;
    long number = strtol(line, &end, 10);
    if (!errno && end != line && *end == '\0' && number >= min && number <= max) {
      return (int)number;
    }
    printf("Введи число от %d до %d: ", min, max);
  }
  return -1;
}

void free_structure(void* address) {
  if (address) {
    char pointer[BUFFER_SIZE];
    snprintf(pointer, sizeof(pointer), "%p", address);
    free(address);
    printf("Память структуры по адресу %s освобождена\n", pointer);
  }
}
