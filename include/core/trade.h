#pragma once

#include "common/core.h"

namespace me
{
    struct Trade
    {
        OrderId   maker_order_id{0};  // 被动挂单方（先在订单簿里的单子）
        OrderId   taker_order_id{0};  // 主动吃单方（刚进来的新单子）
        Price     price;              // 成交价
        Quantity  quantity;           // 成交的数量
        Timestamp timestamp{0};       // 成交时间戳
    };

    
} // namespace me
