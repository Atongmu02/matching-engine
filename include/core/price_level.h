#pragma once

#include <cassert>
#include <cstddef>

#include "order.h"

namespace me
{
    // 双线链表实现FIFO , 使用起来就是一个价格对应一个队列
    class PriceLevel
    {
public:
        PriceLevel() = default;
        explicit PriceLevel(Price price) noexcept : price_(price) {}

        void PushBack(Order* order) noexcept
        {
            assert(order != nullptr);
            order->next = nullptr;
            order->prev = tail_;
            if (tail_ == nullptr)
            {
                head_ = order;
            }
            else
            {
                tail_->next = order;
            }

            tail_ = order;
            ++order_count_;
            total_quantity_ += order->Remaining();
        }

        void Remove(Order* order) noexcept
        {
            assert(order != nullptr);
            if (order->prev != nullptr)
            {
                order->prev->next = order->next;
            }
            else
            {
                head_ = order->next;
            }

            if (order->next != nullptr)
            {
                order->next->prev = order->prev;
            }
            else
            {
                tail_ = order->prev;
            }

            order->prev = nullptr;
            order->next = nullptr;

            total_quantity_ -= order->Remaining();
            --order_count_;
        }

        void ReduceQuantity(Quantity qty) noexcept
        {
            assert(qty <= total_quantity_);
            total_quantity_ -= qty;
        }

        [[nodiscard]] Order* Front() { return head_; }
        [[nodiscard]] bool Empty() { return order_count_ == 0; }
        [[nodiscard]] Price GetPrice() { return price_; }
        [[nodiscard]] Quantity TotalQuantity() const noexcept { return total_quantity_; }
        [[nodiscard]] std::size_t OrderCount() const noexcept { return order_count_; }

private:
        Price price_ {0};
        Order* head_ {nullptr};
        Order* tail_ {nullptr};

        Quantity total_quantity_ {0};
        std::size_t order_count_ {0};
    };    
}