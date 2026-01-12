#ifndef CPP_INTERPRETER_PROJECT_AST_H
#define CPP_INTERPRETER_PROJECT_AST_H

#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace std;

struct AST {
    virtual ~AST() = default;
    virtual void dump(int indent = 0) const = 0;
    static void printIndent(int n) { for (int i = 0; i < n; ++i) cout << "  "; }
};

struct Expr : AST {};

struct LiteralExpr : Expr {
    string raw;
    explicit LiteralExpr(string r) : raw(move(r)) {}
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "Literal(" << raw << ")\n";
    }
};

struct VarExpr : Expr {
    string name;
    explicit VarExpr(string n) : name(move(n)) {}
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "Var(" << name << ")\n";
    }
};

struct UnaryExpr : Expr {
    string op;
    unique_ptr<Expr> rhs;
    UnaryExpr(string o, unique_ptr<Expr> r) : op(move(o)), rhs(move(r)) {}
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "Unary(" << op << ")\n";
        rhs->dump(indent + 1);
    }
};

struct BinaryExpr : Expr {
    string op;
    unique_ptr<Expr> left, right;
    BinaryExpr(unique_ptr<Expr> l, string o, unique_ptr<Expr> r)
        : op(move(o)), left(move(l)), right(move(r)) {}
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "Binary(" << op << ")\n";
        left->dump(indent + 1);
        right->dump(indent + 1);
    }
};

struct Stmt : AST {};

struct ExprStmt : Stmt {
    unique_ptr<Expr> expr;
    explicit ExprStmt(unique_ptr<Expr> e) : expr(move(e)) {}
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "ExprStmt\n";
        expr->dump(indent + 1);
    }
};

struct AssignStmt : Stmt {
    string name;
    unique_ptr<Expr> value;
    AssignStmt(string n, unique_ptr<Expr> v) : name(move(n)), value(move(v)) {}
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "Assign(" << name << ")\n";
        value->dump(indent + 1);
    }
};

struct DeclStmt : Stmt {
    string typeName;
    string name;
    unique_ptr<Expr> init;
    DeclStmt(string t, string n, unique_ptr<Expr> i)
        : typeName(move(t)), name(move(n)), init(move(i)) {}
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "Decl(" << typeName << " " << name << ")\n";
        if (init) init->dump(indent + 1);
    }
};

struct PrintStmt : Stmt {
    vector<unique_ptr<Expr>> parts;
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "Cout\n";
        for (auto &p : parts) p->dump(indent + 1);
    }
};

struct InputStmt : Stmt {
    vector<string> vars;
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "Cin\n";
        for (const auto &v : vars) {
            printIndent(indent + 1); cout << v << "\n";
        }
    }
};

struct BlockStmt : Stmt {
    vector<unique_ptr<Stmt>> body;
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "Block\n";
        for (auto &s : body) s->dump(indent + 1);
    }
};

struct IfStmt : Stmt {
    unique_ptr<Expr> cond;
    unique_ptr<Stmt> thenBranch;
    unique_ptr<Stmt> elseBranch;
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "If\n";
        printIndent(indent + 1); cout << "Cond\n"; cond->dump(indent + 2);
        printIndent(indent + 1); cout << "Then\n"; thenBranch->dump(indent + 2);
        if (elseBranch) { printIndent(indent + 1); cout << "Else\n"; elseBranch->dump(indent + 2); }
    }
};

struct WhileStmt : Stmt {
    unique_ptr<Expr> cond;
    unique_ptr<Stmt> body;
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "While\n";
        printIndent(indent + 1); cout << "Cond\n"; cond->dump(indent + 2);
        printIndent(indent + 1); cout << "Body\n"; body->dump(indent + 2);
    }
};

struct ForStmt : Stmt {
    unique_ptr<Stmt> init;
    unique_ptr<Expr> cond;
    unique_ptr<Stmt> step;
    unique_ptr<Stmt> body;
    void dump(int indent = 0) const override {
        printIndent(indent); cout << "For\n";
        if (init) { printIndent(indent + 1); cout << "Init\n"; init->dump(indent + 2); }
        if (cond) { printIndent(indent + 1); cout << "Cond\n"; cond->dump(indent + 2); }
        if (step) { printIndent(indent + 1); cout << "Step\n"; step->dump(indent + 2); }
        printIndent(indent + 1); cout << "Body\n"; body->dump(indent + 2);
    }
};

#endif
