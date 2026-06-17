#include <gtest/gtest.h>

#include "SignalWindow.hpp"

TEST(SignalWindow, ConstructorSetsSizeAndAllocatesData)
{
    constexpr std::size_t size = 8;
    SignalWindow<float> window(size);

    ASSERT_EQ(window.size(), size);
    ASSERT_NE(window.data(), nullptr);
}

TEST(SignalWindow, CopyConstructorPerformsDeepCopy)
{
    constexpr std::size_t size = 6;
    SignalWindow<double> original(size);
    for (std::size_t i = 0; i < size; ++i)
        original.data()[i] = static_cast<double>(i) * 1.5;

    SignalWindow<double> copy(original);

    ASSERT_EQ(copy.size(), original.size());
    ASSERT_NE(copy.data(), original.data());
    for (std::size_t i = 0; i < size; ++i)
        ASSERT_DOUBLE_EQ(copy.data()[i], original.data()[i]);
}

TEST(SignalWindow, AssignmentCopiesData)
{
    constexpr std::size_t size = 5;
    SignalWindow<float> source(size);
    SignalWindow<float> target(2);

    for (std::size_t i = 0; i < size; ++i)
        source.data()[i] = static_cast<float>(i + 1);

    SignalWindow<float> &result = (target = source);

    ASSERT_EQ(&result, &target);
    ASSERT_EQ(target.size(), source.size());
    ASSERT_NE(target.data(), source.data());
    for (std::size_t i = 0; i < size; ++i)
        ASSERT_FLOAT_EQ(target.data()[i], source.data()[i]);
}

TEST(SignalWindow, SelfAssignmentIsNoOp)
{
    constexpr std::size_t size = 4;
    SignalWindow<double> window(size);
    for (std::size_t i = 0; i < size; ++i)
        window.data()[i] = static_cast<double>(10 + i);

    double *before_ptr = window.data();
    window = window;

    ASSERT_EQ(window.data(), before_ptr);
    for (std::size_t i = 0; i < size; ++i)
        ASSERT_DOUBLE_EQ(window.data()[i], static_cast<double>(10 + i));
}
