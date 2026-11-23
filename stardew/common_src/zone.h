//
// Created by lorenzopuchetta on 6/11/26.
//

#ifndef STARDEW_VALLEY_ZONE_H
#define STARDEW_VALLEY_ZONE_H
#include <string>
#include <utility>
#include <vector>
#include <cstddef>

#include "map_types.h"

class Zone {
public:
    Zone(std::string id, ZoneKind kind, int cols, int rows, uint16_t ground_fill);

    //Metadatos
    const std::string& get_id() const { return id; }
    ZoneKind get_kind() const { return kind; }
    int get_level() const { return level; }
    void set_level(int new_level);

    const std::string& get_music() const { return music; }
    void set_music(std::string new_music) { music = std::move(new_music); }

    const std::string& get_ambient() const { return ambient; }
    void set_ambient(std::string new_ambient) { ambient = std::move(new_ambient); }

    int get_darkness() const { return darkness; }
    void set_darkness(int new_darkness);

    // Imagen (relativa a assets/img) que se dibuja estirada sobre toda la zona, arriba del suelo.
    // Las colisiones siguen saliendo del suelo. Vacio: sin fondo.
    const std::string& get_backdrop() const { return backdrop; }
    void set_backdrop(std::string new_backdrop) { backdrop = std::move(new_backdrop); }

    // Puerta de salida de un interior. Sin definir (-1), va abajo al centro.
    bool has_door() const { return door_x >= 0 && door_y >= 0; }
    int get_door_x() const { return door_x; }
    int get_door_y() const { return door_y; }
    void set_door(int x, int y) {
        door_x = x;
        door_y = y;
    }

    //Dimensiones
    int get_cols() const { return cols; }
    int get_rows() const { return rows; }
    void resize(int new_cols, int new_rows, uint16_t ground_fill);

    bool in_bounds(int x, int y) const {
        return x >= 0 && x < cols && y >= 0 && y < rows;
    }

    bool is_walkable(int x, int y) const {
        return in_bounds(x, y) && collision[index(x, y)] == 0;
    }

    // Precondicion: in_bounds(x, y).
    uint16_t ground_at(int x, int y) const {
        return ground[index(x, y)];
    }

    uint16_t object_at(int x, int y) const {
        return objects[index(x, y)];
    }

    // Edición
    void set_ground(int x, int y, uint16_t tile_id);
    void set_object(int x, int y, uint16_t tile_id);
    void clear_cell(int x, int y);

    void set_cells(std::vector<uint16_t> new_ground, std::vector<uint16_t> new_objects, std::vector<uint8_t> new_collision);
    void set_collision(std::vector<uint8_t> new_collision);

    // Spawn
    int get_spawn_x() const { return spawn_x; }
    int get_spawn_y() const { return spawn_y; }
    void set_spawn(int x, int y);

    // Entidades
    const std::vector<EntityPlacement>& get_entities() const { return entities; }
    void place_entity(const EntityPlacement& entity);
    void remove_entities_by_id(const std::string& entity_id);

    // Warps (los genera WarpGenerator al guardar)
    const std::vector<Warp>& get_warps() const { return warps; }
    void add_warp(const Warp& warp);
    void clear_warps() { warps.clear(); }

    // Lectura para IO y protocolo
    const std::vector<uint16_t>& get_ground() const { return ground; }
    const std::vector<uint16_t>& get_objects() const { return objects; }
    const std::vector<uint8_t>& get_collision() const { return collision; }

private:
    std::string id;
    ZoneKind kind = ZoneKind::Farm;
    int level = 0;
    int cols = 0;
    int rows = 0;
    int spawn_x = 0;
    int spawn_y = 0;

    std::string music;
    std::string ambient;
    int darkness = 0;
    std::string backdrop;
    int door_x = -1;
    int door_y = -1;

    std::vector<uint16_t> ground;
    std::vector<uint16_t> objects;
    std::vector<uint8_t> collision;
    std::vector<EntityPlacement> entities;
    std::vector<Warp> warps;

    void check_size(size_t size, const char* what) const;  // tira si size != cols * rows

    size_t index(int x, int y) const {
        return static_cast<size_t>(y * cols + x);
    }
};


#endif //STARDEW_VALLEY_ZONE_H
