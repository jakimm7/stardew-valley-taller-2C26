#ifndef CONNECTION_CLOSED_H
#define CONNECTION_CLOSED_H

#include <exception>


class ConnectionClosed: public std::exception {
public:
    const char* what() const noexcept override { return "Connection closed"; }
};

#endif
