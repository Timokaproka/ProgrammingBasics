#include "map.h"
#include "utils.h"
#include <stdlib.h>
#include <windows.h>

enum Menu { EXIT_GAME, CREATE_PLAYER, CARD, TIME_MENU, GIVE, REMOVE, NEIGHBOURS, FIND, DIARY, IMPORT, TOWER };

static int show_menu(void) {
  system("cls");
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
  printf("\nВыберите пункт: ");
  return interval(EXIT_GAME, TOWER);
}

static void main_menu(const struct Items* items) {
  struct Player* player = NULL;
  struct World world = {.day = 1, .hour = MORNING};
  change_weather(&world);
  while (true) {
    int choice = show_menu();
    if (choice <= EXIT_GAME) {
      break;
    }
    system("cls");
    if (!player && choice != CREATE_PLAYER && choice != IMPORT) {
      puts("Сначала создай персонажа в пункте 1");
    } else {
      switch (choice) {
        case CREATE_PLAYER:
          create_player(&player);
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
  free_structure(player);
}

int main(void) {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
  init_random();
  struct Items items = {0};
  if (!items_list_import(&items)) {
    return EXIT_FAILURE;
  }
  main_menu(&items);
  free_items_names(&items);
  return EXIT_SUCCESS;
}
