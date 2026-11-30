#include "map_render.h"

#include <algorithm>
#include <string>

#include <SDL2/SDL_image.h>  // Se usa SDL2 para cargar imagenes con formato png

#include "../../common_src/map_constants.h"
#include "../../common_src/map_types.h"
#include "../sdl_constants.h"

using namespace SDL_Constants;
using namespace MapConstants;

MapRender::MapRender(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                     GameState& game_state, const WorldMap& world_map, int my_id):
        renderer(renderer),
        game_state(game_state),
        world_map(world_map),
        catalog(TileCatalog::load("assets/tiles.toml")),
        font(CHAT_FONT_PATH, FONT_SIZE),
        paper(renderer, SDL2pp::Surface(IMG_Load(PAPER_PATH))),
        player_sprite(renderer, texture_manager),
        my_id(my_id) {}

const EntityPlacement* MapRender::find_entity(const Zone& zone, const std::string& type) {
    for (const EntityPlacement& e: zone.get_entities())
        if (e.type == type)
            return &e;
    return nullptr;
}

SDL_Color MapRender::with_alpha(const Rgb& c, Uint8 alpha) {
    return SDL_Color{static_cast<Uint8>(c.r), static_cast<Uint8>(c.g), static_cast<Uint8>(c.b),
                     alpha};
}

void MapRender::fill(const SDL2pp::Rect& rect, SDL_Color color) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(rect);
}

void MapRender::draw_text(const std::string& text, int x, int y, SDL_Color color) {
    SDL2pp::Texture texture(renderer, font.RenderText_Blended(text, color));
    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(x, y, texture.GetWidth(), texture.GetHeight()));
}

SDL2pp::Rect MapRender::cell_rect(const ZoneView& view, int x, int y, int w, int h) const {
    return SDL2pp::Rect(view.x + x * view.cell, view.y + y * view.cell, w * view.cell,
                        h * view.cell);
}

void MapRender::draw_zone(const ZoneView& view) {
    const Zone& zone = *view.zone;
    for (int y = 0; y < zone.get_rows(); ++y) {
        for (int x = 0; x < zone.get_cols(); ++x) {
            const uint16_t object = zone.object_at(x, y);
            const TileDef* tile =
                    catalog.find_tile(object != EMPTY_TILE ? object : zone.ground_at(x, y));
            fill(cell_rect(view, x, y, 1, 1), with_alpha(tile ? tile->color : Rgb{}, TILE_ALPHA));
        }
    }
    for (const EntityPlacement& e: zone.get_entities()) {
        const EntityDef* def = catalog.find_entity(e.type);
        if (!def || e.type.rfind("npc_", 0) == 0)
            continue;
        fill(cell_rect(view, e.x, e.y, e.w, e.h), with_alpha(def->color, 255));
    }
}

void MapRender::draw_points_of_interest(const ZoneView& view) {
    for (const PointOfInterest& point: POINTS_OF_INTEREST) {
        const EntityPlacement* e = find_entity(*view.zone, point.type);
        if (!e)
            continue;
        const SDL2pp::Rect area = cell_rect(view, e->x, e->y, e->w, e->h);
        renderer.SetDrawColor(TEXT.r, TEXT.g, TEXT.b, 255);
        renderer.DrawRect(area);
        renderer.DrawRect(SDL2pp::Rect(area.x + 1, area.y + 1, area.w - 2, area.h - 2));
    }
}

// Los nombres de los puntos de interes van al final, encima de las caras, con un fondo claro:
// asi se leen aunque haya un jugador justo ahi.
void MapRender::draw_point_labels(const ZoneView& view) {
    for (const PointOfInterest& point: POINTS_OF_INTEREST) {
        const EntityPlacement* e = find_entity(*view.zone, point.type);
        if (!e)
            continue;
        const SDL2pp::Rect area = cell_rect(view, e->x, e->y, e->w, e->h);
        SDL2pp::Texture label(renderer, font.RenderText_Blended(point.label, TEXT));
        const SDL2pp::Rect text(area.x, std::max(0, area.y - label.GetHeight() - 4),
                                label.GetWidth(), label.GetHeight());
        fill(SDL2pp::Rect(text.x - 3, text.y - 1, text.w + 6, text.h + 2), LABEL_BACKGROUND);
        renderer.Copy(label, SDL2pp::NullOpt, text);
    }
}

bool MapRender::draw_player_by_zone(const Zone& zone, const ZoneView& farm, const ZoneView& town,
                                    const ZoneView*& view, int& tile_x, int& tile_y,
                                    std::string& inside, const std::string& name,
                                    const PlayerLocationDTO& player) {
    if (&zone == farm.zone || &zone == town.zone) {
        view = &zone == farm.zone ? &farm : &town;
        tile_x = (player.pos_x + PLAYER_WIDTH / 2) / TILE_SIZE;
        tile_y = (player.pos_y + PLAYER_HEIGHT - 1) / TILE_SIZE;
        return true;
    }
    const char* door = nullptr;
    std::string place;
    if (zone.get_id() == HOME_ZONE_ID) {
        view = &farm;
        door = CABIN;
        place = "casa";
    } else if (zone.get_id() == MARKET_ZONE_ID) {
        view = &town;
        door = MARKET_BUILDING;
        place = "mercado";
    } else if (zone.get_id() == COMMUNITY_CENTER_ZONE_ID) {
        view = &town;
        door = COMMUNITY_CENTER_BUILDING;
        place = "centro comunitario";
    } else if (zone.get_kind() == ZoneKind::Mine) {
        view = &town;
        door = MINE_ENTRANCE;
        place = "mina, piso " + std::to_string(zone.get_level());
    }
    const EntityPlacement* e = door ? find_entity(*view->zone, door) : nullptr;
    if (!e)
        return false;
    tile_x = e->x + e->w / 2;
    tile_y = e->y + e->h - 1;
    inside += (inside.empty() ? "" : "   ") + name + ": " + place;
    return true;
}

void MapRender::draw_players(const ZoneView& farm, const ZoneView& town, int footer_y) {
    std::string inside;
    for (const PlayerLocationDTO& player: game_state.get_player_locations()) {
        if (player.zone >= world_map.zone_count())
            continue;
        const Zone& zone = world_map.get_zone(player.zone);
        const bool me = player.player_id == my_id;
        const std::string name =
                player.name.empty() ? "J" + std::to_string(player.player_id) : player.name;

        const ZoneView* view = nullptr;
        int tile_x = 0;
        int tile_y = 0;
        if (!draw_player_by_zone(zone, farm, town, view, tile_x, tile_y, inside, name, player))
            continue;
        const SDL2pp::Rect cell = cell_rect(*view, tile_x, tile_y, 1, 1);
        draw_face(player, name, cell.x + cell.w / 2, cell.y + cell.h / 2, me);
    }
    if (!inside.empty())
        draw_text("Adentro: " + inside, farm.x, footer_y, TEXT);
}

void MapRender::draw_face(const PlayerLocationDTO& player, const std::string& name, int center_x,
                          int center_y, bool me) {
    const SDL2pp::Rect box(center_x - FACE_BOX_W / 2, center_y - FACE_BOX_H / 2, FACE_BOX_W,
                           FACE_BOX_H);
    const SDL2pp::Rect body(box.x + (FACE_BOX_W - SPRITE_SOURCE_WIDTH * FACE_SCALE) / 2,
                            box.y + FACE_TOP * FACE_SCALE, SPRITE_SOURCE_WIDTH * FACE_SCALE,
                            SPRITE_SOURCE_HEIGHT * FACE_SCALE);
    renderer.SetClipRect(box);
    player_sprite.draw(player.skin, DOWN_MOVEMENT_STR, body, SDL_Color{255, 255, 255, 255});
    renderer.SetClipRect(SDL2pp::NullOpt);

    draw_text(me ? name + " (vos)" : name, box.x, box.y + box.h + 4, TEXT);
}

void MapRender::draw_map_footer(const ZoneView& farm_view, const ZoneView& town_view,
                                const Zone* farm, const Zone* town, const int cell) {
    const int footer_y = farm_view.y + std::max(farm->get_rows(), town->get_rows()) * cell + 8;
    draw_text("Granja", farm_view.x, footer_y, TEXT);
    draw_text("Pueblo", town_view.x, footer_y, TEXT);
    draw_players(farm_view, town_view, footer_y + FONT_SIZE + 8);
    for (const ZoneView& view: {farm_view, town_view})
        draw_point_labels(view);  // al final: encima de las caras
}

void MapRender::render() {
    if (!game_state.is_world_map_open())
        return;
    const Zone* farm = world_map.find_zone(FARM_ZONE_ID);
    const Zone* town = world_map.find_zone(TOWN_ZONE_ID);
    if (!farm || !town)
        return;

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    fill(SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT), SDL_Color{0, 0, 0, 160});
    const SDL2pp::Rect panel(PANEL_MARGIN, PANEL_MARGIN, WINDOW_WIDTH - 2 * PANEL_MARGIN,
                             WINDOW_HEIGHT - 2 * PANEL_MARGIN);
    renderer.Copy(paper, SDL2pp::NullOpt, panel);
    draw_text("Mapa (M o Esc para cerrar)", panel.x + PANEL_PADDING, panel.y + PANEL_MARGIN, TEXT);

    const int area_w = panel.w - 2 * PANEL_PADDING - ZONE_GAP;
    const int area_h = panel.h - TITLE_HEIGHT - FOOTER_HEIGHT;
    const int cell = std::max(1, std::min(area_w / (farm->get_cols() + town->get_cols()),
                                          area_h / std::max(farm->get_rows(), town->get_rows())));
    const ZoneView farm_view{farm, panel.x + PANEL_PADDING, panel.y + TITLE_HEIGHT, cell};
    const ZoneView town_view{town, farm_view.x + farm->get_cols() * cell + ZONE_GAP, farm_view.y,
                             cell};

    for (const ZoneView& view: {farm_view, town_view}) {
        draw_zone(view);
        draw_points_of_interest(view);
    }

    draw_map_footer(farm_view, town_view, farm, town, cell);
}
