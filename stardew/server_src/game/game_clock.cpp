#include "game_clock.h"

#include <array>

constexpr int DAY_GAME_MINUTES = 1200;  // de 6 a 2 son 20 hs = 1200 minutos
constexpr int START_HOUR = 6;
constexpr std::array<const char*, 7> WEEK_DAYS = {"Monday", "Tuesday",  "Wednesday", "Thursday",
                                                  "Friday", "Saturday", "Sunday"};

GameClock::GameClock(int ticks_per_second, uint16_t real_minutes_per_day):
        ticks_today(0),
        current_day(1),
        ticks_per_day(ticks_per_second * 60 * real_minutes_per_day) {}

void GameClock::update_time(int ticks_to_advance) {
    if ((ticks_today + ticks_to_advance) <= ticks_per_day) {
        ticks_today += ticks_to_advance;
    } else {
        ticks_today = ticks_per_day;
    }
}

DayTime GameClock::get_day_time() const {
    int elapsed_minutes = (ticks_today * DAY_GAME_MINUTES) / ticks_per_day;
    DayTime dt;
    dt.day = this->current_day;
    dt.day_string = WEEK_DAYS[(this->current_day - 1) % WEEK_DAYS.size()];
    dt.hour = (START_HOUR + elapsed_minutes / 60) % 24;
    dt.minute = elapsed_minutes % 60;

    return dt;
}

bool GameClock::is_day_over() const { return this->ticks_today == this->ticks_per_day; }

void GameClock::start_new_day() {
    this->current_day++;
    this->ticks_today = 0;
}
