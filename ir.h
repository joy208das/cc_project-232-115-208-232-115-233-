#ifndef IR_H
#define IR_H
#include "ast.h"
#include <string>
#include <vector>

struct IRInst {
    std::string op;
    std::string dst;
    std::string a, b;
    std::string label;
    long long imm = 0;
};

struct IRFunc {
    std::string name;
    bool returnsVoid;
    std::vector<std::string> params;
    std::vector<IRInst> insts;
    int nextTemp = 0;
    int nextLabel = 0;
    std::string newTemp() { return "%t" + std::to_string(nextTemp++); }
    std::string newLabel() { return "L" + std::to_string(nextLabel++); }
};

struct IRProgram {
    std::vector<IRFunc> funcs;
};

class IRGen {
public:
    std::shared_ptr<Program> prog;
    IRProgram ir;
    void generate(std::shared_ptr<Program> p);
private:
    IRFunc* cur = nullptr;
    std::string curRetLabel;
    struct LoopCtx { std::string breakL; std::string contL; };
    std::vector<LoopCtx> loopStack;
    std::string genExpr(std::shared_ptr<Expr> e);
    void genStmt(std::shared_ptr<Stmt> s);
    void emit(const std::string& op, const std::string& dst, const std::string& a, const std::string& b);
    void emitLabel(const std::string& l);
    std::string genBinary(std::shared_ptr<Expr> e);
    std::string genCall(std::shared_ptr<Expr> e);
};
#endif