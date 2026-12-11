#include "map.h"
#include "save.h"
#include <errno.h>
#include <string.h>
#include "utils.h"
#include <stdlib.h>
#include <windows.h>

enum Menu { EXIT_GAME, CREATE_PLAYER, CARD, TIME_MENU, GIVE, REMOVE, NEIGHBOURS, FIND, DIARY, IMPORT, TOWER, SAVE_GAME, LOAD_GAME, STATISTICS };

static int show_menu(const struct Player* player) {
  system("cls");
  if (player) {
    printf("Фермер: %s\n", player->name);
  }
  puts("[0] Выход");
  puts("[1] Создать / пересоздать персонажа");
  puts("[2] Карточка персонажа и инвентарь");
  puts("[3] Время и отдых");
  puts("[4] Положить предмет в слот");
  puts("[5] Выбросить предмет");
  puts("[6] Соседние ячейки");
  puts("[7] Найти предмет по названию");
  puts("[8] Записать в дневник");
  puts("[9] Загрузить карту");
  puts("[10] Отправиться в приключение");
  puts("[S] Сохранить   [L] Загрузить   [P] Статистика");
  char line[BUFFER_SIZE];
  printf("\nВыберите пункт: ");
  while (read_text(line, sizeof(line))) {
    if (!line[1]) {
      switch (line[0]) {
        case 'S': case 's': return SAVE_GAME;
        case 'L': case 'l': return LOAD_GAME;
        case 'P': case 'p': return STATISTICS;
      }
    }
    char* end;
    errno = 0;
    long choice = strtol(line, &end, 10);
    if (!errno && end != line && !*end && choice >= EXIT_GAME && choice <= TOWER) {
      return (int)choice;
    }
    printf("Введи номер пункта, S, L или P: ");
  }
  return EXIT_GAME;
}

static void main_menu(const struct Items* items, const char* path) {
  struct Player* player = NULL;
  struct World world = {.day = 1, .hour = MORNING};
  change_weather(&world);
  if (path && !load_game(path, &player, &world, items)) {
    pause_screen();
  }
  while (true) {
    int choice = show_menu(player);
    if (choice <= EXIT_GAME) {
      break;
    }
    system("cls");
    if (!player && choice != CREATE_PLAYER && choice != IMPORT && choice != LOAD_GAME) {
      puts("Сначала создай персонажа в пункте 1");
    } else {
      switch (choice) {
        case CREATE_PLAYER:
          create_player(&player);
          break;
        case SAVE_GAME:
          save_game(player, &world);
          break;
        case LOAD_GAME:
          load_game(SAVE_FILE, &player, &world, items);
          break;
        case STATISTICS:
          show_statistics(player);
          break;
        case CARD:
          player_card(player, items, &world);
          break;
        case TIME_MENU:
          change_time(player, &world);
          break;
        case GIVE:
        case REMOVE:
          change_slot(player, items, choice == REMOVE);
          break;
        case NEIGHBOURS:
          items_is_neighbours(player, items);
          break;
        case FIND:
          find_item_by_name(player, items);
          break;
        case DIARY:
          diary_export(player, items, &world);
          break;
        case IMPORT:
          map_import();
          break;
        case TOWER:
          adventures(player, &world, items);
          break;
      }
    }
    if (feof(stdin) || ferror(stdin)) {
      break;
    }
    pause_screen();
  }
  free_player(player);
}

int main(int argc, char** argv) {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
  if (argc > 2) {
    fprintf(stderr, "Запуск: %s [файл сохранения]\n", argv[0]);
    return EXIT_FAILURE;
  }
  init_random();
  struct Items items = {0};
  if (!items_list_import(&items)) {
    return EXIT_FAILURE;
  }
  main_menu(&items, argc == 2 ? argv[1] : NULL);
  free_items_names(&items);
  return EXIT_SUCCESS;
}
