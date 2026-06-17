#include <array>
#include <atomic>
#include <gtest/gtest.h>
#include <thread>

#include "SPSCVectorCircularBuffer.hpp"

TEST(SPSCVectorCircularBuffer, ConstructorRejectsZeroCapacity)
{
    ASSERT_THROW((SPSCVectorCircularBuffer<int, 3>{0}), std::invalid_argument);
}

TEST(SPSCVectorCircularBuffer, CapacityRoundsUpAndInitialStateIsEmpty)
{
    SPSCVectorCircularBuffer<int, 3> vcb{5};

    ASSERT_EQ(vcb.capacity(), 8);
    ASSERT_TRUE(vcb.empty());
    ASSERT_FALSE(vcb.full());
    ASSERT_EQ(vcb.size(), 0);
    ASSERT_EQ(vcb.free_space(), 8);
}

TEST(SPSCVectorCircularBuffer, PushAndPopArrayValuesPreserveOrder)
{
    SPSCVectorCircularBuffer<int, 3> vcb{4};

    ASSERT_TRUE(vcb.push(std::array<int, 3>{1, 2, 3}));
    ASSERT_TRUE(vcb.push(std::array<int, 3>{4, 5, 6}));
    ASSERT_EQ(vcb.size(), 2);
    ASSERT_EQ(vcb.free_space(), 2);

    std::array<int, 3> out{};
    ASSERT_TRUE(vcb.pop(out));
    ASSERT_EQ(out, (std::array<int, 3>{1, 2, 3}));
    ASSERT_TRUE(vcb.pop(out));
    ASSERT_EQ(out, (std::array<int, 3>{4, 5, 6}));
    ASSERT_TRUE(vcb.empty());
    ASSERT_EQ(vcb.free_space(), vcb.capacity());
}

TEST(SPSCVectorCircularBuffer, PointerOverloadsPreserveFifoOrder)
{
    SPSCVectorCircularBuffer<int, 3> vcb{2};

    int a0 = 10;
    int b0 = 20;
    int c0 = 30;
    int a1 = 40;
    int b1 = 50;
    int c1 = 60;

    ASSERT_TRUE(vcb.push(a0, b0, c0));
    ASSERT_TRUE(vcb.push(a1, b1, c1));
    ASSERT_TRUE(vcb.full());
    ASSERT_FALSE(vcb.push(a0, b0, c0));

    int out0 = 0;
    int out1 = 0;
    int out2 = 0;
    ASSERT_TRUE(vcb.pop(&out0, &out1, &out2));
    const std::array<int, 3> first_out{out0, out1, out2};
    ASSERT_EQ(first_out, (std::array<int, 3>{10, 20, 30}));
    ASSERT_TRUE(vcb.pop(&out0, &out1, &out2));
    const std::array<int, 3> second_out{out0, out1, out2};
    ASSERT_EQ(second_out, (std::array<int, 3>{40, 50, 60}));
    ASSERT_FALSE(vcb.pop(&out0, &out1, &out2));
}

TEST(SPSCVectorCircularBuffer, WrapAroundKeepsFifoSequence)
{
    SPSCVectorCircularBuffer<int, 3> vcb{4};

    ASSERT_TRUE(vcb.push(std::array<int, 3>{1, 2, 3}));
    ASSERT_TRUE(vcb.push(std::array<int, 3>{4, 5, 6}));
    ASSERT_TRUE(vcb.push(std::array<int, 3>{7, 8, 9}));
    ASSERT_TRUE(vcb.push(std::array<int, 3>{10, 11, 12}));
    ASSERT_TRUE(vcb.full());

    std::array<int, 3> out{};
    ASSERT_TRUE(vcb.pop(out));
    ASSERT_EQ(out, (std::array<int, 3>{1, 2, 3}));
    ASSERT_TRUE(vcb.pop(out));
    ASSERT_EQ(out, (std::array<int, 3>{4, 5, 6}));

    ASSERT_TRUE(vcb.push(std::array<int, 3>{13, 14, 15}));
    ASSERT_TRUE(vcb.push(std::array<int, 3>{16, 17, 18}));
    ASSERT_TRUE(vcb.full());

    ASSERT_TRUE(vcb.pop(out));
    ASSERT_EQ(out, (std::array<int, 3>{7, 8, 9}));
    ASSERT_TRUE(vcb.pop(out));
    ASSERT_EQ(out, (std::array<int, 3>{10, 11, 12}));
    ASSERT_TRUE(vcb.pop(out));
    ASSERT_EQ(out, (std::array<int, 3>{13, 14, 15}));
    ASSERT_TRUE(vcb.pop(out));
    ASSERT_EQ(out, (std::array<int, 3>{16, 17, 18}));
    ASSERT_TRUE(vcb.empty());
}

TEST(SPSCVectorCircularBuffer, PushManyAndPopManyUseInterleavedVectors)
{
    SPSCVectorCircularBuffer<int, 3> vcb{4};

    std::array<int, 3> xs{1, 4, 7};
    std::array<int, 3> ys{2, 5, 8};
    std::array<int, 3> zs{3, 6, 9};
    std::array<int, 3> out{};
    std::array<int, 2> out_x{};
    std::array<int, 2> out_y{};
    std::array<int, 2> out_z{};

    ASSERT_EQ(vcb.push_many(xs.size(), xs.data(), ys.data(), zs.data()), 3);
    ASSERT_EQ(vcb.size(), xs.size());
    ASSERT_TRUE(vcb.pop(out));
    ASSERT_EQ(out, (std::array<int, 3>{1, 2, 3}));
    ASSERT_EQ(vcb.pop_many(out_x.size(), out_x.data(), out_y.data(), out_z.data()), 2);
    ASSERT_EQ(out_x, (std::array<int, 2>{4, 7}));
    ASSERT_EQ(out_y, (std::array<int, 2>{5, 8}));
    ASSERT_EQ(out_z, (std::array<int, 2>{6, 9}));
    ASSERT_TRUE(vcb.empty());
}

TEST(SPSCVectorCircularBuffer, PushManyWrapsAndStopsAtRemainingCapacity)
{
    SPSCVectorCircularBuffer<int, 3> vcb{4};

    ASSERT_TRUE(vcb.push(std::array<int, 3>{10, 20, 30}));
    ASSERT_TRUE(vcb.push(std::array<int, 3>{40, 50, 60}));

    std::array<int, 3> popped{};
    ASSERT_TRUE(vcb.pop(popped));
    ASSERT_EQ(popped, (std::array<int, 3>{10, 20, 30}));

    std::array<int, 4> xs{1, 4, 7, 10};
    std::array<int, 4> ys{2, 5, 8, 11};
    std::array<int, 4> zs{3, 6, 9, 12};
    std::array<int, 3> out_x{};
    std::array<int, 3> out_y{};
    std::array<int, 3> out_z{};

    ASSERT_EQ(vcb.push_many(xs.size(), xs.data(), ys.data(), zs.data()), 3);
    ASSERT_TRUE(vcb.full());
    ASSERT_EQ(vcb.pop_many(out_x.size(), out_x.data(), out_y.data(), out_z.data()), 3);
    ASSERT_EQ(out_x, (std::array<int, 3>{40, 1, 4}));
    ASSERT_EQ(out_y, (std::array<int, 3>{50, 2, 5}));
    ASSERT_EQ(out_z, (std::array<int, 3>{60, 3, 6}));
    ASSERT_EQ(vcb.size(), 1);
    ASSERT_TRUE(vcb.pop(popped));
    ASSERT_EQ(popped, (std::array<int, 3>{7, 8, 9}));
    ASSERT_TRUE(vcb.empty());
}

TEST(SPSCVectorCircularBuffer, BatchOperationsRejectNullPointersAndZeroCount)
{
    SPSCVectorCircularBuffer<int, 3> vcb{4};

    std::array<int, 3> values{1, 2, 3};
    std::array<int, 1> output{};

    ASSERT_EQ(vcb.push_many(0, values.data(), values.data(), values.data()), 0);
    ASSERT_EQ(vcb.push_many(values.size(), static_cast<int *>(nullptr), values.data(), values.data()), 0);
    ASSERT_EQ(vcb.pop_many(0, output.data(), output.data(), output.data()), 0);
    ASSERT_EQ(vcb.pop_many(output.size(), static_cast<int *>(nullptr), output.data(), output.data()), 0);
}

TEST(SPSCVectorCircularBuffer, SingleProducerSingleConsumerStressPreservesSynchronizedStreams)
{
    constexpr std::size_t sample_count = 50'000;
    SPSCVectorCircularBuffer<int, 3> vcb{1024};
    std::atomic<bool> producer_done{false};

    std::thread producer(
        [&]()
        {
            for (std::size_t i = 0; i < sample_count;)
            {
                const int x = static_cast<int>(i);
                const int y = static_cast<int>(i + 1);
                const int z = static_cast<int>(i + 2);
                if (vcb.push(x, y, z))
                    ++i;
                else
                    std::this_thread::yield();
            }
            producer_done.store(true, std::memory_order_release);
        });

    std::size_t consumed = 0;
    while (consumed < sample_count)
    {
        int x = -1;
        int y = -1;
        int z = -1;
        if (vcb.pop(&x, &y, &z))
        {
            ASSERT_EQ(x, static_cast<int>(consumed));
            ASSERT_EQ(y, static_cast<int>(consumed + 1));
            ASSERT_EQ(z, static_cast<int>(consumed + 2));
            ++consumed;
        }
        else
        {
            ASSERT_FALSE(producer_done.load(std::memory_order_acquire) && vcb.empty());
            std::this_thread::yield();
        }
    }

    producer.join();
    EXPECT_TRUE(vcb.empty());
}
