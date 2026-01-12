#ifndef CPP_INTERPRETER_PROJECT_PARSER_H
#define CPP_INTERPRETER_PROJECT_PARSER_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "ast.h"
#include "token.h"

using namespace std;

class Parser {
public:
    explicit Parser(const vector<Token> &toks);
    unique_ptr<BlockStmt> parseProgram();

private:
    const vector<Token> &tokens;
    size_t pos = 0;

    const Token& peek() const;
    const Token& previous() const;
    bool isAtEnd() const;
    bool check(TokenType tt) const;
    bool match(TokenType tt);
    const Token& advance();
    const Token& consume(TokenType tt, const string &msg);
    TokenType lookaheadType(size_t n) const;

    unique_ptr<Stmt> parseStatement();
    unique_ptr<Stmt> parseBlock();
    unique_ptr<Stmt> parseDeclStmt(TokenType tt);
    unique_ptr<Stmt> parseAssignStmt(bool withSemi);
    unique_ptr<Stmt> parseCout();
    unique_ptr<Stmt> parseCin();
    unique_ptr<Stmt> parseIf();
    unique_ptr<Stmt> parseWhile();
    unique_ptr<Stmt> parseFor();
    unique_ptr<Stmt> parseDeclNoSemi(TokenType tt);

    unique_ptr<Expr> parseExpression();
    unique_ptr<Expr> parseOr();
    unique_ptr<Expr> parseAnd();
    unique_ptr<Expr> parseEquality();
    unique_ptr<Expr> parseComparison();
    unique_ptr<Expr> parseAddSub();
    unique_ptr<Expr> parseMulDiv();
    unique_ptr<Expr> parseUnary();
    unique_ptr<Expr> parsePrimary();

    string tokenTypeToTypeName(TokenType tt) const;
};

#endif
