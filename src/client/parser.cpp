#include "../../include/parser.h"
#include <cstring>

namespace market_data {

size_t Parser::parse_message(const void* buffer, size_t len, MessageHeader& header, void* payload) {    
    if (len < sizeof(MessageHeader)) return 0;
    
    const MessageHeader* hdr = static_cast<const MessageHeader*>(buffer);
    header = *hdr;
    
    size_t payload_len = 0;
    if (header.msg_type == MSG_TYPE_TRADE) {
        payload_len = sizeof(TradePayload);
    } else if (header.msg_type == MSG_TYPE_QUOTE) {
        payload_len = sizeof(QuotePayload);
    }
    
    if (len < sizeof(MessageHeader) + payload_len) return 0;
    
    if (payload && payload_len > 0) {
        std::memcpy(payload, static_cast<const char*>(buffer) + sizeof(MessageHeader), payload_len);
    }
    
    return sizeof(MessageHeader) + payload_len;
}

}