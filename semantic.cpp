#include "semantic.h"

void Semantic::err(const std::string& code, const std::string& msg, int line, int col) {
    errors.push_back({code, msg, curFile, line, col});
}

void Semantic::pushScope() { scopes.push_back({}); }
void Semantic::popScope() { if (!scopes.empty()) scopes.pop_back(); }

bool Semantic::lookupVar(const std::string& name) {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        for (auto& v : *it) if (v == name) return true;
    }
    return false;
}

bool Semantic::lookupFunc(const std::string& name, FuncSig** out) {
    for (auto& fs : funcs) if (fs.name == name) { if (out) *out = &fs; return true; }
    return false;
}

void Semantic::analyze(std::shared_ptr<Program> p) {
    prog = p;
    for (auto& f : p->funcs) {
        curFile = "input";
        FuncSig fs;
        fs.name = f->name;
        fs.returnsVoid = f->returnsVoid;
        fs.paramCount = (int)f->params.size();
        fs.defined = f->hasBody;
        fs.line = f->line; fs.col = f->col;
        bool found = false;
        for (auto& existing : funcs) {
            if (existing.name == f->name) {
                found = true;
                if (existing.returnsVoid != fs.returnsVoid || existing.paramCount != fs.paramCount) {
                    err("TYPE_ERROR", "incompatible redeclaration of function '" + f->name + "'", f->line, f->col);
                }
                if (existing.defined && fs.defined) {
                    err("NAME_ERROR", "redefinition of function '" + f->name + "'", f->line, f->col);
                }
                if (fs.defined) existing.defined = true;
                break;
            }
        }
        if (!found) funcs.push_back(fs);
    }
    for (auto& fs : funcs) {
        if (!fs.defined) err("NAME_ERROR", "function '" + fs.name + "' declared but not defined", fs.line, fs.col);
        if (fs.paramCount > 6) err("CALL_ERROR", "function '" + fs.name + "' has more than 6 parameters", fs.line, fs.col);
    }
    bool hasMain = false;
    for (auto& f : p->funcs) {
        if (f->name == "main") {
            hasMain = true;
            if (f->returnsVoid || f->params.size() != 0) {
                err("TYPE_ERROR", "main must be 'int main(void)'", f->line, f->col);
            }
        }
        checkFunc(f);
    }
    if (!hasMain) err("NAME_ERROR", "no 'int main(void)' definition found", 1, 1);
}

void Semantic::checkFunc(std::shared_ptr<Func> f) {
    if (!f->hasBody) return;
    curReturnsVoid = f->returnsVoid;
    scopes.clear();
    pushScope();
    for (auto& p : f->params) {
        for (auto& v : scopes.back()) if (v == p.name) err("NAME_ERROR", "duplicate parameter '" + p.name + "'", p.line, p.col);
        scopes.back().push_back(p.name);
    }
    if (!f->body || f->body->kind != "block") return;
    checkStmt(f->body);
    if (!f->returnsVoid) {
        auto& body = f->body->stmts;
        if (body.empty() || body.back()->kind != "return" || body.back()->isVoidRet) {
            err("RETURN_ERROR", "int function '" + f->name + "' must end with explicit return <expr>;", f->line, f->col);
        }
    }
    popScope();
}

void Semantic::checkStmt(std::shared_ptr<Stmt> s) {
    if (!s) return;
    if (s->kind == "block") {
        pushScope();
        for (auto& st : s->stmts) checkStmt(st);
        popScope();
        return;
    }
    if (s->kind == "decl") {
        if (!s->decl) return;
        std::string n = s->decl->name;
        if (!n.empty()) {
            for (auto& v : scopes.back()) {
                if (v == n) { err("NAME_ERROR", "duplicate declaration '" + n + "'", s->decl->line, s->decl->col); break; }
            }
            scopes.back().push_back(n);
        }
        if (s->decl->init) { bool lv; checkExpr(s->decl->init, lv); }
        return;
    }
    if (s->kind == "expr") { bool lv; if (s->expr) checkExpr(s->expr, lv); return; }
    if (s->kind == "null" || s->kind == "break" || s->kind == "continue") {
        if ((s->kind == "break" || s->kind == "continue") && !inLoop) {
            err("CONTROL_FLOW_ERROR", s->kind + " outside loop", s->line, s->col);
        }
        return;
    }
    if (s->kind == "return") {
        if (curReturnsVoid) {
            if (!s->isVoidRet) err("RETURN_ERROR", "void function cannot return a value", s->line, s->col);
        } else {
            if (s->isVoidRet) err("RETURN_ERROR", "int function must return a value", s->line, s->col);
            else { bool lv; checkExpr(s->expr, lv); }
        }
        return;
    }
    if (s->kind == "if") {
        bool lv; checkExpr(s->cond, lv);
        checkStmt(s->thenS);
        if (s->elseS) checkStmt(s->elseS);
        return;
    }
    if (s->kind == "while") {
        bool lv; checkExpr(s->cond, lv);
        bool oldLoop = inLoop; inLoop = true;
        checkStmt(s->body);
        inLoop = oldLoop;
        return;
    }
    if (s->kind == "for") {
        pushScope();
        if (s->initS) checkStmt(s->initS);
        if (s->cond) { bool lv; checkExpr(s->cond, lv); }
        if (s->update) { bool lv; checkExpr(s->update, lv); }
        bool oldLoop = inLoop; inLoop = true;
        checkStmt(s->body);
        inLoop = oldLoop;
        popScope();
        return;
    }
}

void Semantic::checkExpr(std::shared_ptr<Expr> e, bool& isLValue) {
    isLValue = false;
    if (!e) return;
    if (e->kind == "int") { e->inferredType = "int"; return; }
    if (e->kind == "ident") {
        if (!lookupVar(e->name)) {
            err("NAME_ERROR", "undeclared identifier '" + e->name + "'", e->line, e->col);
        }
        e->inferredType = "int";
        e->isLValue = true;
        isLValue = true;
        return;
    }
    if (e->kind == "paren") {
        bool lv; checkExpr(e->children[0], lv);
        isLValue = lv;
        e->isLValue = lv;
        e->inferredType = e->children[0]->inferredType;
        return;
    }
    if (e->kind == "call") {
        FuncSig* fs = nullptr;
        if (!lookupFunc(e->name, &fs)) {
            err("NAME_ERROR", "undeclared function '" + e->name + "'", e->line, e->col);
        } else {
            if ((int)e->children.size() != fs->paramCount) {
                err("CALL_ERROR", "function '" + e->name + "' expects " + std::to_string(fs->paramCount) + " args", e->line, e->col);
            }
            e->inferredType = fs->returnsVoid ? "void" : "int";
        }
        for (auto& c : e->children) { bool lv; checkExpr(c, lv); }
        return;
    }
    if (e->kind == "unary") {
        bool lv; checkExpr(e->children[0], lv);
        if (e->children[0]->inferredType == "void") err("TYPE_ERROR", "cannot apply unary op to void", e->line, e->col);
        e->inferredType = "int";
        return;
    }
    if (e->kind == "binary") {
        bool lv1, lv2; checkExpr(e->children[0], lv1); checkExpr(e->children[1], lv2);
        if (e->children[0]->inferredType == "void" || e->children[1]->inferredType == "void")
            err("TYPE_ERROR", "binary op on void", e->line, e->col);
        e->inferredType = "int";
        return;
    }
    if (e->kind == "assign") {
        bool lvR; checkExpr(e->children[1], lvR);
        if (e->children[1]->inferredType == "void") err("TYPE_ERROR", "assigning void", e->line, e->col);
        bool lvL; checkExpr(e->children[0], lvL);
        if (!lvL) err("TYPE_ERROR", "assignment target is not a modifiable lvalue", e->line, e->col);
        if (e->children[0]->inferredType == "void") err("TYPE_ERROR", "assignment to void", e->line, e->col);
        e->inferredType = "int";
        return;
    }
}