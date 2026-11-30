#ifndef CAMERA_RENDERER_H
#define CAMERA_RENDERER_H

#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/dtos.h"
#include "../../common_src/protocol_constants.h"
#include "../../common_src/tile_catalog.h"
#include "../../common_src/world_map.h"
#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"

#include "i_renderer.h"
#include "player_sprite.h"

using namespace Protocol_constants;

class CameraRenderer: public IRenderer {
private:
    SDL2pp::Renderer& renderer;
    TextureManager& texture_manager;
    GameState& game_state;
    int my_id;
    const WorldMap& world_map;
    TileCatalog catalog;
    PlayerSprite player_sprite;  // dibujo del jugador con su skin (compartido con el mapa)
    SDL2pp::Font player_name_font;
    std::unordered_map<size_t, SDL2pp::Texture> zone_backgrounds;
    bool can_cache_backgrounds = false;
    int max_texture_width = 0;
    int max_texture_height = 0;

    int render_direction(std::string direction) const;
    const char* texture_path_for_entity(const EntityRender& entity) const;
    void set_color_entity(SDL2pp::Texture& texture, EntityRender entity) const;

    void draw_tile(uint16_t tile_id, const SDL2pp::Rect& destination);
    void draw_fence(const Zone& zone, int tile_x, int tile_y, const SDL2pp::Rect& destination);
    // Suelo con bordes (autotile del catalogo): cada cuarto de la baldosa toma la pieza de orilla
    // que le corresponde segun sus vecinos, igual que MapCanvas::drawGround en el editor.
    void draw_ground(const Zone& zone, int tile_x, int tile_y, const SDL2pp::Rect& destination);
    void render_map(const Zone& zone, const SDL2pp::Rect& camera);
    SDL2pp::Texture* zone_background(size_t zone_index, const Zone& zone);
    void render_background(size_t zone_index, const Zone& zone, const SDL2pp::Rect& camera);
    void render_map_entities(const Zone& zone, const SDL2pp::Rect& camera);

    // Rectangulo a donde se dibuja una entidad del mapa: apoyada en la base de su huella y centrada
    // en ancho.
    SDL2pp::Rect map_entity_area(const EntityPlacement& entity) const;
    void render_map_entity(const EntityPlacement& entity, const SDL2pp::Rect& camera);

    // Vuelve a dibujar las entidades que tienen un personaje detras, para que lo tapen (copas de
    // arboles, techos).
    void render_entities_in_front(const Zone& zone,
                                  const std::unordered_map<int, EntityRender>& entities,
                                  const SDL2pp::Rect& camera);

    void render_bed(const EntityRender& bed, const SDL2pp::Rect& camera);
    void render_furniture(const EntityRender& furniture, const SDL2pp::Rect& camera);
    void render_selection(const EntityRender& entity, const SDL2pp::Rect& camera);
    void render_soil(const EntityRender& soil, const SDL2pp::Rect& camera);
    void render_crop(const EntityRender& soil, int x, int y);
    void render_thirst_marker(int x, int y);
    int crop_row(uint8_t seed) const;

    void render_pj(EntityRender entity, SDL2pp::Texture& texture, const SDL2pp::Rect& camera);
    bool is_damage_flash_active(const EntityRender& entity) const;
    bool is_walking(const EntityRender& entity) const;
    int walk_frame_column(const EntityRender& entity) const;
    int foot_y(const EntityRender& entity) const;
    void render_player(const EntityRender& player, const SDL2pp::Rect& camera);
    void render_player_name(const EntityRender& player, const SDL2pp::Rect& camera);

    SDL_Color calc_enemy_health_bar(const float health_ratio);
    EnemySprite sprite_for_enemy(uint8_t kind) const;
    int max_hp_for_enemy(uint8_t kind) const;
    void render_vampire_death(const EntityRender& enemy, const SDL2pp::Rect& camera);
    void render_enemy(const EntityRender& enemy, const SDL2pp::Rect& camera);
    void render_animal(const EntityRender& animal, const SDL2pp::Rect& camera);
    void render_milk_bubble(const SDL2pp::Rect& cow);
    void fill_rounded_rect(const SDL2pp::Rect& rect, const SDL_Color& colour);

    void render_loot(const SDL2pp::Rect& camera);
    void render_selected_item(const EntityRender& player, const SDL2pp::Rect& camera);
    void render_tool_swing(const EntityRender& player, uint16_t item_id,
                           std::chrono::steady_clock::time_point swing_start,
                           const SDL2pp::Rect& camera);

    void render_rock(const EntityRender& rock, const SDL2pp::Rect& camera);
    void render_flame(const EntityRender& flame, const SDL2pp::Rect& camera);
    void render_spikes(const EntityRender& trap, const SDL2pp::Rect& camera);
    void render_flamethrower(const EntityRender& trap, const SDL2pp::Rect& camera);

    void render_camera_filter();

public:
    CameraRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                   GameState& game_state, int id, const WorldMap& world_map);
    ~CameraRenderer() = default;

    void render() override;
};

#endif
