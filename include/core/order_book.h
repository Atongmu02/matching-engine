#pragma once

#include "core/trade.h"
#include "core/price_level.h"

#include <map>
#include <unordered_map>
#include <vector>
#include <memory>
#include <optional>

namespace me
{
    class OrderBook
    {
public:
        std::vector<Trade> AddLimitOrder(Order order); // 提交一个限价单
        bool CancelOrder(OrderId order_id); // 按id撤销一个单子

        [[nodiscard]] std::optional<Price> BestBid() const noexcept;
        [[nodiscard]] std::optional<Price> BestAsk() const noexcept;
        [[nodiscard]] std::size_t OrderCount() const noexcept { return orders_.size(); }

private:
        void MatchBuyOrder(Order& incoming, std::vector<Trade>& trades);
        void MatchSellOrder(Order& incoming, std::vector<Trade>& trades);
        void InsertRestingOrder(Order order);


        std::map<Price, PriceLevel, std::greater<Price>> bids_; // 买盘
        std::map<Price, PriceLevel, std::less<Price>> asks_; // 卖盘
        std::unordered_map<OrderId, std::unique_ptr<Order>> orders_; // 订单表，用来快速查询订单
    };
} // namespace me   