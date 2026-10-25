#include "server_sender.h"

#include "../../common_src/connection_closed.h"
#include "../../common_src/liberror.h"

ServerSender::ServerSender(ServerProtocol& protocol, Queue<ServerResponseDTO>& queue)
    : protocol(protocol), queue(queue) {}

void ServerSender::run() {
    try {
        while (should_keep_running()) {
            protocol.send_response(queue.pop());
        }
    } catch (const ClosedQueue&) {
    } catch (const ConnectionClosed&) {
    } catch (const LibError&) {
    }
}
