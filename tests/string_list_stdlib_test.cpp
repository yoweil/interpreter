#include <gtest/gtest.h>
#include <lib/interpreter.h>

static std::string run(const std::string& code, bool expectSuccess = true) {
    std::istringstream in(code);
    std::ostringstream out;
    bool ok = interpret(in, out);
    if (expectSuccess)
        EXPECT_TRUE(ok);
    else
        EXPECT_FALSE(ok);
    return out.str();
}

TEST(StringStdlib, LowerUpper) {
    EXPECT_EQ(run("print(lower(\"AbC123\"))"), "abc123");
    EXPECT_EQ(run("print(upper(\"aBc\"))"), "ABC");
}

TEST(StringStdlib, ReplaceBasic) {
    EXPECT_EQ(run("print(replace(\"banana\", \"na\", \"X\"))"), "baXX");
}

TEST(StringStdlib, ReplaceEmptyOld) {
    EXPECT_EQ(run("print(replace(\"abc\", \"\", \"Z\"))"), "abc");
}

TEST(StringStdlib, SplitBasic) {
    EXPECT_EQ(run("s = split(\"a,b,c\", \",\"); print(s)"), "[a, b, c]");
}

TEST(StringStdlib, SplitEmptyDelim) {
    EXPECT_EQ(run("s = split(\"ab\", \"\"); print(s)"), "[a, b]");
}

TEST(StringStdlib, JoinBasic) {
    EXPECT_EQ(run("print(join([1,2,3], \"-\"))"), "1-2-3");
}

TEST(StringStdlib, ToStringAndParseNum) {
    EXPECT_EQ(run("print(to_string(123))"), "123");
    EXPECT_EQ(run("print(parse_num(\"45\"))"), "45");
}

TEST(StringStdlib, ParseNumInvalid) {
    std::istringstream in("print(parse_num(\"4x\"))");
    std::ostringstream out;
    bool ok = interpret(in, out);
    EXPECT_FALSE(ok);
}

TEST(ListStdlib, PushPopInsertRemove) {
    std::string code = R"(
        l = [1,2]
        push(l, 3)
        x = pop(l)
        insert(l, 1, 9)
        remove(l, 9)
        print(l)
    )";
    EXPECT_EQ(run(code), "[1, 2]");
}

TEST(ListStdlib, PopIndexAndNegative) {
    EXPECT_EQ(run("l=[10,20,30]; print(pop(l,1))"), "20");
    EXPECT_EQ(run("l=[10,20,30]; print(pop(l,-1))"), "30");
}

TEST(ListStdlib, PopEmptyError) {
    std::istringstream in("l=[]; print(pop(l))");
    std::ostringstream out;
    bool ok = interpret(in, out);
    EXPECT_FALSE(ok);
}

TEST(ListStdlib, SortNumbers) {
    EXPECT_EQ(run("l=[3,1,2]; sort(l); print(l)"), "[1, 2, 3]");
}

TEST(ListStdlib, SortStrings) {
    EXPECT_EQ(run("l=[\"b\",\"a\"]; sort(l); print(l)"), "[a, b]");
}

TEST(ListStdlib, SortMixedError) {
    std::istringstream in("l=[1,\"a\"]; sort(l)");
    std::ostringstream out;
    bool ok = interpret(in, out);
    EXPECT_FALSE(ok);
}
