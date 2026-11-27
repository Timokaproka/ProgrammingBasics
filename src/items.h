#ifndef ITEMS_H
#define ITEMS_H

#include <stdbool.h>

enum ItemId { EMPTY_SLOT, WOOD, ROCK, SEEDS, IRON, APPLE, MONEY, STICK, ROPE, ROD, STANDARD_ITEMS };

struct Items {
  char** names;
  int count;
  int name_size;
};

bool items_list_import(struct Items* items);
void free_items_names(struct Items* items);

#endif
