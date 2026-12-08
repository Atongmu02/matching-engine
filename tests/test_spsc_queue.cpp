#include <gtest/gtest.h>

#include "common/spsc_queue.h"
#include "core/order.h"

#include <thread>
#include <cstdint>

TEST(SpscQueueTest, SpscQueueLogic) 
{
    me::SpscQueue<int, 4> queue;

    EXPECT_TRUE(queue.TryPush(1));
    EXPECT_TRUE(queue.TryPush(2));
    EXPECT_TRUE(queue.TryPush(3));
    EXPECT_TRUE(queue.TryPush(4));
    EXPECT_FALSE(queue.TryPush(5));

    int out = -1;
    EXPECT_TRUE(queue.TryPop(out));
    EXPECT_EQ(out, 1);
}

TEST(SpscQueueTest, ConcurrentProducerConsumerStress) 
{
    constexpr std::uint32_t kCount = 1'000'000;
    me::SpscQueue<int, 1024> queue;

    std::thread producer([&queue]()
    {
        for (std::uint32_t i = 0; i < kCount; i++)
        {
            while (!queue.TryPush(i))
            {
                std::this_thread::yield();
            }
        }
    });

    for (std::uint32_t i = 0; i < kCount; i++)
    {
        int out = 0;
        while (!queue.TryPop(out))
        {
            std::this_thread::yield();
        }
        ASSERT_EQ(out, i);
    }

    producer.join();
    EXPECT_TRUE(queue.EmptyApprox());
}