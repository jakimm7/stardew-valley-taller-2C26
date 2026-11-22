#ifndef GAME_CLOCK_H
#define GAME_CLOCK_H

#include <cstdint>

struct DayTime {
    int day;
    int hour;
    int minute;
};

class GameClock {
private:
    int ticks_today;
    int current_day;
    int ticks_per_day;

public:
    static constexpr int DAY_MINUTES = 1200;  // minutos de juego de un dia: de 6 a 2 son 20 hs

    GameClock(int ticks_per_second, uint16_t real_minutes_per_day);

    void update_time(int ticks_to_advance);
    DayTime get_day_time() const;
    // Minutos de juego pasados desde que empezo el dia (de 0 a DAY_MINUTES).
    uint16_t minutes_today() const;
    bool is_day_over() const;
    void start_new_day();
    void set_day(int day);
};

#endif
