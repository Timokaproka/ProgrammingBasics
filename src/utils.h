#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>
#include <stdio.h>

#define BUFFER_SIZE 256

void init_random(void);
void pause_screen(void);
int read_direction(void);
int interval(int min, int max);
bool read_text(char* text, int size);
void free_structure(void* address);

#endif
