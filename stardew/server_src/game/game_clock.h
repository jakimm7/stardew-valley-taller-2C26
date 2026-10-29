#ifndef GAME_CLOCK_H
#define GAME_CLOCK_H

#include <cstdint>

struct DayTime {
    int current_day;
    int hour;
    int minute;
};

class GameClock {
private:
    int current_ticks;
    int current_day;
    int ticks_per_second;
    uint16_t real_minutes_per_day;
public:
    GameClock(int ticks_per_second, uint16_t real_minutes_per_day);

    void update_time(int ticks_to_advance);
    DayTime get_day_time() const;
    bool is_day_over() const;
    void start_new_day();

};

#endif
