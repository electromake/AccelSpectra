/**
 * \file SignalWindow.hpp
 * \author Dariusz Szarejko
 * \date 2026.03.10
 * \brief Data structure for the captured signal
 **/
#pragma once

#include <cstddef>
#include <vector>

template <typename T>
class SignalWindow
{
private:
    std::vector<T> data_;

public:
    explicit SignalWindow(const std::size_t size);
    SignalWindow(const SignalWindow &other) = default;
    ~SignalWindow() = default;
    SignalWindow<T> &operator=(const SignalWindow<T> &other) = default;
    std::size_t size() const;
    void resize(const std::size_t size);
    void scale(const T scaling_factor);
    T *data();
    const T *data() const;
    void removeDC();
};
