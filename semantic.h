#ifndef SEMANTIC_H
#define SEMANTIC_H
#include "ast.h"
#include <vector>
#include <string>

struct SemError {
    std::string code;
    std::string msg;
    std::string file;
    int line, col;
};

struct FuncSig {
    std::string name;
    bool returnsVoid;
    int paramCount;
    bool defined;
    int line, col;
};

class Semantic {
public:
    std::shared_ptr<Program> prog;
    std::vector<FuncSig> funcs;
    std::vector<SemError> errors;
    void analyze(std::shared_ptr<Program> p);
private:
    std::vector<std::vector<std::string>> scopes;
    std::string curFile;
    bool curReturnsVoid = false;
    bool inLoop = false;
    void pushScope();
    void popScope();
    bool lookupVar(const std::string& name);
    bool lookupFunc(const std::string& name, FuncSig** out);
    void err(const std::string& code, const std::string& msg, int line, int col);
    void checkExpr(std::shared_ptr<Expr> e, bool& isLValue);
    void checkStmt(std::shared_ptr<Stmt> s);
    void checkFunc(std::shared_ptr<Func> f);
};
#endif