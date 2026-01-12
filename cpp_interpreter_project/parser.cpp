#include "parser.h"

#include <stdexcept>
#include <string>

using namespace std;

Parser::Parser(const vector<Token> &toks) : tokens(toks), pos(0) {}

unique_ptr<BlockStmt> Parser::parseProgram() {
    auto root = make_unique<BlockStmt>();
    while (!isAtEnd()) {
        auto s = parseStatement();
        if (s) root->body.push_back(move(s));
        else break;
    }
    return root;
}

const Token& Parser::peek() const { return tokens[pos]; }
const Token& Parser::previous() const { return tokens[pos - 1]; }
bool Parser::isAtEnd() const { return peek().type == T_EOF; }
bool Parser::check(TokenType tt) const { return peek().type == tt; }

bool Parser::match(TokenType tt) {
    if (check(tt)) { advance(); return true; }
    return false;
}

const Token& Parser::advance() {
    if (!isAtEnd()) ++pos;
    return previous();
}

const Token& Parser::consume(TokenType tt, const string &msg) {
    if (check(tt)) return advance();
    throw runtime_error(msg + " at row " + to_string(peek().row) + " col " + to_string(peek().col));
}

TokenType Parser::lookaheadType(size_t n) const {
    size_t p = pos + n;
    if (p >= tokens.size()) return T_EOF;
    return tokens[p].type;
}

unique_ptr<Stmt> Parser::parseStatement() {
    if (match(T_KW_INT) || match(T_KW_FLOAT) || match(T_KW_STRING) || match(T_KW_BOOL)) {
        TokenType tt = previous().type;
        return parseDeclStmt(tt);
    }
    if (match(T_KW_IF)) return parseIf();
    if (match(T_KW_WHILE)) return parseWhile();
    if (match(T_KW_FOR)) return parseFor();
    if (match(T_KW_COUT)) return parseCout();
    if (match(T_KW_CIN)) return parseCin();
    if (match(T_LBRACE)) return parseBlock();
    if (check(T_ID) && lookaheadType(1) == T_EQ) return parseAssignStmt(true);

    auto expr = parseExpression();
    consume(T_SEMI, "Expected ';' after expression");
    return make_unique<ExprStmt>(move(expr));
}

unique_ptr<Stmt> Parser::parseBlock() {
    auto blk = make_unique<BlockStmt>();
    while (!check(T_RBRACE) && !isAtEnd()) {
        auto s = parseStatement();
        if (s) blk->body.push_back(move(s));
        else break;
    }
    consume(T_RBRACE, "Expected '}' at end of block");
    return blk;
}

unique_ptr<Stmt> Parser::parseDeclStmt(TokenType tt) {
    string typeName = tokenTypeToTypeName(tt);
    const Token &idtok = consume(T_ID, "Expected identifier in declaration");
    string name = idtok.lexeme;
    unique_ptr<Expr> init;
    if (match(T_EQ)) init = parseExpression();
    consume(T_SEMI, "Expected ';' after declaration");
    return make_unique<DeclStmt>(typeName, name, move(init));
}

unique_ptr<Stmt> Parser::parseAssignStmt(bool withSemi) {
    const Token &idtok = consume(T_ID, "Expected identifier in assignment");
    string name = idtok.lexeme;
    consume(T_EQ, "Expected '=' in assignment");
    auto val = parseExpression();
    if (withSemi) consume(T_SEMI, "Expected ';' after assignment");
    return make_unique<AssignStmt>(name, move(val));
}

unique_ptr<Stmt> Parser::parseCout() {
    auto ps = make_unique<PrintStmt>();
    if (!match(T_SHIFT_L)) throw runtime_error("Expected '<<' after cout");
    do {
        ps->parts.push_back(parseExpression());
    } while (match(T_SHIFT_L));
    consume(T_SEMI, "Expected ';' after cout");
    return ps;
}

unique_ptr<Stmt> Parser::parseCin() {
    auto is = make_unique<InputStmt>();
    if (!match(T_SHIFT_R)) throw runtime_error("Expected '>>' after cin");
    do {
        const Token &idtok = consume(T_ID, "Expected identifier after '>>'");
        is->vars.push_back(idtok.lexeme);
    } while (match(T_SHIFT_R));
    consume(T_SEMI, "Expected ';' after cin");
    return is;
}

unique_ptr<Stmt> Parser::parseIf() {
    consume(T_LPAREN, "Expected '(' after if");
    auto cond = parseExpression();
    consume(T_RPAREN, "Expected ')' after if condition");
    auto thenBranch = parseStatement();
    unique_ptr<Stmt> elseBranch;
    if (match(T_KW_ELSE)) elseBranch = parseStatement();
    auto st = make_unique<IfStmt>();
    st->cond = move(cond);
    st->thenBranch = move(thenBranch);
    st->elseBranch = move(elseBranch);
    return st;
}

unique_ptr<Stmt> Parser::parseWhile() {
    consume(T_LPAREN, "Expected '(' after while");
    auto cond = parseExpression();
    consume(T_RPAREN, "Expected ')' after while condition");
    auto body = parseStatement();
    auto ws = make_unique<WhileStmt>();
    ws->cond = move(cond);
    ws->body = move(body);
    return ws;
}

unique_ptr<Stmt> Parser::parseFor() {
    consume(T_LPAREN, "Expected '(' after for");
    unique_ptr<Stmt> init;
    if (!check(T_SEMI)) {
        if (check(T_KW_INT) || check(T_KW_FLOAT) || check(T_KW_STRING) || check(T_KW_BOOL)) {
            TokenType tt = advance().type;
            init = parseDeclNoSemi(tt);
        } else if (check(T_ID) && lookaheadType(1) == T_EQ) {
            init = parseAssignStmt(false);
        } else {
            auto expr = parseExpression();
            init = make_unique<ExprStmt>(move(expr));
        }
    }
    consume(T_SEMI, "Expected ';' after for-init");
    unique_ptr<Expr> cond;
    if (!check(T_SEMI)) cond = parseExpression();
    consume(T_SEMI, "Expected ';' after for-cond");
    unique_ptr<Stmt> step;
    if (!check(T_RPAREN)) {
        if (check(T_ID) && lookaheadType(1) == T_EQ) {
            step = parseAssignStmt(false);
        } else {
            auto expr = parseExpression();
            step = make_unique<ExprStmt>(move(expr));
        }
    }
    consume(T_RPAREN, "Expected ')' after for-step");
    auto body = parseStatement();
    auto fs = make_unique<ForStmt>();
    fs->init = move(init);
    fs->cond = move(cond);
    fs->step = move(step);
    fs->body = move(body);
    return fs;
}

unique_ptr<Stmt> Parser::parseDeclNoSemi(TokenType tt) {
    string typeName = tokenTypeToTypeName(tt);
    const Token &idtok = consume(T_ID, "Expected identifier in declaration");
    string name = idtok.lexeme;
    unique_ptr<Expr> init;
    if (match(T_EQ)) init = parseExpression();
    return make_unique<DeclStmt>(typeName, name, move(init));
}

unique_ptr<Expr> Parser::parseExpression() { return parseOr(); }

unique_ptr<Expr> Parser::parseOr() {
    auto left = parseAnd();
    while (match(T_OR_OR)) {
        string op = "||";
        auto right = parseAnd();
        left = make_unique<BinaryExpr>(move(left), op, move(right));
    }
    return left;
}

unique_ptr<Expr> Parser::parseAnd() {
    auto left = parseEquality();
    while (match(T_AND_AND)) {
        string op = "&&";
        auto right = parseEquality();
        left = make_unique<BinaryExpr>(move(left), op, move(right));
    }
    return left;
}

unique_ptr<Expr> Parser::parseEquality() {
    auto left = parseComparison();
    while (true) {
        if (match(T_EQEQ)) { auto right = parseComparison(); left = make_unique<BinaryExpr>(move(left), "==", move(right)); }
        else if (match(T_NEQ)) { auto right = parseComparison(); left = make_unique<BinaryExpr>(move(left), "!=", move(right)); }
        else break;
    }
    return left;
}

unique_ptr<Expr> Parser::parseComparison() {
    auto left = parseAddSub();
    while (true) {
        if (match(T_LT)) { auto right = parseAddSub(); left = make_unique<BinaryExpr>(move(left), "<", move(right)); }
        else if (match(T_LTE)) { auto right = parseAddSub(); left = make_unique<BinaryExpr>(move(left), "<=", move(right)); }
        else if (match(T_GT)) { auto right = parseAddSub(); left = make_unique<BinaryExpr>(move(left), ">", move(right)); }
        else if (match(T_GTE)) { auto right = parseAddSub(); left = make_unique<BinaryExpr>(move(left), ">=", move(right)); }
        else break;
    }
    return left;
}

unique_ptr<Expr> Parser::parseAddSub() {
    auto left = parseMulDiv();
    while (true) {
        if (match(T_PLUS)) { auto right = parseMulDiv(); left = make_unique<BinaryExpr>(move(left), "+", move(right)); }
        else if (match(T_MINUS)) { auto right = parseMulDiv(); left = make_unique<BinaryExpr>(move(left), "-", move(right)); }
        else break;
    }
    return left;
}

unique_ptr<Expr> Parser::parseMulDiv() {
    auto left = parseUnary();
    while (true) {
        if (match(T_STAR)) { auto right = parseUnary(); left = make_unique<BinaryExpr>(move(left), "*", move(right)); }
        else if (match(T_SLASH)) { auto right = parseUnary(); left = make_unique<BinaryExpr>(move(left), "/", move(right)); }
        else if (match(T_MOD)) { auto right = parseUnary(); left = make_unique<BinaryExpr>(move(left), "%", move(right)); }
        else break;
    }
    return left;
}

unique_ptr<Expr> Parser::parseUnary() {
    if (match(T_MINUS)) {
        auto r = parseUnary();
        return make_unique<UnaryExpr>("-", move(r));
    }
    if (match(T_PLUS)) {
        auto r = parseUnary();
        return make_unique<UnaryExpr>("+", move(r));
    }
    if (match(T_NOT)) {
        auto r = parseUnary();
        return make_unique<UnaryExpr>("!", move(r));
    }
    return parsePrimary();
}

unique_ptr<Expr> Parser::parsePrimary() {
    if (match(T_INT) || match(T_FLOAT) || match(T_STR)) {
        const Token &t = previous();
        return make_unique<LiteralExpr>(t.lexeme);
    }
    if (match(T_KW_TRUE)) return make_unique<LiteralExpr>("true");
    if (match(T_KW_FALSE)) return make_unique<LiteralExpr>("false");
    if (match(T_ID)) {
        const Token &id = previous();
        return make_unique<VarExpr>(id.lexeme);
    }
    if (match(T_LPAREN)) {
        auto e = parseExpression();
        consume(T_RPAREN, "Expected ')'");
        return e;
    }
    throw runtime_error("Unexpected token in expression at row " + to_string(peek().row) + " col " + to_string(peek().col));
}

string Parser::tokenTypeToTypeName(TokenType tt) const {
    if (tt == T_KW_INT) return "int";
    if (tt == T_KW_FLOAT) return "float";
    if (tt == T_KW_STRING) return "string";
    if (tt == T_KW_BOOL) return "bool";
    return "auto";
}
