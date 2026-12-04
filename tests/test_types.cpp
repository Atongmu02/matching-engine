#include <gtest/gtest.h>

#include "core/order.h"

TEST(OrderTest, FitsInSingleCacheLine) {
    EXPECT_LE(sizeof(me::Order), 64U);
}

TEST(OrderTest, RemainingAndFilledLogic) {
    me::Order order{};
    order.id       = 1001;
    order.price    = 10050;  // 100.50
    order.quantity = 100;
    order.filled   = 0;
    order.side     = me::Side::BUY;

    EXPECT_EQ(order.Remaining(), 100U);
    EXPECT_FALSE(order.IsFilled());

    order.filled = 40;
    EXPECT_EQ(order.Remaining(), 60U);
    EXPECT_FALSE(order.IsFilled());

    order.filled = 100;
    EXPECT_EQ(order.Remaining(), 0U);
    EXPECT_TRUE(order.IsFilled());
}