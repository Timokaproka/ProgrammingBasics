#include "world.h"
#include <stdio.h>
#include <stdlib.h>

void change_weather(struct World* world) {
  const int min_wind[] = {0, 5, 0, 33};
  const int max_wind[] = {5, 18, 3, 45};
  const int min_temperature = 5, max_temperature = 30;
  enum WeatherType type = rand() % WEATHER_COUNT;
  world->weather.type = type;
  world->weather.temperature = min_temperature + rand() % (max_temperature - min_temperature + 1);
  world->weather.wind = min_wind[type] + rand() % (max_wind[type] - min_wind[type] + 1);
}

void show_time(const struct World* world) {
  const char* names[] = {"Ясно", "Ливень", "Туман", "Ураган"};
  printf("День %d, %02d:00 | %s, %d °C, ветер %d м/с\n", world->day, world->hour,
         names[world->weather.type], world->weather.temperature, world->weather.wind);
}

int hours_left(const struct World* world) {
  return (NIGHT - world->hour + HOURS_IN_DAY) % HOURS_IN_DAY;
}

void wait_hours(struct World* world, int hours) {
  if (hours < 1 || hours > hours_left(world)) {
    return;
  }
  world->hour += hours;
  if (world->hour >= HOURS_IN_DAY) {
    world->hour -= HOURS_IN_DAY;
    world->day++;
    change_weather(world);
  }
}

void next_day(struct World* world) {
  world->day++;
  world->hour = MORNING;
  change_weather(world);
}
