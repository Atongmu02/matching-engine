#pragma once

#include "../common/core.h"

namespace me
{
    struct Order
    {
        // 5 * 8 + 2 * 4 + 3 = 51 => 56 
        OrderId id {0};
        Price price {0};
        Timestamp timestamp {0};
        Order* prev {nullptr};         // 使用侵入式双向链表来维护
        Order* next {nullptr};

        Quantity quantity;
        Quantity filled;

        Side side {Side::BUY};
        OrderType type {OrderType::LIMIT};
        OrderStatus status {OrderStatus::NEW};

        [[nodiscard]] Quantity Remaining() const noexcept
        {
            return quantity - filled;
        }

        [[nodiscard]] bool IsFilled() const noexcept
        {
            return filled >= quantity;
        }
    };

    static_assert(sizeof(Order) <= 64, "Order should fit a 64-byte cache line ");
}