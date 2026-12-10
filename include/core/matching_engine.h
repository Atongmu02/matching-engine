#pragma once

#include "core/order.h"
#include "core/trade.h"
#include "common/spsc_queue.h"
#include "core/order_book.h"

#include <vector>
#include <thread>
#include <atomic>

namespace me
{
    enum class CommandType
    {
        NEW_ORDER = 0,
        CANCEL_ORDER = 1,
        SHUTDOWM = 2,
    };

    enum class EventType : std::uint8_t 
    {
        TRADE         = 0,
        CANCEL_ACK    = 1,
        CANCEL_REJECT = 2,
        SHUTDOWN_ACK  = 3,
    };

    struct EngineCommand
    {
        CommandType type {CommandType::NEW_ORDER};
        Order order {};
        OrderId cancel_id {0};
        Timestamp enqueue_ns {0}; // 入队时间戳
    };
    
    struct EngineEvent
    {
        EventType type {EventType::TRADE};
        Trade trade {};
        OrderId order_id {0};
        Timestamp enqueue_ns {0}; // 入队时间戳
    };
    
    class MatchingEngine
    {
        static constexpr std::size_t kQueueCapcity = 65536;

public:
        MatchingEngine() = default;
        ~MatchingEngine() { Stop(); }

        MatchingEngine(const MatchingEngine&) = delete;
        MatchingEngine& operator=(const MatchingEngine&) = delete;

        void Start();
        void Stop();

        // 上游生产者调用，提交订单，撤销订单
        bool SubmitOrder(const Order& order, Timestamp enqueue_ns = 0) noexcept;
        bool SubmitCancel(const OrderId& order_id, Timestamp enqueue_ns = 0) noexcept;

        // 下游消费者调用，获取结果
        bool TryPollEvent(EngineEvent& out) noexcept;

private:
        void RunLoop();
        void PushEventBlocking(const EngineEvent& ev) noexcept;

        SpscQueue<EngineCommand, kQueueCapcity> inbound_queue;
        SpscQueue<EngineEvent, kQueueCapcity> outbound_queue;

        OrderBook       order_book_;
        std::vector<Trade> trades_buf_;
        std::thread         matching_thread_;
        std::atomic<bool>   runing_{false};
    };
}