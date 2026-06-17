#include <complex>
#include <vector>

#include <gtest/gtest.h>

#include "Spectrum.hpp"

TEST(Spectrum, ConstructorSetsSizeAndAllocatesData)
{
    constexpr std::size_t size = 8;
    Spectrum<float> spectrum(size);

    ASSERT_EQ(spectrum.size(), size);
    ASSERT_NE(spectrum.data(), nullptr);
}

TEST(Spectrum, CopyConstructorDeepCopiesData)
{
    Spectrum<double> spectrum(3);
    spectrum.data()[0] = std::complex<double>(1.0, -1.0);
    spectrum.data()[1] = std::complex<double>(2.0, -2.0);
    spectrum.data()[2] = std::complex<double>(3.0, -3.0);

    Spectrum<double> copy(spectrum);
    spectrum.data()[1] = std::complex<double>(9.0, 9.0);

    ASSERT_EQ(copy.size(), 3U);
    ASSERT_NE(copy.data(), spectrum.data());
    EXPECT_EQ(copy.data()[0], std::complex<double>(1.0, -1.0));
    EXPECT_EQ(copy.data()[1], std::complex<double>(2.0, -2.0));
    EXPECT_EQ(copy.data()[2], std::complex<double>(3.0, -3.0));
}

TEST(Spectrum, GetRealReturnsRealParts)
{
    Spectrum<double> spectrum(3);
    auto *data = spectrum.data();
    data[0] = std::complex<double>(1.5, -2.0);
    data[1] = std::complex<double>(-3.25, 4.75);
    data[2] = std::complex<double>(0.0, 9.0);

    const std::vector<double> real = spectrum.getReal();

    ASSERT_EQ(real.size(), 3U);
    EXPECT_DOUBLE_EQ(real[0], 1.5);
    EXPECT_DOUBLE_EQ(real[1], -3.25);
    EXPECT_DOUBLE_EQ(real[2], 0.0);
}

TEST(Spectrum, GetImagReturnsImaginaryParts)
{
    Spectrum<double> spectrum(3);
    auto *data = spectrum.data();
    data[0] = std::complex<double>(1.5, -2.0);
    data[1] = std::complex<double>(-3.25, 4.75);
    data[2] = std::complex<double>(0.0, 9.0);

    const std::vector<double> imag = spectrum.getImag();

    ASSERT_EQ(imag.size(), 3U);
    EXPECT_DOUBLE_EQ(imag[0], -2.0);
    EXPECT_DOUBLE_EQ(imag[1], 4.75);
    EXPECT_DOUBLE_EQ(imag[2], 9.0);
}

TEST(Spectrum, GetMagnReturnsMagnitude)
{
    Spectrum<float> spectrum(3);
    auto *data = spectrum.data();
    data[0] = std::complex<float>(3.0F, 4.0F);
    data[1] = std::complex<float>(5.0F, 12.0F);
    data[2] = std::complex<float>(8.0F, 15.0F);

    const std::vector<float> magn = spectrum.getMagn();

    ASSERT_EQ(magn.size(), 3U);
    EXPECT_FLOAT_EQ(magn[0], 5.0F);
    EXPECT_FLOAT_EQ(magn[1], 13.0F);
    EXPECT_FLOAT_EQ(magn[2], 17.0F);
}

TEST(Spectrum, GetArgReturnsPhase)
{
    Spectrum<double> spectrum(3);
    auto *data = spectrum.data();
    data[0] = std::complex<double>(1.0, 0.0);
    data[1] = std::complex<double>(0.0, 1.0);
    data[2] = std::complex<double>(-1.0, 0.0);

    const std::vector<double> args = spectrum.getArg();

    ASSERT_EQ(args.size(), 3U);
    EXPECT_DOUBLE_EQ(args[0], 0.0);
    EXPECT_NEAR(args[1], 1.5707963267948966, 1e-12);
    EXPECT_NEAR(std::abs(args[2]), 3.1415926535897932, 1e-12);
}

TEST(Spectrum, ClearResetsAllBinsToZero)
{
    Spectrum<double> spectrum(4);
    for (std::size_t i = 0; i < spectrum.size(); ++i)
        spectrum.data()[i] =
            std::complex<double>(static_cast<double>(i + 1), static_cast<double>(i + 2));

    spectrum.clear();

    for (std::size_t i = 0; i < spectrum.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(spectrum.data()[i].real(), 0.0);
        EXPECT_DOUBLE_EQ(spectrum.data()[i].imag(), 0.0);
    }
}
