#include <gtest/gtest.h>
#include <lib/interpreter.h>

TEST(TypesTestSuite, IntTest) {
    std::string code = R"(
        x = 1
        y = 2
        z = 3 * x + y
        print(z)
    )";

    std::string expected = "5";

    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), expected);
}

TEST(TypesTestSuite, UserTypeDeclarationAndConstruction) {
    std::string code = R"(
        type Point(x, y) end
        p = Point(3, 4)
        println(typeof(p))
        println(p.x + p.y)
    )";
    std::string expected =
        "\"Point\"7\n";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));

    std::string out = output.str();
    ASSERT_EQ(out, "Point\n7\n");
}

TEST(TypesTestSuite, UserTypeFieldAccess) {
    std::string code = R"(
        type Pair(a, b) end
        q = Pair(10, 5)
        println(q.a - q.b)
    )";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "5\n");
}

TEST(TypesTestSuite, TypeConstructorArityMismatch) {
    std::string code = R"(
        type Single(v) end
        x = Single(1, 2)
    )";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_FALSE(interpret(input, output));
}

TEST(TypesTestSuite, UserTypeFieldAssignment) {
    std::string code = R"(
        type Point(x, y) end
        p = Point(1, 2)
        p.x = 10
        p.y = p.x * 2
        println(p.x + p.y)
    )";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "30\n");
}

TEST(TypesTestSuite, UserObjectEquality) {
    std::string code = R"(
        type Pair(a, b) end
        p1 = Pair(3, 4)
        p2 = Pair(3, 4)
        p3 = p1
        println(p1 == p2)
        println(p1 == p3)
        p2.a = 5
        println(p1 == p2)
    )";
    std::istringstream input(code);
    std::ostringstream output;
    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "true\ntrue\nfalse\n");
}