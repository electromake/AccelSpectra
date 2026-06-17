#include "DSP.hpp"

#include <stdexcept>

#include "BlackmanWindow.hpp"
#include "HammingWindow.hpp"
#include "HannWindow.hpp"
#include "RectangularWindow.hpp"

const QVector<QPair<DSP::WindowSize, QString>> &DSP::windowSizes()
{
    static const QVector<QPair<DSP::WindowSize, QString>> window_sizes = {qMakePair(DSP::WindowSize::SIZE_64, "64"),
                                                                          qMakePair(DSP::WindowSize::SIZE_128, "128"),
                                                                          qMakePair(DSP::WindowSize::SIZE_256, "256"),
                                                                          qMakePair(DSP::WindowSize::SIZE_512, "512"),
                                                                          qMakePair(DSP::WindowSize::SIZE_1024, "1024"),
                                                                          qMakePair(DSP::WindowSize::SIZE_2048, "2048"),
                                                                          qMakePair(DSP::WindowSize::SIZE_4096, "4096")};
    return window_sizes;
}

QPair<DSP::WindowSize, QString> DSP::windowSize(const quint64 index)
{
    const QVector<QPair<DSP::WindowSize, QString>> &window_sizes = DSP::windowSizes();
    if (index >= static_cast<quint64>(window_sizes.size()))
        throw std::out_of_range("Window size index is out of range.");
    return window_sizes[static_cast<qsizetype>(index)];
}

std::optional<DSP::WindowSize> DSP::windowSizeFromValue(const quint64 value)
{
    for (const auto &window_size : DSP::windowSizes())
    {
        if (static_cast<quint64>(window_size.first) == value)
            return window_size.first;
    }
    return std::nullopt;
}

const QVector<QPair<DSP::WindowHopping, QString>> &DSP::hoppingSizes()
{
    static const QVector<QPair<DSP::WindowHopping, QString>> hopping_sizes = {
        qMakePair(DSP::WindowHopping::HOP_25_PERCENT, "25 %"),
        qMakePair(DSP::WindowHopping::HOP_50_PERCENT, "50 %"),
        qMakePair(DSP::WindowHopping::HOP_75_PERCENT, "75 %"),
        qMakePair(DSP::WindowHopping::HOP_100_PERCENT, "100 %")};
    return hopping_sizes;
}

QPair<DSP::WindowHopping, QString> DSP::hoppingSize(const quint64 index)
{
    const QVector<QPair<DSP::WindowHopping, QString>> &hopping_sizes = hoppingSizes();
    if (index >= static_cast<quint64>(hopping_sizes.size()))
        throw std::out_of_range("Hopping size index is out of range.");
    return hopping_sizes[static_cast<qsizetype>(index)];
}

std::optional<DSP::WindowHopping> DSP::windowHoppingFromValue(const quint64 value)
{
    for (const auto &hopping_size : DSP::hoppingSizes())
    {
        if (static_cast<quint64>(hopping_size.first) == value)
            return hopping_size.first;
    }
    return std::nullopt;
}

const QVector<QPair<DSP::WindowType, QString>> &DSP::windowTypes()
{
    static const QVector<QPair<DSP::WindowType, QString>> window_labels = {qMakePair(DSP::WindowType::Blackman, "Blackman"),
                                                                           qMakePair(DSP::WindowType::Hamming, "Hamming"),
                                                                           qMakePair(DSP::WindowType::Hann, "Hann"),
                                                                           qMakePair(DSP::WindowType::Rectangular, "Rectangular")};

    return window_labels;
}

const QPair<DSP::WindowType, QString> &DSP::windowType(const quint64 index)
{
    const QVector<QPair<DSP::WindowType, QString>> &window_labels = DSP::windowTypes();
    if (index >= static_cast<quint64>(window_labels.size()))
        throw std::out_of_range("Window type index is out of range.");
    return window_labels[static_cast<qsizetype>(index)];
}

std::optional<DSP::WindowType> DSP::windowTypeFromValue(const quint64 value)
{
    for (const auto &window_type : DSP::windowTypes())
    {
        if (static_cast<quint64>(window_type.first) == value)
            return window_type.first;
    }
    return std::nullopt;
}

quint64 DSP::windowSizeValue(const DSP::WindowSize window_size_enum)
{
    switch (window_size_enum)
    {
    case DSP::WindowSize::SIZE_64:
        return 64;
        break;
    case DSP::WindowSize::SIZE_128:
        return 128;
        break;
    case DSP::WindowSize::SIZE_256:
        return 256;
        break;
    case DSP::WindowSize::SIZE_512:
        return 512;
        break;
    case DSP::WindowSize::SIZE_1024:
        return 1024;
        break;
    case DSP::WindowSize::SIZE_2048:
        return 2048;
        break;
    case DSP::WindowSize::SIZE_4096:
        return 4096;
        break;
    default:
        throw std::invalid_argument("Unknown window size type.");
        break;
    }
}

quint64 DSP::windowHoppingValue(const DSP::WindowHopping window_hopping_enum)
{
    switch (window_hopping_enum)
    {
    case DSP::WindowHopping::HOP_25_PERCENT:
        return 25;
        break;
    case DSP::WindowHopping::HOP_50_PERCENT:
        return 50;
        break;
    case DSP::WindowHopping::HOP_75_PERCENT:
        return 75;
        break;
    case DSP::WindowHopping::HOP_100_PERCENT:
        return 100;
        break;
    default:
        throw std::invalid_argument("Unknown window hopping type.");
        break;
    }
}

quint64 DSP::hoppingSamples(const DSP::WindowSize window_size_enum, const DSP::WindowHopping window_hopping_enum)
{
    return windowSizeValue(window_size_enum) * windowHoppingValue(window_hopping_enum) / 100;
}

std::unique_ptr<WindowBase> DSP::windowTypeObject(const DSP::WindowType window_type_enum, const DSP::WindowSize window_size_enum)
{
    switch (window_type_enum)
    {
    case DSP::WindowType::Blackman:
        return std::make_unique<BlackmanWindow>(DSP::windowSizeValue(window_size_enum));
        break;
    case DSP::WindowType::Hamming:
        return std::make_unique<HammingWindow>(DSP::windowSizeValue(window_size_enum));
        break;
    case DSP::WindowType::Hann:
        return std::make_unique<HannWindow>(DSP::windowSizeValue(window_size_enum));
        break;
    case DSP::WindowType::Rectangular:
        return std::make_unique<RectangularWindow>(DSP::windowSizeValue(window_size_enum));
        break;
    default:
        throw std::invalid_argument("Unknown window type.");
        break;
    }
}
