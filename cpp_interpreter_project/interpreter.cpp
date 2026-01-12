#include "interpreter.h"

#include <cmath>
#include <cctype>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

string Value::toString() const {
    switch (type) {
        case INT: return to_string(vi);
        case FLOAT: { ostringstream ss; ss << vf; return ss.str(); }
        case STR: return vs;
        case BOOL: return vb ? "true" : "false";
        default: return "";
    }
}

bool Value::isTrue() const {
    switch (type) {
        case NONE: return false;
        case BOOL: return vb;
        case INT: return vi != 0;
        case FLOAT: return fabs(vf) > 1e-12;
        case STR: return !vs.empty();
    }
    return false;
}

Value Env::get(const string &name) const {
    auto it = vars.find(name);
    if (it == vars.end()) throw runtime_error("Runtime error: undefined variable '" + name + "'");
    return it->second;
}

Interpreter::Interpreter() : env() {}

void Interpreter::executeBlock(const BlockStmt* blk) {
    for (auto &s : blk->body) execStmt(s.get());
}

void Interpreter::execStmt(const Stmt* s) {
    if (auto es = dynamic_cast<const ExprStmt*>(s)) {
        evalExpr(es->expr.get());
        return;
    }
    if (auto as = dynamic_cast<const AssignStmt*>(s)) {
        Value val = evalExpr(as->value.get());
        env.set(as->name, val);
        return;
    }
    if (auto ds = dynamic_cast<const DeclStmt*>(s)) {
        Value val = defaultValue(ds->typeName);
        if (ds->init) val = evalExpr(ds->init.get());
        env.set(ds->name, val);
        return;
    }
    if (auto ps = dynamic_cast<const PrintStmt*>(s)) {
        for (auto &p : ps->parts) {
            Value v = evalExpr(p.get());
            cout << v.toString();
        }
        return;
    }
    if (auto ins = dynamic_cast<const InputStmt*>(s)) {
        for (const auto &name : ins->vars) {
            string token;
            if (!(cin >> token)) throw runtime_error("Runtime error: input failed");
            Value v = parseInputForVar(name, token);
            env.set(name, v);
        }
        return;
    }
    if (auto bs = dynamic_cast<const BlockStmt*>(s)) {
        executeBlock(bs);
        return;
    }
    if (auto ws = dynamic_cast<const WhileStmt*>(s)) {
        while (evalExpr(ws->cond.get()).isTrue()) {
            execStmt(ws->body.get());
        }
        return;
    }
    if (auto fs = dynamic_cast<const ForStmt*>(s)) {
        if (fs->init) execStmt(fs->init.get());
        while (true) {
            if (fs->cond && !evalExpr(fs->cond.get()).isTrue()) break;
            execStmt(fs->body.get());
            if (fs->step) execStmt(fs->step.get());
            if (!fs->cond && !fs->step) break;
        }
        return;
    }
    if (auto is = dynamic_cast<const IfStmt*>(s)) {
        if (is->cond && evalExpr(is->cond.get()).isTrue()) {
            execStmt(is->thenBranch.get());
            return;
        }
        if (is->elseBranch) execStmt(is->elseBranch.get());
        return;
    }
    throw runtime_error("Runtime error: unknown statement type");
}

Value Interpreter::evalExpr(const Expr* e) {
    if (auto lit = dynamic_cast<const LiteralExpr*>(e)) {
        const string &r = lit->raw;
        if (r == "true") return Value::makeBool(true);
        if (r == "false") return Value::makeBool(false);
        bool looksNumber = false;
        for (char c : r) {
            if (isdigit(static_cast<unsigned char>(c)) || c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-') {
                looksNumber = true;
                break;
            }
        }
        if (looksNumber) {
            try {
                if (r.find('.') == string::npos && r.find('e') == string::npos && r.find('E') == string::npos) {
                    long long vi = stoll(r);
                    return Value::makeInt(vi);
                }
                double vf = stod(r);
                return Value::makeFloat(vf);
            } catch(...) {
                return Value::makeStr(r);
            }
        }
        return Value::makeStr(r);
    }
    if (auto ve = dynamic_cast<const VarExpr*>(e)) {
        if (!env.has(ve->name)) throw runtime_error("Runtime error: undefined variable '" + ve->name + "'");
        return env.get(ve->name);
    }
    if (auto ue = dynamic_cast<const UnaryExpr*>(e)) {
        Value rv = evalExpr(ue->rhs.get());
        if (ue->op == "-") {
            if (rv.type == Value::INT) return Value::makeInt(-rv.vi);
            if (rv.type == Value::FLOAT) return Value::makeFloat(-rv.vf);
            throw runtime_error("Runtime error: unary '-' on non-number");
        }
        if (ue->op == "+") {
            if (rv.type == Value::INT || rv.type == Value::FLOAT) return rv;
            throw runtime_error("Runtime error: unary '+' on non-number");
        }
        if (ue->op == "!") {
            return Value::makeBool(!rv.isTrue());
        }
        throw runtime_error("Runtime error: unknown unary op " + ue->op);
    }
    if (auto be = dynamic_cast<const BinaryExpr*>(e)) {
        Value L = evalExpr(be->left.get());
        Value R = evalExpr(be->right.get());
        const string &op = be->op;

        bool numeric = (L.type == Value::INT || L.type == Value::FLOAT) && (R.type == Value::INT || R.type == Value::FLOAT);
        if (op == "+" || op == "-" || op == "*" || op == "/" || op == "%") {
            if (!numeric && !(op == "+" && L.type == Value::STR && R.type == Value::STR)) {
                throw runtime_error("Runtime error: invalid operands for " + op);
            }
            if (op == "+" && L.type == Value::STR && R.type == Value::STR) {
                return Value::makeStr(L.vs + R.vs);
            }
            double a = (L.type == Value::FLOAT) ? L.vf : static_cast<double>(L.vi);
            double b = (R.type == Value::FLOAT) ? R.vf : static_cast<double>(R.vi);
            if (op == "+") {
                if (L.type == Value::INT && R.type == Value::INT) return Value::makeInt(L.vi + R.vi);
                return Value::makeFloat(a + b);
            }
            if (op == "-") {
                if (L.type == Value::INT && R.type == Value::INT) return Value::makeInt(L.vi - R.vi);
                return Value::makeFloat(a - b);
            }
            if (op == "*") {
                if (L.type == Value::INT && R.type == Value::INT) return Value::makeInt(L.vi * R.vi);
                return Value::makeFloat(a * b);
            }
            if (op == "/") {
                if (fabs(b) < 1e-18) throw runtime_error("Runtime error: division by zero");
                return Value::makeFloat(a / b);
            }
            if (op == "%") {
                if (L.type == Value::INT && R.type == Value::INT) {
                    if (R.vi == 0) throw runtime_error("Runtime error: modulo by zero");
                    return Value::makeInt(L.vi % R.vi);
                }
                double rem = fmod(a, b);
                return Value::makeFloat(rem);
            }
        }

        if (op == "==" || op == "!=" || op == "<" || op == "<=" || op == ">" || op == ">=") {
            if (numeric) {
                double a = (L.type == Value::FLOAT) ? L.vf : static_cast<double>(L.vi);
                double b = (R.type == Value::FLOAT) ? R.vf : static_cast<double>(R.vi);
                bool res = false;
                if (op == "==") res = fabs(a - b) < 1e-12;
                else if (op == "!=") res = fabs(a - b) >= 1e-12;
                else if (op == "<") res = a < b;
                else if (op == "<=") res = a <= b;
                else if (op == ">") res = a > b;
                else if (op == ">=") res = a >= b;
                return Value::makeBool(res);
            }
            if (L.type == Value::STR && R.type == Value::STR) {
                if (op == "==") return Value::makeBool(L.vs == R.vs);
                if (op == "!=") return Value::makeBool(L.vs != R.vs);
                if (op == "<") return Value::makeBool(L.vs < R.vs);
                if (op == "<=") return Value::makeBool(L.vs <= R.vs);
                if (op == ">") return Value::makeBool(L.vs > R.vs);
                if (op == ">=") return Value::makeBool(L.vs >= R.vs);
            }
            if (op == "==") return Value::makeBool(false);
            if (op == "!=") return Value::makeBool(true);
            throw runtime_error("Runtime error: invalid operands for comparison");
        }

        if (op == "&&") {
            if (!L.isTrue()) return Value::makeBool(false);
            return Value::makeBool(R.isTrue());
        }
        if (op == "||") {
            if (L.isTrue()) return Value::makeBool(true);
            return Value::makeBool(R.isTrue());
        }

        throw runtime_error("Runtime error: unsupported binary op " + op);
    }
    throw runtime_error("Runtime error: unexpected expression node");
}

Value Interpreter::defaultValue(const string &typeName) const {
    if (typeName == "int") return Value::makeInt(0);
    if (typeName == "float") return Value::makeFloat(0.0);
    if (typeName == "string") return Value::makeStr("");
    if (typeName == "bool") return Value::makeBool(false);
    return Value::makeNone();
}

Value Interpreter::parseInputForVar(const string &name, const string &token) {
    if (env.has(name)) {
        Value cur = env.get(name);
        if (cur.type == Value::INT) {
            try { return Value::makeInt(stoll(token)); } catch(...) { return Value::makeInt(0); }
        }
        if (cur.type == Value::FLOAT) {
            try { return Value::makeFloat(stod(token)); } catch(...) { return Value::makeFloat(0.0); }
        }
        if (cur.type == Value::BOOL) {
            if (token == "true" || token == "1") return Value::makeBool(true);
            if (token == "false" || token == "0") return Value::makeBool(false);
            return Value::makeBool(false);
        }
    }
    return Value::makeStr(token);
}
