#ifndef CPP_INTERPRETER_PROJECT_LEXER_H
#define CPP_INTERPRETER_PROJECT_LEXER_H

#include <cstddef>
#include <string>

#include "token.h"

class Lexer {
public:
    explicit Lexer(const std::string &source);
    Token nextToken();

private:
    std::string src;
    std::size_t i = 0;
    char ch = '\0';
    int row = 1;
    int col = 0;

    void advance();
    char peek() const;
    bool peekIsdigit() const;
    void skipSpacesAndComments();
};

#endif
