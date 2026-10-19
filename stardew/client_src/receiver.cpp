#include "receiver.h"

#include <iostream>
#include <vector>

Receiver::Receiver(ClientProtocol& protocol, Queue<uint8_t>& pending_ops):
        protocol(protocol), pending_ops(pending_ops), printer(std::cout) {}

void Receiver::run() {
    try {
        while (true) {
            uint8_t expected_op = pending_ops.pop();

            if (expected_op == OP_JOIN_GAME) {
                uint8_t ret = protocol.receive_return_code();
                if (ret == SUCCESS) {
                    printer.print_successful_join();
                } else {
                    printer.print_unsuccessful_join();
                }

            } else if (expected_op == OP_CREATE_GAME) {
                uint8_t ret = protocol.receive_return_code();
                if (ret == SUCCESS) {
                    printer.print_successful_create();
                } else {
                    printer.print_unsuccessful_create();
                }
            }
        }
    } catch (const ClosedQueue&) {
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
    }
}
