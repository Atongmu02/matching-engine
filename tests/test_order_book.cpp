#include <gtest/gtest.h>

#include "core/price_level.h"
#include "core/order_book.h"

TEST(OrderBookTest, OrderBookLogic) {
    me::Order order1{};
    order1.id       = 1001;
    order1.price    = 10000;  // 100.50
    order1.quantity = 100;
    order1.filled   = 0;
    order1.side     = me::Side::BUY;

    me::Order order2{};
    order2.id       = 1002;
    order2.price    = 10050;  // 100.50
    order2.quantity = 10000;
    order2.filled   = 0;
    order2.side     = me::Side::SELL;

    me::OrderBook order_book;
    std::vector<me::Trade> trade_1 =  order_book.AddOrder(order1);
    std::vector<me::Trade> trade_2 = order_book.AddOrder(order2);

    // 买 100.00、卖 100.50，验证 trades.empty()、BestBid() == 10000、BestAsk() == 10050
    EXPECT_TRUE(trade_1.empty());
    EXPECT_TRUE(trade_2.empty());

    EXPECT_EQ(order_book.BestBid(), 10000);
    EXPECT_EQ(order_book.BestAsk(), 10050);
    order_book.CancelOrder(order1.id);
    order_book.CancelOrder(order2.id);
    // 卖 100.10 (50股)，再买 100.20 (50股)，验证产生 1 笔成交、成交价为 10010、成交量 50，且盘口清空
    me::Order order3{};
    order3.id       = 1003;
    order3.price    = 10000;  // 100.00
    order3.quantity = 50;
    order3.filled   = 0;
    order3.side     = me::Side::SELL;

    me::Order order4{};
    order4.id       = 1004;
    order4.price    = 10020;  // 100.00
    order4.quantity = 50;
    order4.filled   = 0;
    order4.side     = me::Side::BUY;
    
    std::vector<me::Trade> trade_3 =  order_book.AddOrder(order3);
    std::vector<me::Trade> trade_4 = order_book.AddOrder(order4);

    EXPECT_TRUE(trade_3.empty());
    EXPECT_FALSE(trade_4.empty());
}

TEST(OrderBookTest, OrderTypeLogic) {
    me::Order order1{};
    order1.id       = 1001;
    order1.price    = 10000;  // 100.50
    order1.quantity = 100;
    order1.filled   = 0;
    order1.side     = me::Side::BUY;

    me::Order order2{};
    order2.id       = 1002;
    order2.price    = 10050;  // 100.50
    order2.quantity = 10000;
    order2.filled   = 0;
    order2.side     = me::Side::SELL;

    me::OrderBook order_book;
    std::vector<me::Trade> trade_1 =  order_book.AddOrder(order1);
    std::vector<me::Trade> trade_2 = order_book.AddOrder(order2);

    int depth_ask = order_book.GetAskDepth(1).size();
    int depth_bid = order_book.GetBidDepth(1).size();

    EXPECT_EQ(depth_ask, 1);
    EXPECT_EQ(depth_bid, 1);
}