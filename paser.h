#ifndef PARSER_H
#define PARSER_H
#include "token.h"
#include "ast.h"
#include <vector>

struct ParseError {
    std::string code;
    std::string msg;
    std::string file;
    int line, col;
};

class Parser {
public:
    Parser(const std::vector<Token>& toks);
    std::shared_ptr<Program> parse(std::vector<ParseError>& errors);
private:
    const std::vector<Token>& toks;
    size_t pos = 0;
    const Token& cur();
    const Token& peek(size_t n = 1);
    bool atEnd();
    bool check(TokKind k);
    bool accept(TokKind k);
    const Token& expect(TokKind k, std::vector<ParseError>& errs, const std::string& what);
    void err(std::vector<ParseError>& errs, const Token& t, const std::string& code, const std::string& msg);
    bool parseFunc(std::shared_ptr<Func>& f, std::vector<ParseError>& errs);
    std::shared_ptr<Stmt> parseBlock(std::vector<ParseError>& errs);
    std::shared_ptr<Stmt> parseStmt(std::vector<ParseError>& errs);
    std::shared_ptr<Decl> parseDecl(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parseExpr(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parseAssign(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parseOr(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parseAnd(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parseEq(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parseRel(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parseAdd(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parseMul(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parseUnary(std::vector<ParseError>& errs);
    std::shared_ptr<Expr> parsePrimary(std::vector<ParseError>& errs);
};
#endif