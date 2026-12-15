#include "parser.h"

Parser::Parser(const std::vector<Token>& t) : toks(t) {}

const Token& Parser::cur() { return toks[pos]; }
const Token& Parser::peek(size_t n) { return toks[pos + n < toks.size() ? pos + n : toks.size() - 1]; }
bool Parser::atEnd() { return cur().kind == TokKind::END; }
bool Parser::check(TokKind k) { return cur().kind == k; }
bool Parser::accept(TokKind k) { if (check(k)) { pos++; return true; } return false; }

const Token& Parser::expect(TokKind k, std::vector<ParseError>& errs, const std::string& what) {
    if (check(k)) { const Token& t = toks[pos]; pos++; return t; }
    err(errs, cur(), "SYNTAX_ERROR", "expected " + what);
    static Token dummy;
    return dummy;
}

void Parser::err(std::vector<ParseError>& errs, const Token& t, const std::string& code, const std::string& msg) {
    errs.push_back({code, msg, t.file, t.line, t.col});
}

std::shared_ptr<Program> Parser::parse(std::vector<ParseError>& errs) {
    auto prog = std::make_shared<Program>();
    while (!atEnd()) {
        std::shared_ptr<Func> f;
        if (parseFunc(f, errs)) prog->funcs.push_back(f);
        else { while (!atEnd() && !check(TokKind::RBRACE)) pos++; if (atEnd()) break; }
    }
    return prog;
}

bool Parser::parseFunc(std::shared_ptr<Func>& f, std::vector<ParseError>& errs) {
    if (!check(TokKind::KW_INT) && !check(TokKind::KW_VOID)) {
        err(errs, cur(), "SYNTAX_ERROR", "expected function declaration");
        return false;
    }
    auto fn = std::make_shared<Func>();
    fn->line = cur().line; fn->col = cur().col;
    if (accept(TokKind::KW_VOID)) fn->returnsVoid = true;
    else accept(TokKind::KW_INT);
    if (!check(TokKind::IDENT)) { err(errs, cur(), "SYNTAX_ERROR", "expected function name"); return false; }
    fn->name = cur().text; pos++;
    if (!accept(TokKind::LPAREN)) { err(errs, cur(), "SYNTAX_ERROR", "expected '('"); return false; }
    if (accept(TokKind::KW_VOID)) {
        expect(TokKind::RPAREN, errs, "')'");
    } else if (!check(TokKind::RPAREN)) {
        while (true) {
            if (!check(TokKind::KW_INT)) { err(errs, cur(), "SYNTAX_ERROR", "expected parameter type"); break; }
            pos++;
            if (!check(TokKind::IDENT)) { err(errs, cur(), "SYNTAX_ERROR", "expected parameter name"); break; }
            Param p; p.name = cur().text; p.line = cur().line; p.col = cur().col; pos++;
            fn->params.push_back(p);
            if (accept(TokKind::COMMA)) continue;
            break;
        }
        expect(TokKind::RPAREN, errs, "')'");
    } else {
        pos++;
    }
    if (accept(TokKind::SEMI)) { fn->hasBody = false; f = fn; return true; }
    if (!check(TokKind::LBRACE)) { err(errs, cur(), "SYNTAX_ERROR", "expected '{'"); return false; }
    fn->body = parseBlock(errs);
    fn->hasBody = true;
    f = fn;
    return true;
}

std::shared_ptr<Stmt> Parser::parseBlock(std::vector<ParseError>& errs) {
    auto s = std::make_shared<Stmt>();
    s->kind = "block";
    s->line = cur().line; s->col = cur().col;
    expect(TokKind::LBRACE, errs, "'{'");
    while (!atEnd() && !check(TokKind::RBRACE)) {
        if (check(TokKind::KW_INT) || check(TokKind::KW_VOID)) {
            auto d = parseDecl(errs);
            auto ds = std::make_shared<Stmt>();
            ds->kind = "decl"; ds->decl = d;
            s->stmts.push_back(ds);
        } else {
            auto st = parseStmt(errs);
            if (st) s->stmts.push_back(st);
            else if (atEnd() || check(TokKind::RBRACE)) break;
            else pos++;
        }
    }
    expect(TokKind::RBRACE, errs, "'}'");
    return s;
}

std::shared_ptr<Decl> Parser::parseDecl(std::vector<ParseError>& errs) {
    auto d = std::make_shared<Decl>();
    d->line = cur().line; d->col = cur().col;
    if (accept(TokKind::KW_VOID)) {
        err(errs, cur(), "TYPE_ERROR", "cannot declare void variable");
    } else {
        expect(TokKind::KW_INT, errs, "'int'");
    }
    if (check(TokKind::IDENT)) { d->name = cur().text; pos++; }
    else err(errs, cur(), "SYNTAX_ERROR", "expected variable name");
    if (accept(TokKind::ASSIGN)) {
        d->init = parseExpr(errs);
    }
    expect(TokKind::SEMI, errs, "';'");
    return d;
}

std::shared_ptr<Stmt> Parser::parseStmt(std::vector<ParseError>& errs) {
    auto s = std::make_shared<Stmt>();
    s->line = cur().line; s->col = cur().col;
    if (check(TokKind::LBRACE)) return parseBlock(errs);
    if (accept(TokKind::SEMI)) { s->kind = "null"; return s; }
    if (accept(TokKind::KW_IF)) {
        s->kind = "if";
        expect(TokKind::LPAREN, errs, "'('");
        s->cond = parseExpr(errs);
        expect(TokKind::RPAREN, errs, "')'");
        s->thenS = parseStmt(errs);
        if (accept(TokKind::KW_ELSE)) s->elseS = parseStmt(errs);
        return s;
    }
    if (accept(TokKind::KW_WHILE)) {
        s->kind = "while";
        expect(TokKind::LPAREN, errs, "'('");
        s->cond = parseExpr(errs);
        expect(TokKind::RPAREN, errs, "')'");
        s->body = parseStmt(errs);
        return s;
    }
    if (accept(TokKind::KW_FOR)) {
        s->kind = "for";
        expect(TokKind::LPAREN, errs, "'('");
        if (check(TokKind::SEMI)) { pos++; }
        else if (check(TokKind::KW_INT)) {
            auto d = parseDecl(errs);
            auto ds = std::make_shared<Stmt>();
            ds->kind = "decl"; ds->decl = d;
            s->initS = ds;
        } else {
            auto es = std::make_shared<Stmt>();
            es->kind = "expr"; es->expr = parseExpr(errs); es->hasExpr = true;
            expect(TokKind::SEMI, errs, "';'");
            s->initS = es;
        }
        if (!check(TokKind::SEMI)) s->cond = parseExpr(errs);
        expect(TokKind::SEMI, errs, "';'");
        if (!check(TokKind::RPAREN)) s->update = parseExpr(errs);
        expect(TokKind::RPAREN, errs, "')'");
        s->body = parseStmt(errs);
        return s;
    }
    if (accept(TokKind::KW_BREAK)) { s->kind = "break"; expect(TokKind::SEMI, errs, "';'"); return s; }
    if (accept(TokKind::KW_CONTINUE)) { s->kind = "continue"; expect(TokKind::SEMI, errs, "';'"); return s; }
    if (accept(TokKind::KW_RETURN)) {
        s->kind = "return";
        if (accept(TokKind::SEMI)) { s->isVoidRet = true; }
        else { s->expr = parseExpr(errs); expect(TokKind::SEMI, errs, "';'"); }
        return s;
    }
    s->kind = "expr";
    s->expr = parseExpr(errs);
    s->hasExpr = true;
    expect(TokKind::SEMI, errs, "';'");
    return s;
}

std::shared_ptr<Expr> Parser::parseExpr(std::vector<ParseError>& errs) { return parseAssign(errs); }

std::shared_ptr<Expr> Parser::parseAssign(std::vector<ParseError>& errs) {
    auto left = parseOr(errs);
    if (check(TokKind::ASSIGN)) {
        Token op = cur(); pos++;
        auto right = parseAssign(errs);
        auto e = std::make_shared<Expr>();
        e->kind = "assign"; e->op = "="; e->children = {left, right};
        e->line = op.line; e->col = op.col;
        return e;
    }
    return left;
}

std::shared_ptr<Expr> Parser::parseOr(std::vector<ParseError>& errs) {
    auto l = parseAnd(errs);
    while (check(TokKind::OR)) {
        Token op = cur(); pos++;
        auto r = parseAnd(errs);
        auto e = std::make_shared<Expr>();
        e->kind = "binary"; e->op = "||"; e->children = {l, r};
        e->line = op.line; e->col = op.col;
        l = e;
    }
    return l;
}

std::shared_ptr<Expr> Parser::parseAnd(std::vector<ParseError>& errs) {
    auto l = parseEq(errs);
    while (check(TokKind::AND)) {
        Token op = cur(); pos++;
        auto r = parseEq(errs);
        auto e = std::make_shared<Expr>();
        e->kind = "binary"; e->op = "&&"; e->children = {l, r};
        e->line = op.line; e->col = op.col;
        l = e;
    }
    return l;
}

std::shared_ptr<Expr> Parser::parseEq(std::vector<ParseError>& errs) {
    auto l = parseRel(errs);
    while (check(TokKind::EQ) || check(TokKind::NE)) {
        Token op = cur(); pos++;
        auto r = parseRel(errs);
        auto e = std::make_shared<Expr>();
        e->kind = "binary"; e->op = op.text; e->children = {l, r};
        e->line = op.line; e->col = op.col;
        l = e;
    }
    return l;
}

std::shared_ptr<Expr> Parser::parseRel(std::vector<ParseError>& errs) {
    auto l = parseAdd(errs);
    while (check(TokKind::LT) || check(TokKind::LE) || check(TokKind::GT) || check(TokKind::GE)) {
        Token op = cur(); pos++;
        auto r = parseAdd(errs);
        auto e = std::make_shared<Expr>();
        e->kind = "binary"; e->op = op.text; e->children = {l, r};
        e->line = op.line; e->col = op.col;
        l = e;
    }
    return l;
}

std::shared_ptr<Expr> Parser::parseAdd(std::vector<ParseError>& errs) {
    auto l = parseMul(errs);
    while (check(TokKind::PLUS) || check(TokKind::MINUS)) {
        Token op = cur(); pos++;
        auto r = parseMul(errs);
        auto e = std::make_shared<Expr>();
        e->kind = "binary"; e->op = op.text; e->children = {l, r};
        e->line = op.line; e->col = op.col;
        l = e;
    }
    return l;
}

std::shared_ptr<Expr> Parser::parseMul(std::vector<ParseError>& errs) {
    auto l = parseUnary(errs);
    while (check(TokKind::STAR) || check(TokKind::SLASH) || check(TokKind::PERCENT)) {
        Token op = cur(); pos++;
        auto r = parseUnary(errs);
        auto e = std::make_shared<Expr>();
        e->kind = "binary"; e->op = op.text; e->children = {l, r};
        e->line = op.line; e->col = op.col;
        l = e;
    }
    return l;
}

std::shared_ptr<Expr> Parser::parseUnary(std::vector<ParseError>& errs) {
    if (check(TokKind::PLUS) || check(TokKind::MINUS) || check(TokKind::NOT)) {
        Token op = cur(); pos++;
        auto e = std::make_shared<Expr>();
        e->kind = "unary"; e->op = op.text; e->children = {parseUnary(errs)};
        e->line = op.line; e->col = op.col;
        return e;
    }
    return parsePrimary(errs);
}

std::shared_ptr<Expr> Parser::parsePrimary(std::vector<ParseError>& errs) {
    if (check(TokKind::INT_LIT)) {
        Token t = cur(); pos++;
        auto e = std::make_shared<Expr>();
        e->kind = "int"; e->intVal = t.intVal; e->line = t.line; e->col = t.col;
        return e;
    }
    if (check(TokKind::LPAREN)) {
        Token t = cur(); pos++;
        auto inner = parseExpr(errs);
        expect(TokKind::RPAREN, errs, "')'");
        auto e = std::make_shared<Expr>();
        e->kind = "paren"; e->children = {inner}; e->line = t.line; e->col = t.col;
        return e;
    }
    if (check(TokKind::IDENT)) {
        Token t = cur(); pos++;
        if (accept(TokKind::LPAREN)) {
            auto e = std::make_shared<Expr>();
            e->kind = "call"; e->name = t.text; e->line = t.line; e->col = t.col;
            if (!check(TokKind::RPAREN)) {
                while (true) {
                    e->children.push_back(parseExpr(errs));
                    if (accept(TokKind::COMMA)) continue;
                    break;
                }
            }
            expect(TokKind::RPAREN, errs, "')'");
            return e;
        }
        auto e = std::make_shared<Expr>();
        e->kind = "ident"; e->name = t.text; e->line = t.line; e->col = t.col;
        return e;
    }
    err(errs, cur(), "SYNTAX_ERROR", "unexpected token in expression");
    auto e = std::make_shared<Expr>();
    e->kind = "int"; e->intVal = 0; e->line = cur().line; e->col = cur().col;
    if (!atEnd()) pos++;
    return e;
}