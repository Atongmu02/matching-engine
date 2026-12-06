#include "core/order_book.h"

#include <algorithm>

namespace me
{
    OrderBook::OrderBook()
    {
        orders_.reserve(262144);
    }

    OrderBook::~OrderBook()
    {
        for (auto it = orders_.begin(); it != orders_.end(); it++)
        {
            order_pool_.Release(it->second);
        }
    }

    bool OrderBook::CanFillCompletely(Order& incoming) const noexcept
    {
        Quantity need = incoming.Remaining();
        Quantity sum = 0;
        if (incoming.side == Side::BUY)
        {
            for (const auto& [price, level]: asks_)
            {
                if (incoming.price < price) break;
                sum += level.TotalQuantity();
                if (sum >= need) return true;
            }
        }
        else if (incoming.side == Side::BUY)
        {
            for (const auto& [price, level]: bids_)
            {
                if (incoming.price < price) break;
                sum += level.TotalQuantity();
                if (sum >= need) return true;
            }
        }

        return false;
    }

    void OrderBook::AddOrder(Order order, std::vector<Trade>& out_trades)
    {
        out_trades.clear();
        if (order.quantity <= 0 || orders_.count(order.id) > 0)
        {
            return ;
        }

        if (order.type == OrderType::FOK && !CanFillCompletely(order))
        {
            return ;
        }


        if (order.side == Side::BUY)
        {
            MatchBuyOrder(order, out_trades, order.type == OrderType::MARKET);
        }
        else if (order.side == Side::SELL)
        {
            MatchBuyOrder(order, out_trades, order.type == OrderType::MARKET);
        }

        if (order.type == OrderType::LIMIT && !order.IsFilled())
        {
            InsertRestingOrder(order);
        }
    }

    std::vector<Trade> OrderBook::AddOrder(Order order) 
    {
        std::vector<Trade> trades;
        AddOrder(order, trades);
        return trades;
    }

    void OrderBook::MatchBuyOrder(Order& incoming, std::vector<Trade>& trades, bool is_market) // 买家进场
    {
        while (!incoming.IsFilled() && !asks_.empty())
        {
            auto ask_it = asks_.begin();
            Price best_ask_price = ask_it->first;

            if (!is_market && incoming.price < best_ask_price)
            {
                break;
            }

            PriceLevel level = ask_it->second;
            while (!incoming.IsFilled() && !level.Empty())
            {
                Order* maker = level.Front();
                Quantity trade_qty = std::min(incoming.Remaining(), maker->Remaining());

                trades.push_back(Trade{
                    maker->id,
                    incoming.id,
                    maker->price,
                    trade_qty,
                    incoming.timestamp,
                });

                incoming.filled += trade_qty;
                maker->filled += trade_qty;
                level.ReduceQuantity(trade_qty);

                if (maker->IsFilled())
                {
                    level.Remove(maker);
                    orders_.erase(maker->id);
                    order_pool_.Release(maker);
                }
            }
            
            if (level.Empty())
            {
                asks_.erase(ask_it);
            }
        }
    }

    void OrderBook::MatchSellOrder(Order& incoming, std::vector<Trade>& trades, bool is_market) // 卖家进场
    {
        while (!incoming.IsFilled() && !bids_.empty())
        {
            auto bid_it = bids_.begin();
            Price best_bid_price = bid_it->first;

            if (!is_market && incoming.price > best_bid_price)
            {
                break;
            }

            PriceLevel level = bid_it->second;
            while (!incoming.IsFilled() && !level.Empty())
            {
                Order* maker = level.Front();
                Quantity trade_qty = std::min(incoming.Remaining(), maker->Remaining());

                trades.push_back(Trade{
                    maker->id,
                    incoming.id,
                    maker->price,
                    trade_qty,
                    incoming.timestamp,
                });

                incoming.filled += trade_qty;
                maker->filled += trade_qty;
                level.ReduceQuantity(trade_qty);

                if (maker->IsFilled())
                {
                    level.Remove(maker);
                    orders_.erase(maker->id);
                    order_pool_.Release(maker);
                }
            }
            
            if (level.Empty())
            {
                bids_.erase(bid_it);
            }
        }
    }

    void OrderBook::InsertRestingOrder(Order order)
    {
        Order* raw_ptr = order_pool_.Acquire(order);

        if (raw_ptr->side == Side::BUY)
        {
            auto [it, inserted] = bids_.try_emplace(raw_ptr->price, raw_ptr->price);
            it->second.PushBack(raw_ptr);
        }
        else if (raw_ptr->side == Side::SELL)
        {
            auto [it, inserted] = asks_.try_emplace(raw_ptr->price, raw_ptr->price);
            it->second.PushBack(raw_ptr);
        }

        orders_.emplace(raw_ptr->id, raw_ptr);
    }

    bool OrderBook::CancelOrder(OrderId order_id)
    {
        auto it = orders_.find(order_id);
        if (it == orders_.end())
        {
            return false;
        }

        Order* order = it->second;

        if (order->side == Side::BUY)
        {
            auto level_it = bids_.find(order->price);
            if (level_it != bids_.end())
            {
                level_it->second.Remove(order);
                if (level_it->second.Empty())
                {
                    bids_.erase(level_it);
                }
            }
        }
        else if (order->side == Side::SELL)
        {
            auto level_it = asks_.find(order->price);
            if (level_it != asks_.end())
            {
                level_it->second.Remove(order);
                if (level_it->second.Empty())
                {
                    asks_.erase(level_it);
                }
            }
        }

        orders_.erase(it);
        order_pool_.Release(order);
        return true;
    }

    [[nodiscard]] std::optional<Price> OrderBook::BestBid() const noexcept
    {
        if (bids_.empty()) return std::nullopt;
        return bids_.begin()->first;
    }
    [[nodiscard]] std::optional<Price> OrderBook::BestAsk() const noexcept
    {
        if (asks_.empty()) return std::nullopt;
        return asks_.begin()->first;
    }
    std::vector<DepthLevel> OrderBook::GetBidDepth(std::size_t max_levels) const 
    {
        std::vector<DepthLevel> depth;
        depth.reserve(std::min(max_levels, bids_.size()));

        for (const auto& [price, level] : bids_) 
        {
            if (depth.size() >= max_levels) break;
            depth.push_back(DepthLevel{price, level.TotalQuantity(), level.OrderCount()});
        }
        return depth;
    }

    std::vector<DepthLevel> OrderBook::GetAskDepth(std::size_t max_levels) const 
    {
        std::vector<DepthLevel> depth;
        depth.reserve(std::min(max_levels, asks_.size()));

        for (const auto& [price, level] : asks_) 
        {
            if (depth.size() >= max_levels) break;
            depth.push_back(DepthLevel{price, level.TotalQuantity(), level.OrderCount()});
        }
        return depth;
    }
}  // namespace me
