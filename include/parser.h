#ifndef PARSER_H
#define PARSER_H

#include <cstdint>
#include <cstddef>
#include "protocol.h"

namespace market_data {

class Parser {
public:
    static size_t parse_message(const void* buffer, size_t len, MessageHeader& header, void* payload);
};

} 
#endif
