#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

#include "lib/interpreter.h"
#include "src/lexer/lexer.hpp"
#include "src/parser/parser.hpp"
#include "src/stdlib/lib.hpp"

int runSingleFile(const std::filesystem::path& file) {
    std::ifstream in(file);
    if (!in) {
        std::cerr << "Cannot open file: " << file.string() << "\n";
        return 1;
    }
    std::string source((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
    if (source.empty())
        return 0;
    try {
        Lexer lx(source);
        auto tokens = lx.tokenize();
        Parser parser(std::move(tokens));
        auto program = parser.parseProgram();
        if (!program) {
            std::cerr << "Parse error in " << file.string() << "\n";
            return 2;
        }
        std::ostringstream out;
        ScriptInterpreter interpreter(out);
        interpreter.interpret(*program);
        std::cout << out.str();
    } catch (const std::exception& e) {
        std::cerr << "Error in " << file.string() << ": " << e.what() << "\n";
        return 3;
    }
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: itmoscript <file.is> [more_files.is]\n";
        return 1;
    }
    int rc = 0;
    for (int i = 1; i < argc; ++i) {
        int one = runSingleFile(argv[i]);
        if (one != 0 && rc == 0)
            rc = one;
    }
    return rc;
}