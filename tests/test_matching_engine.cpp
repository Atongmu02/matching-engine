#include <gtest/gtest.h>

#include "core/order.h"
#include "core/matching_engine.h"


TEST(MatchingEngineTest, Logic) {
    me::Order order{};
    order.id       = 1001;
    order.price    = 10010;  // 100.50
    order.quantity = 50;
    order.filled   = 0;
    order.side     = me::Side::SELL;

    me::Order order1{};
    order1.id       = 1002;
    order1.price    = 10020;  // 100.50
    order1.quantity = 50;
    order1.filled   = 0;
    order1.side     = me::Side::BUY;

    me::MatchingEngine matching_engine;

    matching_engine.Start();

    matching_engine.SubmitOrder(order, 1);
    matching_engine.SubmitOrder(order1, 2);

    matching_engine.Stop();

    int trade_count = 0; 
    while (true)
    {
        me::EngineEvent ev;
        if (!matching_engine.TryPollEvent(ev)) continue;

        if (ev.type == me::EventType::SHUTDOWN_ACK) break;

        if (ev.type == me::EventType::TRADE) {
            EXPECT_EQ(ev.trade.price, 10010);
            EXPECT_EQ(ev.trade.quantity, 50U);
            ++trade_count;
        }
    }
    EXPECT_EQ(trade_count, 1);

}