#include "../server_src/game/model/bundles/combat_conditions.h"

#include <gtest/gtest.h>

#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

namespace {
KillInfo kill(uint16_t player, uint8_t kind, uint16_t enemy, uint16_t group, uint8_t depth) {
    return KillInfo{.player_id = player,
                    .kind = kind,
                    .enemy_id = enemy,
                    .group_id = group,
                    .depth = depth};
}
}  // namespace

TEST(ConsecutiveRoomsKills, TresEsqueletosEnNivelesSeguidos) {
    ConsecutiveRoomsKills skeletons("Esqueletos", MONSTER_SKELETON, 3);
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 10, 10, 0));
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 11, 11, 0));
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 20, 20, 1));
    EXPECT_FALSE(skeletons.is_complete());
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 30, 30, 2));
    EXPECT_TRUE(skeletons.is_complete());
}

TEST(ConsecutiveRoomsKills, SaltearUnNivelReiniciaLaRacha) {
    ConsecutiveRoomsKills skeletons("Esqueletos", MONSTER_SKELETON, 3);
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 10, 10, 0));
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 20, 20, 1));
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 40, 40, 3));
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 50, 50, 4));
    EXPECT_FALSE(skeletons.is_complete());
}

TEST(ConsecutiveRoomsKills, NoSeSumanJugadoresDistintos) {
    ConsecutiveRoomsKills skeletons("Esqueletos", MONSTER_SKELETON, 3);
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 10, 10, 0));
    skeletons.record_kill(kill(2, MONSTER_SKELETON, 20, 20, 1));
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 30, 30, 2));
    EXPECT_FALSE(skeletons.is_complete());
}

TEST(SameGroupKills, LaParejaDeVampirosCompleta) {
    SameGroupKills vampires("Vampiros", {MONSTER_VAMPIRE_FEMALE, MONSTER_VAMPIRE_MALE}, 2);
    vampires.record_kill(kill(1, MONSTER_VAMPIRE_FEMALE, 4, 4, 2));
    vampires.record_kill(kill(1, MONSTER_VAMPIRE_MALE, 5, 4, 2));
    EXPECT_TRUE(vampires.is_complete());
}

TEST(SameGroupKills, MatarDosVecesAlMismoVampiroNoCompleta) {
    SameGroupKills vampires("Vampiros", {MONSTER_VAMPIRE_FEMALE, MONSTER_VAMPIRE_MALE}, 2);
    vampires.record_kill(kill(1, MONSTER_VAMPIRE_FEMALE, 4, 4, 2));
    vampires.record_kill(kill(1, MONSTER_VAMPIRE_FEMALE, 4, 4, 2));
    EXPECT_FALSE(vampires.is_complete());
}

TEST(SameGroupKills, OrcosDeManadasDistintasNoSeSuman) {
    SameGroupKills orcs("Orcos", {MONSTER_ORC}, 4);
    orcs.record_kill(kill(1, MONSTER_ORC, 1, 1, 0));
    orcs.record_kill(kill(1, MONSTER_ORC, 2, 1, 0));
    orcs.record_kill(kill(1, MONSTER_ORC, 3, 1, 0));
    orcs.record_kill(kill(1, MONSTER_ORC, 9, 9, 0));
    EXPECT_FALSE(orcs.is_complete());
    orcs.record_kill(kill(1, MONSTER_ORC, 4, 1, 0));
    EXPECT_TRUE(orcs.is_complete());
}

TEST(SameGroupKills, IgnoraOtrosEnemigos) {
    SameGroupKills orcs("Orcos", {MONSTER_ORC}, 1);
    orcs.record_kill(kill(1, MONSTER_SKELETON, 1, 1, 0));
    EXPECT_FALSE(orcs.is_complete());
}

TEST(SameGroupKills, AvisaElProgresoDelJugador) {
    SameGroupKills orcs("Orcos de la misma manada", {MONSTER_ORC}, 2);
    EXPECT_EQ(orcs.record_kill(kill(1, MONSTER_ORC, 1, 1, 0)), "Orcos de la misma manada: 1/2");
    EXPECT_EQ(orcs.record_kill(kill(1, MONSTER_ORC, 2, 1, 0)),
              "Orcos de la misma manada: 2/2 - condicion cumplida!");
    EXPECT_EQ(orcs.record_kill(kill(1, MONSTER_ORC, 3, 1, 0)), std::nullopt);
}

TEST(ConsecutiveRoomsKills, AvisaCuandoSeReiniciaLaRacha) {
    ConsecutiveRoomsKills skeletons("Esqueletos en niveles seguidos", MONSTER_SKELETON, 3);
    skeletons.record_kill(kill(1, MONSTER_SKELETON, 10, 10, 0));
    EXPECT_EQ(skeletons.record_kill(kill(1, MONSTER_SKELETON, 20, 20, 4)),
              "Esqueletos en niveles seguidos: 1/3");
}

TEST(SurviveRoom, SeCompletaAlSobrevivirUnCuarto) {
    SurviveRoom skull("Calavera");
    EXPECT_FALSE(skull.is_complete());
    skull.record_room_survived(1);
    EXPECT_TRUE(skull.is_complete());
}
