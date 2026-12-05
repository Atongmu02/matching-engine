#pragma once

#include <cstdint>

namespace me
{
    using OrderId  = std::uint64_t;
    using Price     = std::int64_t;     // 定点数表示价格，避免精度问题
    using Quantity  = std::uint32_t;
    using Timestamp = std::uint64_t;    // 纳秒时间戳

    enum class Side : std::uint8_t
    {
        BUY = 0,
        SELL = 1,
    };

    enum class OrderType : std::uint8_t
    {
        LIMIT = 0,  // 限价单, 指定价格，能成交就成交，剩下的进入订单簿等待，只要价格合适就一直吃
        MARKET = 1, // 市价单，不指定价格，直接吃对手盘最优价格，直到订单全完成或者对手盘耗尽
        IOC = 2,    // Immediate-Or-Cancel（能成交多少成交多少，剩余撤单）
        FOK = 3,    // Fill-Or-Kill（要么全部成交，要么全部撤单）
    };

    enum class OrderStatus : std::uint8_t
    {
        NEW = 0,
        PARTIALLY_FILLED = 1,
        FILLED = 2,
        CANCELED = 3,
        REJECTED = 4,
    };
}