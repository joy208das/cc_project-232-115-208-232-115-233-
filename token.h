#ifndef TOKEN_H
#define TOKEN_H
#include <string>
#include <vector>

enum class TokKind {
    END, IDENT, INT_LIT,
    KW_INT, KW_VOID, KW_IF, KW_ELSE, KW_WHILE, KW_FOR, KW_BREAK, KW_CONTINUE, KW_RETURN,
    LBRACE, RBRACE, LPAREN, RPAREN, SEMI, COMMA,
    PLUS, MINUS, STAR, SLASH, PERCENT,
    LT, LE, GT, GE, EQ, NE, NOT,
    AND, OR, ASSIGN
};

struct Token {
    TokKind kind;
    std::string text;
    long long intVal = 0;
    std::string file;
    int line = 1;
    int col = 1;
};

#endif