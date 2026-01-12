#ifndef CPP_INTERPRETER_PROJECT_TOKEN_H
#define CPP_INTERPRETER_PROJECT_TOKEN_H

#include <string>

enum TokenType {
    T_EOF,
    T_ID,
    T_INT,
    T_FLOAT,
    T_STR,
    T_KW_INT, T_KW_FLOAT, T_KW_STRING, T_KW_BOOL,
    T_KW_IF, T_KW_ELSE, T_KW_WHILE, T_KW_FOR,
    T_KW_TRUE, T_KW_FALSE,
    T_KW_COUT, T_KW_CIN,
    T_EQ, T_PLUS, T_MINUS, T_STAR, T_SLASH, T_MOD,
    T_EQEQ, T_NEQ, T_LT, T_GT, T_LTE, T_GTE,
    T_AND_AND, T_OR_OR, T_NOT,
    T_SHIFT_L, T_SHIFT_R,
    T_SEMI, T_COMMA,
    T_LPAREN, T_RPAREN,
    T_LBRACE, T_RBRACE,
    T_UNKNOWN
};

struct Token {
    TokenType type = T_UNKNOWN;
    std::string lexeme;
    long long intValue = 0;
    double floatValue = 0.0;
    int row = 0;
    int col = 0;
};

#endif
