#ifndef VIDEO_SETTINGS_H
#define VIDEO_SETTINGS_H

#include <array>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

class VideoSettings {
private:
    SDL2pp::Window& window;
    int windowed_width;
    int windowed_height;

    static constexpr std::array<SDL_Point, 5> resolutions = {
            SDL_Point{800, 480}, SDL_Point{960, 576}, SDL_Point{1200, 720}, SDL_Point{1440, 864},
            SDL_Point{1600, 960}};

public:
    explicit VideoSettings(SDL2pp::Window& window);

    bool fullscreen() const;
    SDL_Point windowed_size() const;
    void adjust_resolution(int direction);
    void set_fullscreen(bool enabled);
};

#endif
