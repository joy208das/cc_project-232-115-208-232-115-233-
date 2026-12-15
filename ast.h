#ifndef AST_H
#define AST_H
#include <string>
#include <vector>
#include <memory>

struct Expr {
    std::string kind;
    std::string op;
    long long intVal = 0;
    std::string name;
    std::vector<std::shared_ptr<Expr>> children;
    std::string inferredType = "int";
    bool isLValue = false;
    int line = 0, col = 0;
};

struct Decl {
    std::string name;
    std::shared_ptr<Expr> init;
    int line = 0, col = 0;
};

struct Stmt {
    std::string kind;
    std::shared_ptr<Expr> expr;
    std::shared_ptr<Stmt> thenS;
    std::shared_ptr<Stmt> elseS;
    std::shared_ptr<Stmt> body;
    std::shared_ptr<Stmt> initS;
    std::shared_ptr<Expr> cond;
    std::shared_ptr<Expr> update;
    std::vector<std::shared_ptr<Stmt>> stmts;
    std::shared_ptr<Decl> decl;
    bool hasExpr = false;
    bool isVoidRet = false;
    int line = 0, col = 0;
};

struct Param {
    std::string name;
    int line = 0, col = 0;
};

struct Func {
    std::string name;
    bool returnsVoid = false;
    std::vector<Param> params;
    bool hasBody = false;
    std::shared_ptr<Stmt> body;
    int line = 0, col = 0;
};

struct Program {
    std::vector<std::shared_ptr<Func>> funcs;
};

#endif