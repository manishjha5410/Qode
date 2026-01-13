#include "test_framework.h"
#include "parser.h"
#include "protocol.h"
#include <cstring>

using namespace market_data;

void test_parser_trade() {
    std::cout << "[Running] test_parser_trade..." << std::endl;
    
    MessageHeader hdr;
    hdr.msg_type = MSG_TYPE_TRADE;
    hdr.seq_num = 100;
    hdr.timestamp = 1234567890;
    hdr.symbol_id = 42;
    
    TradePayload trade;
    trade.price = 150.50;
    trade.quantity = 100;
    
    std::vector<uint8_t> buffer(sizeof(MessageHeader) + sizeof(TradePayload));
    std::memcpy(buffer.data(), &hdr, sizeof(MessageHeader));
    std::memcpy(buffer.data() + sizeof(MessageHeader), &trade, sizeof(TradePayload));
    
    MessageHeader out_hdr;
    TradePayload out_trade;
    
    Parser::parse_message(buffer.data(), buffer.size(), out_hdr, &out_trade);
    
    ASSERT_EQ(hdr.msg_type, out_hdr.msg_type);
    ASSERT_EQ(hdr.seq_num, out_hdr.seq_num);
    ASSERT_EQ(hdr.symbol_id, out_hdr.symbol_id);
    ASSERT_EQ(trade.price, out_trade.price);
    ASSERT_EQ(trade.quantity, out_trade.quantity);
}

void test_parser_quote() {
    std::cout << "[Running] test_parser_quote..." << std::endl;
    
    MessageHeader hdr;
    hdr.msg_type = MSG_TYPE_QUOTE;
    hdr.seq_num = 101;
    hdr.timestamp = 9876543210;
    hdr.symbol_id = 7;
    
    QuotePayload quote;
    quote.bid_price = 99.0;
    quote.bid_quantity = 500;
    quote.ask_price = 100.0;
    quote.ask_quantity = 300;
    
    std::vector<uint8_t> buffer(sizeof(MessageHeader) + sizeof(QuotePayload));
    std::memcpy(buffer.data(), &hdr, sizeof(MessageHeader));
    std::memcpy(buffer.data() + sizeof(MessageHeader), &quote, sizeof(QuotePayload));
    
    MessageHeader out_hdr;
    QuotePayload out_quote;
    
    Parser::parse_message(buffer.data(), buffer.size(), out_hdr, &out_quote);
    
    ASSERT_EQ(hdr.msg_type, out_hdr.msg_type);
    ASSERT_EQ(hdr.symbol_id, out_hdr.symbol_id);
    ASSERT_EQ(quote.bid_price, out_quote.bid_price);
    ASSERT_EQ(quote.ask_price, out_quote.ask_price);
}
