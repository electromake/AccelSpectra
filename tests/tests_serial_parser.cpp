#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

#include "SerialParser.hpp"

TEST(SerialParser, SingleCharacter)
{
    SerialParser<int> sp(3);
    unsigned char data[] = "-9,-8,-7\n"
                           "-6,-5,-4\n"
                           "-3,-2,-1\n"
                           "-0,-0,-0\n"
                           "+0,+0,+0\n"
                           "1,2,3\n"
                           "4,5,6\n"
                           "7,8,9\n"
                           "+1,+2,+3\n"
                           "+4,+5,+6\n"
                           "+7,+8,+9\n";

    std::vector<std::vector<int>> expected_line = {
        {-9, -8, -7},
        {-6, -5, -4},
        {-3, -2, -1},
        {0, 0, 0},
        {0, 0, 0},
        {1, 2, 3},
        {4, 5, 6},
        {7, 8, 9},
        {1, 2, 3},
        {4, 5, 6},
        {7, 8, 9},
    };
    std::size_t n = sizeof(data) - 1;
    ASSERT_EQ(sp.size(), 3);
    std::size_t line_idx = 0;
    for (std::size_t i = 0; i < n; i++)
    {
        if (sp.consume_byte(data[i]))
        {
            ASSERT_EQ(sp.getData(), expected_line[line_idx++]);
        }
    }
}

TEST(SerialParser, ManyCharacters)
{
    SerialParser<int> sp(2);
    unsigned char data[] = "-123,9998\n";
    std::size_t n = sizeof(data) - 1;
    for (std::size_t i = 0; i < n; i++)
    {
        if (sp.consume_byte(data[i]))
        {
            ASSERT_EQ(sp.getData(), std::vector<int>({-123, 9998}));
        }
    }
}

TEST(SerialParser, IntegerBoundaries)
{
    {
        SerialParser<int> sp(1);
        const std::string data = std::to_string(std::numeric_limits<int>::max()) + "\n";
        for (const char ch : data)
        {
            if (sp.consume_byte(static_cast<unsigned char>(ch)))
            {
                ASSERT_EQ(sp.getData(), std::vector<int>({std::numeric_limits<int>::max()}));
            }
        }
    }

    {
        SerialParser<int> sp(1);
        const std::string data = std::to_string(std::numeric_limits<int>::min()) + "\n";
        for (const char ch : data)
        {
            if (sp.consume_byte(static_cast<unsigned char>(ch)))
            {
                ASSERT_EQ(sp.getData(), std::vector<int>({std::numeric_limits<int>::min()}));
            }
        }
    }
}

TEST(SerialParser, IntegerOverflowThrows)
{
    {
        SerialParser<int> sp(1);
        const std::string data = std::to_string(std::numeric_limits<int>::max()) + "0\n";
        for (std::size_t i = 0; i < data.size() - 2; i++)
            ASSERT_FALSE(sp.consume_byte(static_cast<unsigned char>(data[i])));
        EXPECT_THROW(sp.consume_byte(static_cast<unsigned char>(data[data.size() - 2])), std::runtime_error);
    }

    {
        SerialParser<int> sp(1);
        const std::string data = std::to_string(std::numeric_limits<int>::min()) + "0\n";
        for (std::size_t i = 0; i < data.size() - 2; i++)
            ASSERT_FALSE(sp.consume_byte(static_cast<unsigned char>(data[i])));
        EXPECT_THROW(sp.consume_byte(static_cast<unsigned char>(data[data.size() - 2])), std::runtime_error);
    }
}

TEST(SerialParser, LeadingZeros)
{
    SerialParser<int> sp(5);
    unsigned char data[] = "-00123,0000,+000,-000,000555\n";
    std::size_t n = sizeof(data) - 1;
    for (std::size_t i = 0; i < n; i++)
    {
        if (sp.consume_byte(data[i]))
        {
            ASSERT_EQ(sp.getData(), std::vector<int>({-123, 0, 0, 0, 555}));
        }
    }
}

TEST(SerialParser, FieldCountMatchesExpected)
{
    {
        SerialParser<int> sp(3);
        unsigned char data[] = "+10,+20,+30\n";
        std::size_t n = sizeof(data) - 1;
        bool parsed_line = false;

        for (std::size_t i = 0; i < n; i++)
        {
            if (sp.consume_byte(data[i]))
            {
                parsed_line = true;
                ASSERT_EQ(sp.getData(), std::vector<int>({10, 20, 30}));
            }
        }

        ASSERT_TRUE(parsed_line);
    }

    {
        SerialParser<int> sp(3);
        unsigned char data[] = "+10,+20\n";
        for (std::size_t i = 0; i < (sizeof(data) - 2); i++)
            ASSERT_FALSE(sp.consume_byte(data[i]));
        EXPECT_THROW(sp.consume_byte(data[sizeof(data) - 2]), std::length_error);
    }

    {
        SerialParser<int> sp(3);
        unsigned char data[] = "+10,+20,+30,+40\n";
        for (std::size_t i = 0; i < 11; i++)
            ASSERT_FALSE(sp.consume_byte(data[i]));
        EXPECT_THROW(sp.consume_byte(data[11]), std::length_error);
    }
}

TEST(SerialParser, NoDigits)
{
    SerialParser<int> sp(1);
    unsigned char data[] = "\n";
    std::size_t n = sizeof(data) - 1;
    for (std::size_t i = 0; i < n; i++)
        EXPECT_THROW(sp.consume_byte(data[i]), std::runtime_error);

    unsigned char data_2[] = "+\n";
    ASSERT_FALSE(sp.consume_byte(data_2[0]));
    EXPECT_THROW(sp.consume_byte(data_2[1]), std::runtime_error);

    unsigned char data_3[] = "-\n";
    ASSERT_FALSE(sp.consume_byte(data_3[0]));
    EXPECT_THROW(sp.consume_byte(data_3[1]), std::runtime_error);

    {
        SerialParser<int> sp_2(2);
        unsigned char data_4[] = ",55\n";
        EXPECT_THROW(sp_2.consume_byte(data_4[0]), std::runtime_error);
    }

    {
        SerialParser<int> sp_2(2);
        unsigned char data_5[] = "+,55\n";
        ASSERT_FALSE(sp_2.consume_byte(data_5[0]));
        EXPECT_THROW(sp_2.consume_byte(data_5[1]), std::runtime_error);
    }

    {
        SerialParser<int> sp_2(2);
        unsigned char data_6[] = "-,55\n";
        ASSERT_FALSE(sp_2.consume_byte(data_6[0]));
        EXPECT_THROW(sp_2.consume_byte(data_6[1]), std::runtime_error);
    }
}

TEST(SerialParser, PlusMinusSignAfterDigits)
{
    {
        SerialParser<int> sp(1);
        unsigned char data[] = "+0-123\n";
        ASSERT_FALSE(sp.consume_byte(data[0]));
        ASSERT_FALSE(sp.consume_byte(data[1]));
        EXPECT_THROW(sp.consume_byte(data[2]), std::runtime_error);
    }

    {
        SerialParser<int> sp(1);
        unsigned char data[] = "+0+123\n";
        ASSERT_FALSE(sp.consume_byte(data[0]));
        ASSERT_FALSE(sp.consume_byte(data[1]));
        EXPECT_THROW(sp.consume_byte(data[2]), std::runtime_error);
    }

    {
        SerialParser<int> sp(1);
        unsigned char data[] = "0-123\n";
        ASSERT_FALSE(sp.consume_byte(data[0]));
        EXPECT_THROW(sp.consume_byte(data[1]), std::runtime_error);
    }

    {
        SerialParser<int> sp(1);
        unsigned char data[] = "0+123\n";
        ASSERT_FALSE(sp.consume_byte(data[0]));
        EXPECT_THROW(sp.consume_byte(data[1]), std::runtime_error);
    }

    {
        SerialParser<int> sp(2);
        unsigned char data[] = "12,+34-5\n";
        ASSERT_FALSE(sp.consume_byte(data[0]));
        ASSERT_FALSE(sp.consume_byte(data[1]));
        ASSERT_FALSE(sp.consume_byte(data[2]));
        ASSERT_FALSE(sp.consume_byte(data[3]));
        ASSERT_FALSE(sp.consume_byte(data[4]));
        ASSERT_FALSE(sp.consume_byte(data[5]));
        EXPECT_THROW(sp.consume_byte(data[6]), std::runtime_error);
    }

    {
        SerialParser<int> sp(2);
        unsigned char data[] = "12,-34+5\n";
        ASSERT_FALSE(sp.consume_byte(data[0]));
        ASSERT_FALSE(sp.consume_byte(data[1]));
        ASSERT_FALSE(sp.consume_byte(data[2]));
        ASSERT_FALSE(sp.consume_byte(data[3]));
        ASSERT_FALSE(sp.consume_byte(data[4]));
        ASSERT_FALSE(sp.consume_byte(data[5]));
        EXPECT_THROW(sp.consume_byte(data[6]), std::runtime_error);
    }

    {
        SerialParser<int> sp(2);
        unsigned char data[] = "1,345+\n";
        ASSERT_FALSE(sp.consume_byte(data[0]));
        ASSERT_FALSE(sp.consume_byte(data[1]));
        ASSERT_FALSE(sp.consume_byte(data[2]));
        ASSERT_FALSE(sp.consume_byte(data[3]));
        ASSERT_FALSE(sp.consume_byte(data[4]));
        EXPECT_THROW(sp.consume_byte(data[5]), std::runtime_error);
    }
}

TEST(SerialParser, DiscardsMalformedLineUntilNewlineAndParsesNextLine)
{
    SerialParser<int> sp(3);
    const std::string data = "12,x34,56\n7,8,9\n";
    bool parsed_line = false;

    ASSERT_FALSE(sp.consume_byte(static_cast<unsigned char>(data[0])));
    ASSERT_FALSE(sp.consume_byte(static_cast<unsigned char>(data[1])));
    ASSERT_FALSE(sp.consume_byte(static_cast<unsigned char>(data[2])));
    EXPECT_THROW(sp.consume_byte(static_cast<unsigned char>(data[3])), std::runtime_error);

    for (std::size_t i = 4; i < data.size(); ++i)
    {
        if (sp.consume_byte(static_cast<unsigned char>(data[i])))
        {
            parsed_line = true;
            EXPECT_EQ(sp.getData(), std::vector<int>({7, 8, 9}));
        }
    }

    EXPECT_TRUE(parsed_line);
}
