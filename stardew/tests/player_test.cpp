#include "../server_src/game/player.h"

#include <gtest/gtest.h>

namespace {
constexpr uint16_t MAX_STAT = 100;
constexpr uint8_t EXHAUSTED_PERCENT = 10;
constexpr uint8_t BADLY_HURT_PERCENT = 20;

Player player_with(uint16_t hp, uint16_t energy) {
    Player player(1, "ana", 0, 0, 0, MAX_STAT, MAX_STAT, 0, {});
    player.decrease_hp(MAX_STAT - hp);
    player.spend_energy(MAX_STAT - energy);
    return player;
}
}  // namespace

TEST(Player, EstaAgotadoConLaEnergiaEnElPorcentajeDelConfig) {
    EXPECT_FALSE(player_with(MAX_STAT, EXHAUSTED_PERCENT + 1).is_exhausted(EXHAUSTED_PERCENT));
    EXPECT_TRUE(player_with(MAX_STAT, EXHAUSTED_PERCENT).is_exhausted(EXHAUSTED_PERCENT));
}

TEST(Player, EstaMalheridoConLaVidaEnElPorcentajeDelConfig) {
    EXPECT_FALSE(player_with(BADLY_HURT_PERCENT + 1, MAX_STAT).is_badly_hurt(BADLY_HURT_PERCENT));
    EXPECT_TRUE(player_with(BADLY_HURT_PERCENT, MAX_STAT).is_badly_hurt(BADLY_HURT_PERCENT));
}
