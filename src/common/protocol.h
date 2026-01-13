#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>
#include <vector>

namespace market_data {

constexpr uint16_t MSG_TYPE_TRADE = 0x01;
constexpr uint16_t MSG_TYPE_QUOTE = 0x02;
constexpr uint16_t MSG_TYPE_HEARTBEAT = 0x03;
constexpr uint8_t CMD_SUBSCRIBE = 0xFF;

#pragma pack(push, 1)

struct MessageHeader {
    uint16_t msg_type;
    uint32_t seq_num;
    uint64_t timestamp;
    uint16_t symbol_id;
};

struct TradePayload {
    double price;
    uint32_t quantity;
};

struct QuotePayload {
    double bid_price;
    uint32_t bid_quantity;
    double ask_price;
    uint32_t ask_quantity;
};

struct SubscriptionMessage {
    uint8_t command;
    uint16_t count;
};

#pragma pack(pop)

}

#endif