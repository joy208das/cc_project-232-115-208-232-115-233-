#include "ir.h"

void IRGen::emit(const std::string& op, const std::string& dst, const std::string& a, const std::string& b) {
    IRInst inst; inst.op = op; inst.dst = dst; inst.a = a; inst.b = b;
    cur->insts.push_back(inst);
}

void IRGen::emitLabel(const std::string& l) {
    IRInst inst; inst.op = "label"; inst.label = l;
    cur->insts.push_back(inst);
}

void IRGen::generate(std::shared_ptr<Program> p) {
    prog = p;
    for (auto& f : p->funcs) {
        if (!f->hasBody) continue;
        IRFunc fn;
        fn.name = f->name;
        fn.returnsVoid = f->returnsVoid;
        for (auto& par : f->params) fn.params.push_back(par.name);
        ir.funcs.push_back(fn);
        cur = &ir.funcs.back();
        curRetLabel = cur->newLabel();
        genStmt(f->body);
        emitLabel(curRetLabel);
        if (!f->returnsVoid) emit("ret", "", "0", "");
        else emit("ret_void", "", "", "");
    }
}

std::string IRGen::genBinary(std::shared_ptr<Expr> e) {
    if (e->op == "&&") {
        std::string res = cur->newTemp();
        std::string lhs = genExpr(e->children[0]);
        std::string lhsBool = cur->newTemp();
        emit("ne", lhsBool, lhs, "0");
        std::string rhsL = cur->newLabel();
        std::string shortL = cur->newLabel();
        emit("br", "", lhsBool, rhsL);
        emit("mov", res, "0", "0");
        emit("jmp", "", shortL, "");
        emitLabel(rhsL);
        std::string rhs = genExpr(e->children[1]);
        std::string rb = cur->newTemp();
        emit("ne", rb, rhs, "0");
        emit("zext", res, rb, "");
        emitLabel(shortL);
        return res;
    }
    if (e->op == "||") {
        std::string res = cur->newTemp();
        std::string lhs = genExpr(e->children[0]);
        std::string lhsBool = cur->newTemp();
        emit("ne", lhsBool, lhs, "0");
        std::string rhsL = cur->newLabel();
        std::string doneL = cur->newLabel();
        emit("br", "", lhsBool, rhsL);
        emit("mov", res, "1", "0");
        emit("jmp", "", doneL, "");
        emitLabel(rhsL);
        std::string rhs = genExpr(e->children[1]);
        std::string rb = cur->newTemp();
        emit("ne", rb, rhs, "0");
        emit("zext", res, rb, "");
        emitLabel(doneL);
        return res;
    }
    std::string a = genExpr(e->children[0]);
    std::string b = genExpr(e->children[1]);
    std::string dst = cur->newTemp();
    std::string op;
    if (e->op == "+") op = "add";
    else if (e->op == "-") op = "sub";
    else if (e->op == "*") op = "mul";
    else if (e->op == "/") op = "sdiv";
    else if (e->op == "%") op = "srem";
    else if (e->op == "<") op = "slt";
    else if (e->op == "<=") op = "sle";
    else if (e->op == ">") op = "sgt";
    else if (e->op == ">=") op = "sge";
    else if (e->op == "==") op = "eq";
    else if (e->op == "!=") op = "ne";
    emit(op, dst, a, b);
    if (op == "slt" || op == "sle" || op == "sgt" || op == "sge" || op == "eq" || op == "ne") {
        std::string norm = cur->newTemp();
        emit("zext", norm, dst, "");
        return norm;
    }
    return dst;
}

std::string IRGen::genCall(std::shared_ptr<Expr> e) {
    std::vector<std::string> args;
    for (auto& c : e->children) args.push_back(genExpr(c));
    std::string dst = cur->newTemp();
    IRInst inst;
    inst.op = "call";
    inst.dst = dst;
    inst.label = e->name;
    for (auto& a : args) inst.b += a + ",";
    cur->insts.push_back(inst);
    return dst;
}

std::string IRGen::genExpr(std::shared_ptr<Expr> e) {
    if (!e) return "0";
    if (e->kind == "int") return std::to_string(e->intVal);
    if (e->kind == "ident") {
        std::string dst = cur->newTemp();
        emit("mov", dst, e->name, "");
        return dst;
    }
    if (e->kind == "paren") return genExpr(e->children[0]);
    if (e->kind == "call") return genCall(e);
    if (e->kind == "unary") {
        std::string a = genExpr(e->children[0]);
        std::string dst = cur->newTemp();
        if (e->op == "-") emit("neg", dst, a, "");
        else if (e->op == "!") {
            std::string tmp = cur->newTemp();
            emit("eq", tmp, a, "0");
            emit("zext", dst, tmp, "");
        } else emit("mov", dst, a, "");
        return dst;
    }
    if (e->kind == "binary") return genBinary(e);
    if (e->kind == "assign") {
        std::string r = genExpr(e->children[1]);
        std::shared_ptr<Expr> lhs = e->children[0];
        while (lhs->kind == "paren") lhs = lhs->children[0];
        if (lhs->kind == "ident") {
            std::string target = lhs->name;
            IRInst inst; inst.op = "store"; inst.dst = target; inst.a = r;
            cur->insts.push_back(inst);
        }
        return r;
    }
    return "0";
}

void IRGen::genStmt(std::shared_ptr<Stmt> s) {
    if (!s) return;
    if (s->kind == "block") {
        for (auto& st : s->stmts) genStmt(st);
        return;
    }
    if (s->kind == "decl") {
        if (s->decl && s->decl->init) {
            std::string v = genExpr(s->decl->init);
            IRInst inst; inst.op = "store"; inst.dst = s->decl->name; inst.a = v;
            cur->insts.push_back(inst);
        }
        return;
    }
    if (s->kind == "expr") { if (s->expr) genExpr(s->expr); return; }
    if (s->kind == "null") return;
    if (s->kind == "return") {
        if (!s->isVoidRet && s->expr) {
            std::string v = genExpr(s->expr);
            emit("ret", "", v, "");
        } else {
            emit("ret_void", "", "", "");
        }
        return;
    }
    if (s->kind == "break") {
        if (!loopStack.empty()) emit("jmp", "", loopStack.back().breakL, "");
        return;
    }
    if (s->kind == "continue") {
        if (!loopStack.empty()) emit("jmp", "", loopStack.back().contL, "");
        return;
    }
    if (s->kind == "if") {
        std::string cond = genExpr(s->cond);
        std::string cnz = cur->newTemp();
        emit("ne", cnz, cond, "0");
        std::string elseL = cur->newLabel();
        std::string endL = cur->newLabel();
        emit("br", "", cnz, elseL);
        genStmt(s->thenS);
        emit("jmp", "", endL, "");
        emitLabel(elseL);
        if (s->elseS) genStmt(s->elseS);
        emitLabel(endL);
        return;
    }
    if (s->kind == "while") {
        std::string condL = cur->newLabel();
        std::string endL = cur->newLabel();
        loopStack.push_back({endL, condL});
        emitLabel(condL);
        std::string cond = genExpr(s->cond);
        std::string cnz = cur->newTemp();
        emit("ne", cnz, cond, "0");
        emit("br", "", cnz, endL);
        genStmt(s->body);
        emit("jmp", "", condL, "");
        emitLabel(endL);
        loopStack.pop_back();
        return;
    }
    if (s->kind == "for") {
        std::string condL = cur->newLabel();
        std::string updL = cur->newLabel();
        std::string endL = cur->newLabel();
        if (s->initS) genStmt(s->initS);
        loopStack.push_back({endL, updL});
        emitLabel(condL);
        if (s->cond) {
            std::string cond = genExpr(s->cond);
            std::string cnz = cur->newTemp();
            emit("ne", cnz, cond, "0");
            emit("br", "", cnz, endL);
        }
        genStmt(s->body);
        emitLabel(updL);
        if (s->update) genExpr(s->update);
        emit("jmp", "", condL, "");
        emitLabel(endL);
        loopStack.pop_back();
        return;
    }
}