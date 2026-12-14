#ifndef SAVE_H
#define SAVE_H

#include "player.h"
#include <stdio.h>

#define SAVE_FILE "save.txt"

bool read_line(FILE* file, char* line, int size);
bool read_numbers(FILE* file, int* numbers, int count);
bool end_of_file(FILE* file);
bool finish_file(FILE* file, const char* temp, const char* path);
void save_game(const struct Player* player, const struct World* world);
bool load_game(const char* path, struct Player** player, struct World* world, const struct Items* items);

#endif
