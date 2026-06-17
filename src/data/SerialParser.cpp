#include "SerialParser.hpp"

template <typename T>
SerialParser<T>::SerialParser(const std::size_t n) : cursor_(0),
                                                     line_data_(n),
                                                     sign_(1),
                                                     digits_(0),
                                                     digits_started_(false),
                                                     sign_seen_(false),
                                                     discard_until_newline_(false),
                                                     end_of_line_(true)
{
    if (n == 0)
        throw std::length_error("Length must be non zero.");
}

template <typename T>
std::size_t SerialParser<T>::size() const { return line_data_.size(); }

template <typename T>
bool SerialParser<T>::consume_byte(unsigned char data)
{
    if (discard_until_newline_)
    {
        if (data == '\n')
        {
            discard_until_newline_ = false;
            end_of_line_ = true;
        }
        return false;
    }

    if (end_of_line_)
    {
        std::fill(line_data_.begin(), line_data_.end(), 0);
        sign_ = 1;
        sign_seen_ = false;
        digits_ = 0;
        digits_started_ = false;
        cursor_ = 0;
        end_of_line_ = false;
    }

    if (data == '-' || data == '+')
    {
        if (digits_started_ || sign_seen_)
        {
            discard_until_newline_ = true;
            throw std::runtime_error("Syntax error. Not a number.");
        }
        sign_seen_ = true;
        sign_ = (data == '-') ? -1 : +1;
        return false;
    }

    if (std::isdigit(data))
    {
        const T digit = static_cast<T>(data - '0');
        T &value = line_data_[cursor_];

        if (sign_ < 0)
        {
            if (value < (std::numeric_limits<T>::min() + digit) / 10)
            {
                discard_until_newline_ = true;
                throw std::runtime_error("Number is out of range.");
            }
            value = static_cast<T>(value * 10 - digit);
        }
        else
        {
            if (value > (std::numeric_limits<T>::max() - digit) / 10)
            {
                discard_until_newline_ = true;
                throw std::runtime_error("Number is out of range.");
            }
            value = static_cast<T>(value * 10 + digit);
        }

        digits_started_ = true;
        digits_++;
        return false;
    }

    if (data == ',')
    {
        // Empty inner field
        if (digits_ == 0)
        {
            discard_until_newline_ = true;
            throw std::runtime_error("Syntax error. Empty field.");
        }

        // Clear
        digits_ = 0;
        sign_ = 1;
        sign_seen_ = false;
        digits_started_ = false;
        cursor_++;
        if (cursor_ == line_data_.size())
        {
            discard_until_newline_ = true;
            throw std::length_error("Too many data fields.");
        }
        return false;
    }

    if (data == '\n')
    {
        // Empty last field
        if (digits_ == 0)
        {
            end_of_line_ = true;
            throw std::runtime_error("Syntax error. Empty field.");
        }

        if (cursor_ + 1 != line_data_.size())
        {
            end_of_line_ = true;
            throw std::length_error("Not enougth data fields.");
        }

        end_of_line_ = true;
        return true;
    }

    if (data == '\r')
        return false;

    discard_until_newline_ = true;
    throw std::runtime_error("Character not recognised.");

    return false;
}

template <typename T>
std::vector<T> SerialParser<T>::getData() const { return line_data_; }

template <typename T>
T SerialParser<T>::getValue(const std::size_t i) const
{
    if (i >= line_data_.size())
        throw std::out_of_range("Index is out of range.");
    return line_data_[i];
}

template class SerialParser<int>;
template class SerialParser<long int>;
