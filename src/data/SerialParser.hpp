#pragma once

#include <cctype>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

template <typename T>
class SerialParser
{
private:
    std::size_t cursor_;
    std::vector<T> line_data_;
    T sign_;
    std::size_t digits_;
    bool digits_started_;
    bool sign_seen_;
    bool discard_until_newline_;
    bool end_of_line_;

public:
    SerialParser(const std::size_t n);
    ~SerialParser() = default;
    std::size_t size() const;
    bool consume_byte(unsigned char data);
    std::vector<T> getData() const;
    T getValue(const std::size_t i) const;
};
