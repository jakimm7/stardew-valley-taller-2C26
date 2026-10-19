#include "sender.h"

Sender::Sender(ClientProtocol& protocol, Queue<CommandDTO>& to_send, Queue<uint8_t>& pending_ops):
        protocol(protocol), to_send(to_send), pending_ops(pending_ops) {}

void Sender::run() {
    try {
        while (true) {
            CommandDTO cmd = to_send.pop();

            if (cmd.operation == OP_JOIN_GAME) {
                protocol.send_join_game(cmd);
            } else if (cmd.operation == OP_CREATE_GAME) {
                protocol.send_create_game(cmd);
            }
            pending_ops.push(cmd.operation);
        }

    } catch (const ClosedQueue&) {
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
    }
    pending_ops.close();
}
