#pragma once

#include <cstddef>
#include <fftw3.h>
#include "SignalWindow.hpp"
#include "Spectrum.hpp"

class FFTPipeline
{
private:
    fftw_plan forward_plan_;
    std::size_t planned_input_size_;
    std::size_t planned_output_size_;

    void destroy_plan();

public:
    FFTPipeline();
    ~FFTPipeline();

    FFTPipeline(const FFTPipeline &) = delete;
    FFTPipeline &operator=(const FFTPipeline &) = delete;

    void create_plan(SignalWindow<double> &sw, Spectrum<double> &spec);
    void calc(SignalWindow<double> &sw, Spectrum<double> &spec) const;
};
