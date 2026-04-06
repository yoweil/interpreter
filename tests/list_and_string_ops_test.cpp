#include <gtest/gtest.h>
#include <lib/interpreter.h>

TEST(ListStringOps, ListRepeatMul) {
    std::string code = R"(
        a = [1,2]
        b = a * 3
        print(b)
    )";
    std::string expected = "[1, 2, 1, 2, 1, 2]";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(ListStringOps, ListRepeatMulReversed) {
    std::string code = R"(
        a = [3]
        b = 4 * a
        print(b)
    )";
    std::string expected = "[3, 3, 3, 3]";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(ListStringOps, ListRepeatCompound) {
    std::string code = R"(
        a = [5,6]
        a *= 2
        print(a)
    )";
    std::string expected = "[5, 6, 5, 6]";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(ListStringOps, StringLexCompare) {
    std::string code = R"(
        if "apple" < "banana" then print("ok") end if
    )";
    std::string expected = "ok";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(ListStringOps, StringRepeatBothOrders) {
    std::string code = R"(
        print("ab" * 3)
        print(2 * "xy")
    )";
    std::string expected = "abababxyxy";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}
