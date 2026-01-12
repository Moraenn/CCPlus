// C++-like interpreter
// Build: g++ -std=c++23 cpp_interpreter_project/main.cpp cpp_interpreter_project/lexer.cpp cpp_interpreter_project/parser.cpp cpp_interpreter_project/interpreter.cpp -o cpp_interpreter_project/cpp_interpreter

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "lexer.h"
#include "parser.h"
#include "interpreter.h"

static std::string readFileToString(const std::string &path) {
    std::ifstream in(path, std::ios::in | std::ios::binary);
    if (!in) return "";
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

int main(int /*argc*/, char** /*argv*/) {
    std::string filename;
    std::cout << "Enter source filename (e.g. sample.ccp): ";
    std::getline(std::cin, filename);

    if (filename.empty()) {
        std::cout << "No filename provided. Using default: sample.ccp\n";
        filename = "sample.ccp";
    }

    std::ifstream fin_check(filename);
    if (!fin_check.is_open()) {
        std::cerr << "Cannot open file: " << filename << "\n";
        return 1;
    }
    fin_check.close();

    std::string src = readFileToString(filename);
    if (src.empty()) {
        std::cout << "Warning: file is empty or contains no data.\n";
    }

    Lexer lx(src);
    std::vector<Token> tokens;
    while (true) {
        Token t = lx.nextToken();
        tokens.push_back(t);
        if (t.type == T_EOF) break;
    }

    Parser parser(tokens);
    auto ast = parser.parseProgram();

    std::cout << "\n=== AST dump ===\n";
    ast->dump(0);
    try {
        Interpreter interp;
        interp.executeBlock(ast.get());
    } catch (const std::exception &ex) {
        std::cerr << "Error: " << ex.what() << std::endl;
    }
    return 0;
}
