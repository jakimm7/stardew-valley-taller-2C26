#ifndef CAMERA_RENDERER_H
#define CAMERA_RENDERER_H

#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/dtos.h"
#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"

#include "i_renderer.h"

class CameraRenderer: public IRenderer {
private:
    SDL2pp::Renderer& renderer;
    TextureManager& texture_manager;
    GameState& game_state;
    int my_id;

    int render_direction(std::string direction) const;
    const char* texture_path_for_entity(const EntityRender& entity) const;
    void set_color_entity(int id, SDL2pp::Texture& texture, EntityRender entity) const;

    void render_background(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                           const SDL2pp::Rect& camera) const;

    void render_bed(const EntityRender& bed, const SDL2pp::Rect& camera);
    void render_soil(const EntityRender& soil, const SDL2pp::Rect& camera);
    void render_crop(const EntityRender& soil, int x, int y);
    SDL_Color crop_color(uint8_t seed) const;

    void render_pj(EntityRender entity, int id, SDL2pp::Texture& texture,
                   const SDL2pp::Rect& camera);
    void render_player(const EntityRender& player, int id, const SDL2pp::Rect& camera);

    SDL_Color calc_enemy_health_bar(const float health_ratio);
    void render_enemy(const EntityRender& enemy, const SDL2pp::Rect& camera);

    void render_loot(const SDL2pp::Rect& camera);
    void render_selected_item(const EntityRender& player, const SDL2pp::Rect& camera);

public:
    CameraRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                   GameState& game_state, int id);
    ~CameraRenderer() = default;

    void render() override;
};

#endif
