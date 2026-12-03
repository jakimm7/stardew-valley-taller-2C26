#include <memory>

#include <gtest/gtest.h>

#include "../server_src/game/model/enemies/vampire_female.h"
#include "../server_src/game/model/enemies/vampire_male.h"

namespace {
const EnemyStats FEMALE_STATS{.hp = 80, .damage = 8};
const EnemyStats MALE_STATS{.hp = 100, .damage = 15};
constexpr float SPEED_FACTOR = 1.5f;
constexpr float FRENZY = 2.0f;
}  // namespace

TEST(VampireTest, SinFrenesiUsanSusValoresBase) {
    VampireFemale female(0, 0, 0, 0, FEMALE_STATS, SPEED_FACTOR, FRENZY);
    VampireMale male(1, 0, 0, 0, MALE_STATS, FRENZY);
    female.pair_with(male);

    EXPECT_FLOAT_EQ(female.speed_factor(), SPEED_FACTOR);
    EXPECT_EQ(male.melee_damage(), 15);
    EXPECT_FALSE(female.in_frenzy());
    EXPECT_FALSE(male.in_frenzy());
}

TEST(VampireTest, SiMuereLaVampiraElVampiroPegaElDoble) {
    VampireFemale female(0, 0, 0, 0, FEMALE_STATS, SPEED_FACTOR, FRENZY);
    VampireMale male(1, 0, 0, 0, MALE_STATS, FRENZY);
    female.pair_with(male);

    female.take_damage(FEMALE_STATS.hp);

    EXPECT_TRUE(male.in_frenzy());
    EXPECT_EQ(male.melee_damage(), 30);
}

TEST(VampireTest, SiMuereElVampiroLaVampiraVaElDobleDeRapido) {
    VampireFemale female(0, 0, 0, 0, FEMALE_STATS, SPEED_FACTOR, FRENZY);
    VampireMale male(1, 0, 0, 0, MALE_STATS, FRENZY);
    female.pair_with(male);

    male.take_damage(MALE_STATS.hp);

    EXPECT_TRUE(female.in_frenzy());
    EXPECT_FLOAT_EQ(female.speed_factor(), SPEED_FACTOR * FRENZY);
}

TEST(VampireTest, UnGolpeQueNoMataNoActivaElFrenesi) {
    VampireFemale female(0, 0, 0, 0, FEMALE_STATS, SPEED_FACTOR, FRENZY);
    VampireMale male(1, 0, 0, 0, MALE_STATS, FRENZY);
    female.pair_with(male);

    female.take_damage(FEMALE_STATS.hp - 1);

    EXPECT_FALSE(male.in_frenzy());
}

TEST(VampireTest, SiLaParejaSeDestruyeAntesNoQuedaColgada) {
    VampireMale male(1, 0, 0, 0, MALE_STATS, FRENZY);
    {
        auto female =
                std::make_unique<VampireFemale>(0, 0, 0, 0, FEMALE_STATS, SPEED_FACTOR, FRENZY);
        female->pair_with(male);
    }
    male.take_damage(MALE_STATS.hp);

    EXPECT_FALSE(male.in_frenzy());
}

TEST(VampireTest, ReviveConLaVidaLlenaCuandoTerminaElTimer) {
    VampireMale male(1, 0, 0, 0, MALE_STATS, FRENZY);
    male.take_damage(MALE_STATS.hp);
    ASSERT_TRUE(male.is_dead());
    ASSERT_TRUE(male.can_revive());

    male.start_revival(10);
    EXPECT_FALSE(male.advance_revival(9));
    EXPECT_TRUE(male.is_dead());
    EXPECT_TRUE(male.advance_revival(1));

    EXPECT_FALSE(male.is_dead());
    EXPECT_FALSE(male.is_reviving());
    EXPECT_EQ(male.to_entity_dto().hp, MALE_STATS.hp);
}

TEST(VampireTest, SinTimerNoRevive) {
    VampireFemale female(0, 0, 0, 0, FEMALE_STATS, SPEED_FACTOR, FRENZY);
    female.take_damage(FEMALE_STATS.hp);

    EXPECT_FALSE(female.advance_revival(1000));
    EXPECT_TRUE(female.is_dead());
}
