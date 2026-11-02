#include "marnie.h"

Marnie::Marnie(uint16_t id, uint16_t x, uint16_t y):
        NPC(id, "Marnie", x, y, "Hola, querido! Busco buenos hogares para mis animales.",
            {"/consultar_catalogo", "/comprar <animal> <cantidad>",
             "/vender <animal> <cantidad>"}) {}
