#include <gtest/gtest.h>
#include <lib/interpreter.h>

static std::string run(const std::string& code, bool expectSuccess = true) {
    std::istringstream in(code);
    std::ostringstream out;
    bool ok = interpret(in, out);
    if (expectSuccess) {
        EXPECT_TRUE(ok);
    } else {
        EXPECT_FALSE(ok);
    }
    return out.str();
}

TEST(MathStdlib, AbsBasic) {
    std::string code = R"(print(abs(-5)))";
    EXPECT_EQ(run(code), "5");
}

TEST(MathStdlib, CeilFloorRound) {
    std::string code = R"(
        print(ceil(1.2))
        print(floor(3.9))
        print(round(2.49))
        print(round(2.5))
    )";
    EXPECT_EQ(run(code), "2323");
}

TEST(MathStdlib, SqrtBasic) {
    std::string code = R"(print(sqrt(9)))";
    EXPECT_EQ(run(code), "3");
}

TEST(MathStdlib, RangePositiveStep) {
    std::string code = R"(
        r = range(0,5,2)
        print(r)
    )";
    EXPECT_EQ(run(code), "[0, 2, 4]");
}

TEST(MathStdlib, RangeNegativeStep) {
    std::string code = R"(
        r = range(5,0,-2)
        print(r)
    )";
    EXPECT_EQ(run(code), "[5, 3, 1]");
}

TEST(MathStdlib, RangeZeroStepError) {
    std::string code = R"(r = range(0,5,0))";
    std::istringstream in(code);
    std::ostringstream out;
    bool ok = interpret(in, out);
    EXPECT_FALSE(ok);
}

TEST(MathStdlib, SqrtNegativeError) {
    std::string code = R"(print(sqrt(-1)))";
    std::istringstream in(code);
    std::ostringstream out;
    bool ok = interpret(in, out);
    EXPECT_FALSE(ok);
}