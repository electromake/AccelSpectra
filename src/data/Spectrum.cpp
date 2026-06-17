#include "Spectrum.hpp"

#include <algorithm>

template <typename T>
Spectrum<T>::Spectrum(const std::size_t size) : spec_(size),
                                                magn_(size),
                                                arg_(size),
                                                real_(size),
                                                imag_(size)
{
}

template <typename T>
std::complex<T> *Spectrum<T>::data() { return spec_.data(); }

template <typename T>
const std::complex<T> *Spectrum<T>::data() const { return spec_.data(); }

template <typename T>
std::size_t Spectrum<T>::size() const { return spec_.size(); }

template <typename T>
void Spectrum<T>::resize(const std::size_t size)
{
    if (size == spec_.size())
        return;

    spec_.resize(size);
    magn_.resize(size);
    arg_.resize(size);
    real_.resize(size);
    imag_.resize(size);
}

template <typename T>
const std::vector<T> &Spectrum<T>::getReal()
{
    for (std::size_t i = 0; i < spec_.size(); i++)
        real_[i] = spec_[i].real();
    return real_;
}

template <typename T>
const std::vector<T> &Spectrum<T>::getImag()
{
    for (std::size_t i = 0; i < spec_.size(); i++)
        imag_[i] = spec_[i].imag();
    return imag_;
}

template <typename T>
const std::vector<T> &Spectrum<T>::getMagn()
{
    for (std::size_t i = 0; i < spec_.size(); i++)
        magn_[i] = std::abs(spec_[i]);
    return magn_;
}

template <typename T>
const std::vector<T> &Spectrum<T>::getArg()
{
    for (std::size_t i = 0; i < spec_.size(); i++)
        arg_[i] = std::arg(spec_[i]);
    return arg_;
}

template <typename T>
void Spectrum<T>::clear()
{
    std::fill(spec_.begin(), spec_.end(), std::complex<T>{});
    std::fill(magn_.begin(), magn_.end(), T{});
    std::fill(arg_.begin(), arg_.end(), T{});
    std::fill(real_.begin(), real_.end(), T{});
    std::fill(imag_.begin(), imag_.end(), T{});
}

template class Spectrum<double>;
template class Spectrum<float>;
