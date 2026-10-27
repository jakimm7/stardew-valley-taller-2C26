#ifndef GAME_H_
#define GAME_H_

#include <SDL2pp/SDL2pp.hh>
#include <atomic>

#include "../../client_src/client_protocol.h"
#include "../../client_src/client_receiver.h"
#include "../../client_src/client_sender.h"
#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "game_state.h"
#include "texture_manager.h"

class Game {
 private:
  int my_id;
  std::atomic<bool> running;

  SDL2pp::SDL sdl;
  SDL2pp::Window window;
  SDL2pp::Renderer renderer;

  TextureManager texture_manager;
  ClientProtocol& protocol;
  GameState game_state;
  Queue<OperationDTO> outgoing;
  Queue<ServerResponseDTO> incoming;
  ClientSender sender;
  ClientReceiver receiver;

  void event_handler();
  void process_server_messages();
  int render_direction(std::string direction) const;
  void set_color_by_id(int id, SDL2pp::Texture& texture) const;
  void render_background(SDL2pp::Renderer& renderer,
                         TextureManager& texture_manager,
                         const SDL2pp::Rect& camera) const;
  void render_pj(EntityRender entidad, int id, SDL2pp::Texture& textura,
                 const SDL2pp::Rect& camera);
  void render_ui_bar(SDL2pp::Renderer& renderer,
                     TextureManager& texture_manager) const;
  void render_ui_clock(SDL2pp::Renderer& renderer,
                       TextureManager& texture_manager) const;
  void render();

 public:
  explicit Game(int id_jugador, ClientProtocol& protocol);
  ~Game() = default;

  void execute();
};

#endif
