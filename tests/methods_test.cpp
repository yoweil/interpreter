#include <gtest/gtest.h>

#include "../src/lexer/lexer.hpp"
#include "../src/parser/parser.hpp"
#include "../lib/interpreter.h"

#include <sstream>

bool runScriptAndCaptureOutput(const std::string& src, std::string& out) {
    std::istringstream in(src);
    std::ostringstream oss;
    std::streambuf* oldCerr = std::cerr.rdbuf();
    std::cerr.rdbuf(oss.rdbuf());
    bool ok = interpret(in, oss);
    std::cerr.rdbuf(oldCerr);
    out = oss.str();
    return ok;
}

TEST(MethodsTest, MethodAsFieldReturnsValue) {
    std::string src = R"(
        type Point(x, y) end
        area = function(self)
            return self.x * self.y
        end function
        p = Point(3, 4)
        p.area = area
        print(p.area())
    )";
    std::string out;
    bool ok = runScriptAndCaptureOutput(src, out);
    if (!ok) {
        std::cerr << "Interpreter output:\n" << out << std::endl;
    }
    ASSERT_TRUE(ok);
    EXPECT_EQ(out, "12");
}

TEST(MethodsTest, MethodMutatesObject) {
    std::string src = R"(
        type Counter(v) end
        inc = function(self)
            self.v = self.v + 1
            return self.v
        end function
        c = Counter(0)
        c.inc = inc
        print(c.inc())
        print(c.inc())
    )";
    std::string out;
    ASSERT_TRUE(runScriptAndCaptureOutput(src, out));
    EXPECT_EQ(out, "12");
}
