#pragma once

#include <memory>
#include <optional>

#include "WindowBase.hpp"

#include <QPair>
#include <QString>
#include <QVector>

class DSP
{
public:
    DSP() = default;
    ~DSP() = default;

    enum class WindowSize : quint64
    {
        SIZE_64 = 64,
        SIZE_128 = 128,
        SIZE_256 = 256,
        SIZE_512 = 512,
        SIZE_1024 = 1024,
        SIZE_2048 = 2048,
        SIZE_4096 = 4096
    };

    enum class WindowType : quint64
    {
        Blackman = 0,
        Hamming = 1,
        Hann = 2,
        Rectangular = 3
    };

    enum class WindowHopping : quint64
    {
        HOP_25_PERCENT = 25,
        HOP_50_PERCENT = 50,
        HOP_75_PERCENT = 75,
        HOP_100_PERCENT = 100,
    };

    static const QVector<QPair<DSP::WindowSize, QString>> &windowSizes();
    static QPair<DSP::WindowSize, QString> windowSize(const quint64 index);
    static std::optional<DSP::WindowSize> windowSizeFromValue(const quint64 value);

    static const QVector<QPair<DSP::WindowHopping, QString>> &hoppingSizes();
    static QPair<DSP::WindowHopping, QString> hoppingSize(const quint64 index);
    static std::optional<DSP::WindowHopping> windowHoppingFromValue(const quint64 value);

    static const QVector<QPair<DSP::WindowType, QString>> &windowTypes();
    static const QPair<DSP::WindowType, QString> &windowType(const quint64 index);
    static std::optional<DSP::WindowType> windowTypeFromValue(const quint64 value);

    static quint64 windowSizeValue(const DSP::WindowSize window_size_enum);
    static quint64 windowHoppingValue(const DSP::WindowHopping window_hopping_enum);
    static quint64 hoppingSamples(const DSP::WindowSize window_size_enum, const DSP::WindowHopping window_hopping_enum);
    static std::unique_ptr<WindowBase> windowTypeObject(const DSP::WindowType window_type_enum, const DSP::WindowSize window_size_enum);
};
