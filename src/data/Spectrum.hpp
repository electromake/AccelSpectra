#pragma once

#include <complex>
#include <cstddef>
#include <vector>

template <typename T>
class Spectrum
{
private:
    std::vector<std::complex<T>> spec_;
    std::vector<T> magn_;
    std::vector<T> arg_;
    std::vector<T> real_;
    std::vector<T> imag_;

public:
    Spectrum(const std::size_t size);
    Spectrum(const Spectrum &other) = default;
    ~Spectrum() = default;
    std::complex<T> *data();
    const std::complex<T> *data() const;
    std::size_t size() const;
    void resize(const std::size_t size);
    const std::vector<T> &getReal();
    const std::vector<T> &getImag();
    const std::vector<T> &getMagn();
    const std::vector<T> &getArg();
    void clear();
};
