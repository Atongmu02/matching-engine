#pragma once

#include "core/trade.h"
#include "core/price_level.h"
#include "core/object_pool.h"
#include "common/flat_hash_map.h"
#include <map>
#include <unordered_map>
#include <vector>
#include <memory>
#include <optional>

namespace me
{
    struct DepthLevel
    {
        Price price {0};
        Quantity quantity {0};
        std::size_t order_count {0};
    };
    
    class OrderBook
    {
public:
        OrderBook() = default;
        ~OrderBook();

        std::vector<Trade> AddOrder(Order order); // 提交一个限价单
        void AddOrder(Order order, std::vector<Trade>& out_trades);
        bool CancelOrder(OrderId order_id); // 按id撤销一个单子

        [[nodiscard]] std::optional<Price> BestBid() const noexcept;
        [[nodiscard]] std::optional<Price> BestAsk() const noexcept;
        [[nodiscard]] std::size_t OrderCount() const noexcept { return orders_.Size(); }

        [[nodiscard]] std::vector<DepthLevel> GetBidDepth(std::size_t max_levels) const;
        [[nodiscard]] std::vector<DepthLevel> GetAskDepth(std::size_t max_levels) const;

private:
        void MatchBuyOrder(Order& incoming, std::vector<Trade>& trades, bool is_market);
        void MatchSellOrder(Order& incoming, std::vector<Trade>& trades, bool is_market);
        void InsertRestingOrder(Order order); 
        bool CanFillCompletely(Order& incoming) const noexcept;

        std::map<Price, PriceLevel, std::greater<Price>> bids_; // 买盘
        std::map<Price, PriceLevel, std::less<Price>> asks_; // 卖盘
        me::FlatHashMap<OrderId, Order*> orders_ { 1 << 19 }; // 订单表，用来快速查询订单
        ObjectPool<Order> order_pool_;
    };
} // namespace me   