#include <gtest/gtest.h>

#include "../common_src/map_constants.h"
#include "../server_src/game/model/enemies/orc.h"
#include "../server_src/game/model/enemies/skeleton.h"
#include "../server_src/game/model/enemies/skull.h"

using namespace MapConstants;

namespace {
const EnemyStats STATS{.hp = 60, .damage = 10};
auto free_everywhere = [](int, int) { return true; };
}  // namespace

TEST(Knockback, SeAlejaDelJugador) {
    Orc orc(1, 0, 320, 320, STATS, 0.0);
    // Jugador a la izquierda del orco: lo empuja hacia la derecha
    orc.knock_back(300.0f, 320.0f + TILE_SIZE / 2.0f, 12.0f, 6, free_everywhere);
    EXPECT_EQ(orc.get_x(), 332);
    EXPECT_EQ(orc.get_y(), 320);
    EXPECT_TRUE(orc.has_moved());
}

TEST(Knockback, EnDiagonalRecorreLaDistanciaPedida) {
    Orc orc(1, 0, 320, 320, STATS, 0.0);
    const float center = 320.0f + TILE_SIZE / 2.0f;
    orc.knock_back(center - 10.0f, center - 10.0f, 12.0f, 6, free_everywhere);
    const float dx = orc.get_x() - 320.0f;
    const float dy = orc.get_y() - 320.0f;
    EXPECT_GT(dx, 0);
    EXPECT_GT(dy, 0);
    EXPECT_NEAR(std::hypot(dx, dy), 12.0f, 1.5f);
}

TEST(Knockback, FrenaAntesDeUnaBaldosaOcupada) {
    Orc orc(1, 0, 320, 320, STATS, 0.0);  // centro en la baldosa (10, 10)
    auto wall_on_the_right = [](int tile_x, int) { return tile_x <= 10; };
    orc.knock_back(300.0f, 320.0f + TILE_SIZE / 2.0f, 40.0f, 6, wall_on_the_right);
    EXPECT_LT((orc.get_x() + TILE_SIZE / 2) / TILE_SIZE, 11) << "no se metio en la pared";
    EXPECT_GT(orc.get_x(), 320) << "igual retrocedio hasta la pared";
}

TEST(Knockback, QuedaAturdidoLosTicksConfigurados) {
    Orc orc(1, 0, 320, 320, STATS, 0.0);
    orc.knock_back(300.0f, 336.0f, 12.0f, 6, free_everywhere);
    EXPECT_TRUE(orc.tick_stun(3));
    EXPECT_TRUE(orc.tick_stun(3));
    EXPECT_FALSE(orc.tick_stun(1)) << "a los 6 ticks ya se puede mover";
}

TEST(Knockback, SinGolpeNoEstaAturdido) {
    Orc orc(1, 0, 320, 320, STATS, 0.0);
    EXPECT_FALSE(orc.tick_stun(1));
}

TEST(Knockback, LosEsqueletosTambienRetroceden) {
    Skeleton skeleton(1, 0, 320, 320, STATS);
    EXPECT_TRUE(skeleton.can_be_knocked_back());
}

TEST(Knockback, LaCalaveraEstaEnStandBy) {
    Skull skull(1, 0, 320, 320, SkullConfig{});
    EXPECT_FALSE(skull.can_be_knocked_back());
}
