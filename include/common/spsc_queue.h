#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <type_traits>
#include <vector>
namespace me
{
    template<typename T, std::size_t Capacity>
    class SpscQueue
    {

    static_assert(Capacity >= 2 && (Capacity & (Capacity - 1)) == 0,
                  "Capacity must be a power of 2 and >= 2");
    static_assert(std::is_trivially_copyable_v<T>,
                  "T should be trivially copyable for low-latency SPSC queue");

public:
        SpscQueue(): buffer_(Capacity){};
        SpscQueue(const SpscQueue&) = delete;
        SpscQueue& operator= (const SpscQueue&) = delete;

        bool TryPush(const T& item) noexcept // 仅有生产者产生
        {
            std::size_t head = head_.load(std::memory_order_acquire);
            std::size_t tail = tail_.load(std::memory_order_relaxed);

            if (tail - head >= Capacity)
            {
                return false;
            }
            buffer_[tail & kMask] = item;
            tail_.store(tail + 1, std::memory_order_release);

            return true;
        }

        bool TryPop(T& out) noexcept
        {
            std::size_t head = head_.load(std::memory_order_relaxed);
            std::size_t tail = tail_.load(std::memory_order_acquire);

            if (head == tail)
            {
                return false;
            }

            out = buffer_[head & kMask];
            head_.store(head + 1, std::memory_order_release);

            return true;
        }

        [[nodiscard]] std::size_t SizeApprox() const noexcept
        {
            const std::size_t head = head_.load(std::memory_order_acquire);
            const std::size_t tail = tail_.load(std::memory_order_acquire);

            return head - tail;
        }

        [[nodiscard]] bool EmptyApprox() const noexcept { return SizeApprox() == 0; }
private:
        static constexpr std::size_t kMask = Capacity - 1;

        alignas(64) std::atomic<std::size_t> head_ {0};
        alignas(64) std::atomic<std::size_t> tail_ {0};
        alignas(64) std::vector<T> buffer_ {};
    };
}