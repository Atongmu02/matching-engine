#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

#include "core/order_book.h"

namespace {

struct BenchEvent {
    bool is_cancel{false};
    me::Order order{};
    me::OrderId cancel_id{0};
};

std::vector<BenchEvent> GenerateWorkload(std::size_t num_events) {
    std::vector<BenchEvent> events;
    events.reserve(num_events);

    std::mt19937_64 rng(42);  // 固定种子，确保每次优化前后跑的是完全相同的订单流！
    std::uniform_int_distribution<int> action_dist(0, 99);
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<me::Price> price_dist(9950, 10050);
    std::uniform_int_distribution<me::Quantity> qty_dist(1, 100);

    me::OrderId next_id = 1;
    std::vector<me::OrderId> active_ids;
    active_ids.reserve(num_events);

    for (std::size_t i = 0; i < num_events; ++i) {
        if (!active_ids.empty() && action_dist(rng) < 30) {
            // 30% 概率随机撤单
            std::uniform_int_distribution<std::size_t> idx_dist(0, active_ids.size() - 1);
            std::size_t idx = idx_dist(rng);
            me::OrderId cid = active_ids[idx];
            active_ids[idx] = active_ids.back();
            active_ids.pop_back();

            BenchEvent ev{};
            ev.is_cancel = true;
            ev.cancel_id = cid;
            events.push_back(ev);
        } else {
            // 70% 概率下限价单
            me::Order order{};
            order.id = next_id++;
            order.price = price_dist(rng);
            order.quantity = qty_dist(rng);
            order.side = (side_dist(rng) == 0) ? me::Side::BUY : me::Side::SELL;
            order.type = me::OrderType::LIMIT;
            order.timestamp = i;

            active_ids.push_back(order.id);

            BenchEvent ev{};
            ev.is_cancel = false;
            ev.order = order;
            events.push_back(ev);
        }
    }
    return events;
}

}  // namespace

int main() {
    constexpr std::size_t kNumEvents = 1'000'000;
    std::cout << "Generating " << kNumEvents << " events...\n";
    auto events = GenerateWorkload(kNumEvents);

    me::OrderBook book;
    std::vector<std::uint64_t> latencies_ns;
    latencies_ns.reserve(kNumEvents);

    std::size_t total_trades = 0;
    auto total_start = std::chrono::steady_clock::now();

    std::vector<me::Trade> trades; 
    trades.reserve(64);

    for (const auto& ev : events) {
        auto t0 = std::chrono::steady_clock::now();
        if (ev.is_cancel) {
            book.CancelOrder(ev.cancel_id);
        } else {
            book.AddOrder(ev.order, trades);
            total_trades += trades.size();
        }
        auto t1 = std::chrono::steady_clock::now();
        latencies_ns.push_back(
            static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count()));
    }

    auto total_end = std::chrono::steady_clock::now();
    double total_sec =
        std::chrono::duration<double>(total_end - total_start).count();

    std::sort(latencies_ns.begin(), latencies_ns.end());
    auto pct = [&](double p) {
        return latencies_ns[static_cast<std::size_t>(p * static_cast<double>(latencies_ns.size() - 1))];
    };

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "=== Matching Engine v1.0 Baseline ===\n";
    std::cout << "Total Events : " << kNumEvents << "\n";
    std::cout << "Total Trades : " << total_trades << "\n";
    std::cout << "Resting Left : " << book.OrderCount() << "\n";
    std::cout << "Total Time   : " << total_sec << " s\n";
    std::cout << "Throughput   : " << (static_cast<double>(kNumEvents) / total_sec) << " ops/sec\n";
    std::cout << "Latency P50  : " << pct(0.50) << " ns\n";
    std::cout << "Latency P90  : " << pct(0.90) << " ns\n";
    std::cout << "Latency P99  : " << pct(0.99) << " ns\n";
    std::cout << "Latency P99.9: " << pct(0.999) << " ns\n";
    return 0;
}