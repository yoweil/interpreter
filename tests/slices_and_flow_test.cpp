#include <gtest/gtest.h>
#include <lib/interpreter.h>

TEST(SliceTestSuite, StringBasicSlices) {
    std::string code = R"(
        s = "abcdef"
        print(s[0])      // a
        print(s[1:4])    // bcd
        print(s[:2])     // ab
        print(s[3:])     // def
        print(s[:])      // abcdef
        print(s[-2:])    // ef
        print(s[:-3])    // abc
    )";
    std::string expected =
        "a"
        "bcd"
        "ab"
        "def"
        "abcdef"
        "ef"
        "abc";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(SliceTestSuite, ListBasicSlices) {
    std::string code = R"(
        lst = [1,2,3,4,5]
        print(len(lst[:]))      // 5
        print(len(lst[1:4]))    // 3 -> elements 2,3,4
        print(len(lst[-2:]))    // 2 -> 4,5
        print(len(lst[:-3]))    // 2 -> 1,2
    )";
    std::string expected =
        "5"
        "3"
        "2"
        "2";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(FlowControlSuite, BreakAndContinueInWhile) {
    std::string code = R"(
        i = 0
        while i < 10
            i = i + 1
            if i == 3 then continue end if
            if i == 6 then break end if
            print(i)
        end while
    )";
    std::string expected = "1245";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(FlowControlSuite, BreakAndContinueInFor) {
    std::string code = R"(
        sum = 0
        for x in range(0,10,1)
            if x == 2 then continue end if
            if x == 5 then break end if
            sum = sum + x
        end for
        print(sum)
    )";
    std::string expected = "8";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(FunctionReturnSuite, EarlyReturnSkipsFollowing) {
    std::string code = R"(
        f = function(x)
            if x > 0 then
                return 42
                print(239) // unreachable
            end if
            return 0
        end function
        print(f(1))
    )";
    std::string expected = "42";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}
