#ifndef WORLD_H
#define WORLD_H

#define MORNING 8
#define NIGHT 2
#define HOURS_IN_DAY 24

enum WeatherType { CLEAR, RAIN, FOG, HURRICANE, WEATHER_COUNT };

struct Weather {
  enum WeatherType type;
  int temperature;
  int wind;
};

struct World {
  int day;
  int hour;
  struct Weather weather;
};

void change_weather(struct World* world);
void show_time(const struct World* world);
int hours_left(const struct World* world);
void wait_hours(struct World* world, int hours);
void next_day(struct World* world);

#endif
