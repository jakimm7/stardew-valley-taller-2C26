#include "video_settings.h"

VideoSettings::VideoSettings(SDL2pp::Window& window):
        window(window), windowed_width(window.GetWidth()), windowed_height(window.GetHeight()) {}

bool VideoSettings::fullscreen() const {
    return (SDL_GetWindowFlags(window.Get()) & SDL_WINDOW_FULLSCREEN) != 0;
}

SDL_Point VideoSettings::windowed_size() const {
    if (fullscreen())
        return {windowed_width, windowed_height};
    return {window.GetWidth(), window.GetHeight()};
}

void VideoSettings::adjust_resolution(int direction) {
    const SDL_Point current = windowed_size();
    SDL_Point selected = direction < 0 ? resolutions.front() : resolutions.back();
    if (direction < 0) {
        for (auto it = resolutions.rbegin(); it != resolutions.rend(); ++it) {
            if (it->x < current.x) {
                selected = *it;
                break;
            }
        }
    } else {
        for (const auto& resolution: resolutions) {
            if (resolution.x > current.x) {
                selected = resolution;
                break;
            }
        }
    }
    windowed_width = selected.x;
    windowed_height = selected.y;
    if (!fullscreen())
        window.SetSize(windowed_width, windowed_height);
}

void VideoSettings::set_fullscreen(bool enabled) {
    if (enabled == fullscreen())
        return;
    if (enabled) {
        const SDL_Point size = windowed_size();
        windowed_width = size.x;
        windowed_height = size.y;
    }
    const Uint32 flags = enabled ? static_cast<Uint32>(SDL_WINDOW_FULLSCREEN_DESKTOP) : 0u;
    if (SDL_SetWindowFullscreen(window.Get(), flags) != 0)
        return;
    if (!enabled)
        window.SetSize(windowed_width, windowed_height);
}
