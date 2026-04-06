#include <gtest/gtest.h>
#include <lib/interpreter.h>

#include <sstream>
#include <string>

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

TEST(SystemStdlib, RndRange) {
    std::string code = R"(
        x = rnd(10)
        print(x)
    )";
    std::string output = run(code);
    ASSERT_FALSE(output.empty());
    int val = std::stoi(output);
    EXPECT_GE(val, 0);
    EXPECT_LE(val, 9);
}

TEST(SystemStdlib, StacktraceSimple) {
    std::string code = R"(
        a = function()
            b()
        end function

        b = function()
            c()
        end function

        c = function()
            print(stacktrace())
        end function

        a()
    )";
    std::string output = run(code);
    size_t arrows = 0;
    for (size_t pos = 0; (pos = output.find("->", pos)) != std::string::npos;
         ++pos)
        ++arrows;
    EXPECT_GE(arrows, 2u);
}
