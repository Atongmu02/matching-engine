#include <gtest/gtest.h>

#include "core/price_level.h"


TEST(OrderTest, PriceLevelLogic) {
    me::Order order1{};
    order1.id       = 1001;
    order1.price    = 10050;  // 100.50
    order1.quantity = 100;
    order1.filled   = 0;
    order1.side     = me::Side::BUY;

    me::Order order2{};
    order2.id       = 1002;
    order2.price    = 10050;  // 100.50
    order2.quantity = 100;
    order2.filled   = 0;
    order2.side     = me::Side::BUY;

    me::Order order3{};
    order3.id       = 1003;
    order3.price    = 10050;  // 100.50
    order3.quantity = 100;
    order3.filled   = 0;
    order3.side     = me::Side::BUY;

    me::PriceLevel price_level;
    price_level.PushBack(&order1);
    price_level.PushBack(&order2);
    price_level.PushBack(&order3);

    me::Order* first_order = price_level.Front();
    EXPECT_EQ(first_order->id, 1001);
    EXPECT_EQ(price_level.OrderCount(), 3);
    EXPECT_EQ(price_level.TotalQuantity(), 300);

    price_level.Remove(first_order);
    first_order = price_level.Front();
    EXPECT_EQ(first_order->id, 1002);
    price_level.Remove(first_order);
    first_order = price_level.Front();
    price_level.Remove(first_order);

    EXPECT_TRUE(price_level.Empty());

}