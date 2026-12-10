#include "core/matching_engine.h"

namespace me
{
    void MatchingEngine::Start()
    {
        if (runing_.exchange(true))
        {
            return;
        }

        trades_buf_.reserve(64);
        matching_thread_ = std::thread(&MatchingEngine::RunLoop, this);
    }

    void MatchingEngine::Stop()
    {
        if (!runing_.exchange(false))
        {
            return;
        }

        EngineCommand shutdown_cmd {};
        shutdown_cmd.type = CommandType::SHUTDOWM;
        while (!inbound_queue.TryPush(shutdown_cmd))
        {
            std::this_thread::yield();
        }
        
        if (matching_thread_.joinable()) 
        {
            matching_thread_.join();
        }
    }

    void MatchingEngine::PushEventBlocking(const EngineEvent& ev) noexcept
    {
        while (!outbound_queue.TryPush(ev))
        {
            std::this_thread::yield();
        }
    }

    void MatchingEngine::RunLoop()
    {
        EngineCommand cmd {};
        while (true)
        {
            if (!inbound_queue.TryPop(cmd))
            {
                std::this_thread::yield();
                continue;
            }

            if (cmd.type == CommandType::SHUTDOWM)
            {
                EngineEvent ack {};
                ack.type = EventType::SHUTDOWN_ACK;
                PushEventBlocking(ack);
                break;
            }
            else if (cmd.type == CommandType::CANCEL_ORDER)
            {
                bool ok = order_book_.CancelOrder(cmd.cancel_id);
                EngineEvent ev {};
                ev.type = (ok ? EventType::CANCEL_ACK : EventType::CANCEL_REJECT);
                ev.order_id = cmd.cancel_id;
                ev.enqueue_ns = cmd.enqueue_ns;
                PushEventBlocking(ev);
            }
            else if (cmd.type == CommandType::NEW_ORDER)
            {
                order_book_.AddOrder(cmd.order, trades_buf_);
                for (const auto& trade : trades_buf_)
                {
                    EngineEvent ev {};
                    ev.type = EventType::TRADE;
                    ev.trade = trade;
                    ev.enqueue_ns = cmd.enqueue_ns;
                    PushEventBlocking(ev);
                }
            }
        }
    }

    bool MatchingEngine::SubmitOrder(const Order& order, Timestamp enqueue_ns) noexcept 
    {
        EngineCommand cmd {};
        cmd.order = order;
        cmd.type = CommandType::NEW_ORDER;
        cmd.enqueue_ns = enqueue_ns;
        return inbound_queue.TryPush(cmd);
    }
    bool MatchingEngine::SubmitCancel(const OrderId& order_id, Timestamp enqueue_ns) noexcept 
    {
        EngineCommand cmd {};
        cmd.type = CommandType::CANCEL_ORDER;
        cmd.enqueue_ns = enqueue_ns;
        cmd.cancel_id = order_id;
        return inbound_queue.TryPush(cmd);
    }
    bool MatchingEngine::TryPollEvent(EngineEvent& out) noexcept 
    {
        return outbound_queue.TryPop(out);
    }
}  // namespace me