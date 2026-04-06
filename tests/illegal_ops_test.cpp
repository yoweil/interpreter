#include <gtest/gtest.h>
#include <lib/interpreter.h>

#include <string>
#include <vector>

std::string kUnreachable = "239";

TEST(IllegalOperationsSuite, TypeMixing) {
    std::vector<std::string> values = {
        "123",
        "\"string\"",
        "[1, 2, 3]",
        "function() end function",
        "nil",
    };

    for (int a = 0; a < static_cast<int>(values.size()); ++a) {
        for (int b = a + 1; b < static_cast<int>(values.size()); ++b) {
            std::string src;
            src += "a = " + values[a] + "\n";
            src += "b = " + values[b] + "\n";
            src += "c = a + b\n";
            src += "print(239) // unreachable\n";
            std::istringstream input(src);
            std::ostringstream output;
            ASSERT_FALSE(interpret(input, output));
            ASSERT_FALSE(output.str().ends_with(kUnreachable));
        }
    }
}

TEST(IllegalOperationsSuite, ArgumentCountMismatch) {
    std::string code = R"(
        func = function(value) return 1 end function

        func(1, 2)

        print(239) // unreachable
    )";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_FALSE(interpret(input, output));
    ASSERT_FALSE(output.str().ends_with(kUnreachable));
}
