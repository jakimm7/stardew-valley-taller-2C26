#include "game_clock.h"

constexpr int START_HOUR = 6;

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

uint16_t GameClock::minutes_today() const {
    return static_cast<uint16_t>((static_cast<int64_t>(ticks_today) * DAY_MINUTES) / ticks_per_day);
}

DayTime GameClock::get_day_time() const {
    int elapsed_minutes = minutes_today();
    DayTime dt;
    dt.day = this->current_day;
    dt.hour = (START_HOUR + elapsed_minutes / 60) % 24;
    dt.minute = elapsed_minutes % 60;

    return dt;
}

bool GameClock::is_day_over() const { return this->ticks_today == this->ticks_per_day; }

void GameClock::start_new_day() {
    this->current_day++;
    this->ticks_today = 0;
}

void GameClock::set_day(int day) {
    this->current_day = day;
    this->ticks_today = 0;
}
