#ifndef CPP_INTERPRETER_PROJECT_INTERPRETER_H
#define CPP_INTERPRETER_PROJECT_INTERPRETER_H

#include <string>
#include <unordered_map>

#include "ast.h"

using namespace std;

struct Value {
    enum Type { NONE, INT, FLOAT, STR, BOOL } type = NONE;
    long long vi = 0;
    double vf = 0.0;
    string vs;
    bool vb = false;

    static Value makeInt(long long x) { Value v; v.type = INT; v.vi = x; return v; }
    static Value makeFloat(double x) { Value v; v.type = FLOAT; v.vf = x; return v; }
    static Value makeStr(const string &s) { Value v; v.type = STR; v.vs = s; return v; }
    static Value makeBool(bool b) { Value v; v.type = BOOL; v.vb = b; return v; }
    static Value makeNone() { return Value(); }

    string toString() const;
    bool isTrue() const;
};

struct Env {
    unordered_map<string, Value> vars;
    bool has(const string &name) const { return vars.find(name) != vars.end(); }
    Value get(const string &name) const;
    void set(const string &name, const Value &v) { vars[name] = v; }
};

class Interpreter {
public:
    Interpreter();

    void executeBlock(const BlockStmt* blk);
    void execStmt(const Stmt* s);
    Value evalExpr(const Expr* e);

private:
    Env env;

    Value defaultValue(const string &typeName) const;
    Value parseInputForVar(const string &name, const string &token);
};

#endif
