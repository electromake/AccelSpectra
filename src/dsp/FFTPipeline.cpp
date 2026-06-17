#include "FFTPipeline.hpp"

#include <stdexcept>

FFTPipeline::FFTPipeline() : forward_plan_(nullptr),
                             planned_input_size_(0),
                             planned_output_size_(0) {}

FFTPipeline::~FFTPipeline() { destroy_plan(); }

void FFTPipeline::destroy_plan()
{
    if (forward_plan_ != nullptr)
    {
        fftw_destroy_plan(forward_plan_);
        forward_plan_ = nullptr;
        planned_input_size_ = 0;
        planned_output_size_ = 0;
    }
}

void FFTPipeline::create_plan(SignalWindow<double> &sw, Spectrum<double> &spectrum)
{
    const std::size_t input_size = sw.size();
    const std::size_t expected_output_size = input_size / 2 + 1;

    if (spectrum.size() != expected_output_size)
        throw std::invalid_argument("Spectrum size must be input_size/2 + 1 for r2c FFT.");

    if (input_size == 0)
        throw std::invalid_argument("Input signal window size must be greater than 0.");

    destroy_plan();

    // See: https://www.fftw.org/fftw3_doc/One_002dDimensional-DFTs-of-Real-Data.html
    fftw_complex *out = reinterpret_cast<fftw_complex *>(spectrum.data());
    forward_plan_ = fftw_plan_dft_r2c_1d(static_cast<int>(input_size), sw.data(), out, FFTW_ESTIMATE);

    if (forward_plan_ == nullptr)
        throw std::runtime_error("Cannot create forward FFTW plan.");

    planned_input_size_ = input_size;
    planned_output_size_ = expected_output_size;
}

void FFTPipeline::calc(SignalWindow<double> &sw, Spectrum<double> &spectrum) const
{
    if (forward_plan_ == nullptr)
        throw std::logic_error("FFTW plan not initialized. Call create_plan() first.");

    if (planned_input_size_ != sw.size())
        throw std::invalid_argument("Signal size does not match current FFTW plan.");

    if (planned_output_size_ != spectrum.size())
        throw std::invalid_argument("Spectrum size does not match current FFTW plan.");

    fftw_complex *out = reinterpret_cast<fftw_complex *>(spectrum.data());
    fftw_execute_dft_r2c(forward_plan_, sw.data(), out);
}
