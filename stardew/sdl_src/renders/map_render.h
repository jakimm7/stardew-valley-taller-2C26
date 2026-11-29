//
// Created by lorenzopuchetta on 22/11/26.
//

#ifndef STARDEW_VALLEY_MAP_RENDER_H
#define STARDEW_VALLEY_MAP_RENDER_H
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/tile_catalog.h"
#include "../../common_src/world_map.h"
#include "../sdl_structs.h"
#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"

#include "i_renderer.h"
#include "player_sprite.h"

class MapRender: public IRenderer {
private:
    SDL2pp::Renderer& renderer;
    GameState& game_state;
    const WorldMap& world_map;
    TileCatalog catalog;
    SDL2pp::Font font;
    SDL2pp::Texture paper;
    PlayerSprite player_sprite;  // la cara de cada jugador, con su skin
    int my_id;

    const EntityPlacement* find_entity(const Zone& zone, const std::string& type);
    SDL_Color with_alpha(const Rgb& c, Uint8 alpha);

    void fill(const SDL2pp::Rect& rect, SDL_Color color);
    void draw_text(const std::string& text, int x, int y, SDL_Color color);
    SDL2pp::Rect cell_rect(const ZoneView& view, int x, int y, int w, int h) const;

    void draw_zone(const ZoneView& view);
    void draw_points_of_interest(const ZoneView& view);
    void draw_point_labels(const ZoneView& view);
    bool draw_player_by_zone(const Zone& zone, const ZoneView& farm, const ZoneView& town,
                             const ZoneView*& view, int& tile_x, int& tile_y, std::string& inside,
                             const std::string& name, const PlayerLocationDTO& player);
    void draw_players(const ZoneView& farm, const ZoneView& town, int footer_y);
    // Cara (sprite recortado a la cabeza) en un marquito de color, con el nombre abajo.
    void draw_face(const PlayerLocationDTO& player, const std::string& name, int center_x,
                   int center_y, bool me);
    void draw_map_footer(const ZoneView& farm_view, const ZoneView& town_view, const Zone* farm,
                         const Zone* town, const int cell);

public:
    MapRender(SDL2pp::Renderer& renderer, TextureManager& texture_manager, GameState& game_state,
              const WorldMap& world_map, int my_id);
    void render() override;
};


#endif  // STARDEW_VALLEY_MAP_RENDER_H
