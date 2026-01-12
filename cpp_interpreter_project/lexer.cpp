#include "lexer.h"

#include <cctype>
#include <unordered_map>

static const std::unordered_map<std::string, TokenType> kKeywords = {
    {"int", T_KW_INT}, {"float", T_KW_FLOAT}, {"string", T_KW_STRING}, {"bool", T_KW_BOOL},
    {"if", T_KW_IF}, {"else", T_KW_ELSE}, {"while", T_KW_WHILE}, {"for", T_KW_FOR},
    {"true", T_KW_TRUE}, {"false", T_KW_FALSE},
    {"cout", T_KW_COUT}, {"cin", T_KW_CIN}
};

Lexer::Lexer(const std::string &source) : src(source) {
    i = 0;
    row = 1;
    col = 0;
    ch = src.empty() ? '\0' : src[0];
}

Token Lexer::nextToken() {
    skipSpacesAndComments();
    Token t;
    t.row = row;
    t.col = col;

    if (ch == '\0') {
        t.type = T_EOF;
        t.lexeme = "EOF";
        return t;
    }

    if (std::isalpha(static_cast<unsigned char>(ch)) || ch == '_') {
        std::string s;
        int startCol = col;
        while (ch != '\0' && (ch == '_' || std::isalnum(static_cast<unsigned char>(ch)))) {
            s.push_back(ch);
            advance();
        }
        auto it = kKeywords.find(s);
        if (it != kKeywords.end()) {
            t.type = it->second;
            t.lexeme = s;
        } else {
            t.type = T_ID;
            t.lexeme = s;
        }
        t.col = startCol;
        return t;
    }

    if (std::isdigit(static_cast<unsigned char>(ch)) || (ch == '.' && peekIsdigit())) {
        std::string num;
        int startCol = col;
        bool seenDot = false;
        if (ch == '.') {
            seenDot = true;
            num.push_back('.');
            advance();
        }
        while (ch != '\0' && std::isdigit(static_cast<unsigned char>(ch))) {
            num.push_back(ch);
            advance();
        }
        if (ch == '.') {
            if (!seenDot) {
                seenDot = true;
                num.push_back('.');
                advance();
                while (ch != '\0' && std::isdigit(static_cast<unsigned char>(ch))) {
                    num.push_back(ch);
                    advance();
                }
            }
        }
        if (ch == 'e' || ch == 'E') {
            num.push_back(ch);
            advance();
            if (ch == '+' || ch == '-') {
                num.push_back(ch);
                advance();
            }
            while (ch != '\0' && std::isdigit(static_cast<unsigned char>(ch))) {
                num.push_back(ch);
                advance();
            }
        }
        if (num.find('.') != std::string::npos || num.find('e') != std::string::npos || num.find('E') != std::string::npos) {
            t.type = T_FLOAT;
            t.lexeme = num;
            try { t.floatValue = std::stod(num); } catch(...) { t.floatValue = 0.0; }
        } else {
            t.type = T_INT;
            t.lexeme = num;
            try { t.intValue = std::stoll(num); } catch(...) { t.intValue = 0; }
        }
        t.col = startCol;
        return t;
    }

    if (ch == '"') {
        std::string s;
        int startCol = col;
        advance();
        while (ch != '\0' && ch != '"') {
            if (ch == '\\') {
                advance();
                if (ch == '\0') break;
                if (ch == 'n') { s.push_back('\n'); advance(); }
                else if (ch == 't') { s.push_back('\t'); advance(); }
                else if (ch == 'r') { s.push_back('\r'); advance(); }
                else if (ch == '\\') { s.push_back('\\'); advance(); }
                else if (ch == '"') { s.push_back('"'); advance(); }
                else { s.push_back(ch); advance(); }
            } else {
                s.push_back(ch);
                advance();
            }
        }
        if (ch == '"') advance();
        t.type = T_STR;
        t.lexeme = s;
        t.col = startCol;
        return t;
    }

    if (ch == '=') {
        int startCol = col;
        if (peek() == '=') { advance(); advance(); t.type = T_EQEQ; t.lexeme = "=="; t.col = startCol; return t; }
        advance();
        t.type = T_EQ; t.lexeme = "="; t.col = startCol; return t;
    }
    if (ch == '!') {
        int startCol = col;
        if (peek() == '=') { advance(); advance(); t.type = T_NEQ; t.lexeme = "!="; t.col = startCol; return t; }
        advance();
        t.type = T_NOT; t.lexeme = "!"; t.col = startCol; return t;
    }
    if (ch == '<') {
        int startCol = col;
        if (peek() == '=') { advance(); advance(); t.type = T_LTE; t.lexeme = "<="; t.col = startCol; return t; }
        if (peek() == '<') { advance(); advance(); t.type = T_SHIFT_L; t.lexeme = "<<"; t.col = startCol; return t; }
        advance();
        t.type = T_LT; t.lexeme = "<"; t.col = startCol; return t;
    }
    if (ch == '>') {
        int startCol = col;
        if (peek() == '=') { advance(); advance(); t.type = T_GTE; t.lexeme = ">="; t.col = startCol; return t; }
        if (peek() == '>') { advance(); advance(); t.type = T_SHIFT_R; t.lexeme = ">>"; t.col = startCol; return t; }
        advance();
        t.type = T_GT; t.lexeme = ">"; t.col = startCol; return t;
    }
    if (ch == '&') {
        int startCol = col;
        if (peek() == '&') { advance(); advance(); t.type = T_AND_AND; t.lexeme = "&&"; t.col = startCol; return t; }
    }
    if (ch == '|') {
        int startCol = col;
        if (peek() == '|') { advance(); advance(); t.type = T_OR_OR; t.lexeme = "||"; t.col = startCol; return t; }
    }

    switch (ch) {
        case '+': {  int sc = col; advance(); t.type = T_PLUS;   t.lexeme = "+"; t.col = sc; return t; }
        case '-': {  int sc = col; advance(); t.type = T_MINUS;  t.lexeme = "-"; t.col = sc; return t; }
        case '*': {  int sc = col; advance(); t.type = T_STAR;   t.lexeme = "*"; t.col = sc; return t; }
        case '/': {  int sc = col; advance(); t.type = T_SLASH;  t.lexeme = "/"; t.col = sc; return t; }
        case '%': {  int sc = col; advance(); t.type = T_MOD;    t.lexeme = "%"; t.col = sc; return t; }
        case ';': {  int sc = col; advance(); t.type = T_SEMI;   t.lexeme = ";"; t.col = sc; return t; }
        case ',': {  int sc = col; advance(); t.type = T_COMMA;  t.lexeme = ","; t.col = sc; return t; }
        case '(' : { int sc = col; advance(); t.type = T_LPAREN; t.lexeme = "("; t.col = sc; return t; }
        case ')' : { int sc = col; advance(); t.type = T_RPAREN; t.lexeme = ")"; t.col = sc; return t; }
        case '{' : { int sc = col; advance(); t.type = T_LBRACE; t.lexeme = "{"; t.col = sc; return t; }
        case '}' : { int sc = col; advance(); t.type = T_RBRACE; t.lexeme = "}"; t.col = sc; return t; }
        default: {
            std::string s;
            int sc = col;
            s.push_back(ch);
            advance();
            t.type = T_UNKNOWN;
            t.lexeme = s;
            t.col = sc;
            return t;
        }
    }
}

void Lexer::advance() {
    if (ch == '\n') { row++; col = 0; }
    else col++;
    i++;
    if (i >= src.size()) ch = '\0';
    else ch = src[i];
}

char Lexer::peek() const {
    if (i + 1 >= src.size()) return '\0';
    return src[i + 1];
}

bool Lexer::peekIsdigit() const {
    char p = peek();
    return p != '\0' && std::isdigit(static_cast<unsigned char>(p));
}

void Lexer::skipSpacesAndComments() {
    for (;;) {
        while (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') advance();
        if (ch == '/' && peek() == '/') {
            while (ch != '\0' && ch != '\n') advance();
            continue;
        }
        if (ch == '/' && peek() == '*') {
            advance();
            advance();
            while (ch != '\0') {
                if (ch == '*' && peek() == '/') {
                    advance();
                    advance();
                    break;
                }
                advance();
            }
            continue;
        }
        break;
    }
}
