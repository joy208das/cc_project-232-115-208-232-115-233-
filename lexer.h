#include "lexer.h"
#include <cctype>
#include <cstdlib>

Lexer::Lexer(const std::string& s, const std::string& f) : src(s), file(f) {}

char Lexer::cur() { return pos < src.size() ? src[pos] : '\0'; }
char Lexer::peek(size_t n) { return pos + n < src.size() ? src[pos + n] : '\0'; }
bool Lexer::atEnd() { return pos >= src.size(); }

void Lexer::adv() {
    if (pos < src.size()) {
        if (src[pos] == '\n') { line++; col = 1; }
        else if (src[pos] == '\r') {
            if (pos + 1 < src.size() && src[pos + 1] == '\n') {}
            else { line++; col = 1; }
        } else col++;
        pos++;
    }
}

void Lexer::addErr(std::vector<LexError>& errs, const std::string& code, const std::string& msg) {
    errs.push_back({code, msg, file, line, col});
}

static bool isIdentStart(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static bool isIdentCont(char c) { return isIdentStart(c) || (c >= '0' && c <= '9'); }
static bool isDigit(char c) { return c >= '0' && c <= '9'; }

std::vector<Token> Lexer::tokenize(std::vector<LexError>& errors) {
    std::vector<Token> toks;
    bool lineHasContent = false;
    while (!atEnd()) {
        char c = cur();
        if (c == ' ' || c == '\t' || c == '\v' || c == '\f') { adv(); continue; }
        if (c == '\n' || c == '\r') {
            adv();
            lineHasContent = false;
            continue;
        }
        if (c == '/' && peek() == '/') {
            while (!atEnd() && cur() != '\n' && cur() != '\r') adv();
            continue;
        }
        if (c == '/' && peek() == '*') {
            int startLine = line, startCol = col;
            adv(); adv();
            bool closed = false;
            while (!atEnd()) {
                if (cur() == '*' && peek() == '/') { adv(); adv(); closed = true; break; }
                adv();
            }
            if (!closed) { errors.push_back({"LEXICAL_ERROR", "unterminated block comment", file, startLine, startCol}); }
            continue;
        }
        if (c == '#' || (c == '%' && peek() == ':')) {
            if (!lineHasContent) {
                errors.push_back({"UNSUPPORTED_PREPROCESSING_DIRECTIVE", "preprocessing directives are not supported", file, line, col});
            } else {
                errors.push_back({"LEXICAL_ERROR", "unexpected '#'", file, line, col});
            }
            while (!atEnd() && cur() != '\n' && cur() != '\r') adv();
            continue;
        }
        if (c == '\\') {
            if (peek() == '\n' || (peek() == '\r' && peek(2) == '\n')) {
                errors.push_back({"UNSUPPORTED_LINE_SPLICING", "backslash-newline splicing is not supported", file, line, col});
                adv();
                if (cur() == '\r') adv();
                if (cur() == '\n') adv();
                continue;
            }
            errors.push_back({"LEXICAL_ERROR", "unexpected '\\'", file, line, col});
            adv();
            continue;
        }
        if (!((unsigned char)c < 128)) {
            errors.push_back({"LEXICAL_ERROR", "non-ASCII character", file, line, col});
            adv();
            continue;
        }
        if (isIdentStart(c)) {
            std::string s;
            int sl = line, sc = col;
            while (!atEnd() && isIdentCont(cur())) { s += cur(); adv(); }
            TokKind k = TokKind::IDENT;
            if (s == "int") k = TokKind::KW_INT;
            else if (s == "void") k = TokKind::KW_VOID;
            else if (s == "if") k = TokKind::KW_IF;
            else if (s == "else") k = TokKind::KW_ELSE;
            else if (s == "while") k = TokKind::KW_WHILE;
            else if (s == "for") k = TokKind::KW_FOR;
            else if (s == "break") k = TokKind::KW_BREAK;
            else if (s == "continue") k = TokKind::KW_CONTINUE;
            else if (s == "return") k = TokKind::KW_RETURN;
            Token t; t.kind = k; t.text = s; t.file = file; t.line = sl; t.col = sc;
            toks.push_back(t);
            lineHasContent = true;
            continue;
        }
        if (isDigit(c)) {
            std::string s;
            int sl = line, sc = col;
            while (!atEnd() && isDigit(cur())) { s += cur(); adv(); }
            if (!atEnd() && (isIdentStart(cur()) || cur() == '.')) {
                while (!atEnd() && (isIdentCont(cur()) || cur() == '.')) { s += cur(); adv(); }
                errors.push_back({"LEXICAL_ERROR", "unsupported literal '" + s + "'", file, sl, sc});
                lineHasContent = true;
                continue;
            }
            if (s.size() > 1 && s[0] == '0') {
                errors.push_back({"LEXICAL_ERROR", "leading-zero literal '" + s + "' not supported", file, sl, sc});
                lineHasContent = true;
                continue;
            }
            if (s == "0x" || (s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))) {
                errors.push_back({"LEXICAL_ERROR", "hex literal not supported", file, sl, sc});
                lineHasContent = true;
                continue;
            }
            long long v = 0;
            bool overflow = false;
            for (char ch : s) {
                int d = ch - '0';
                if (v > (2147483647LL - d) / 10) { overflow = true; break; }
                v = v * 10 + d;
            }
            if (overflow || v > 2147483647LL) {
                errors.push_back({"LEXICAL_ERROR", "integer literal out of range", file, sl, sc});
                lineHasContent = true;
                continue;
            }
            Token t; t.kind = TokKind::INT_LIT; t.text = s; t.intVal = v; t.file = file; t.line = sl; t.col = sc;
            toks.push_back(t);
            lineHasContent = true;
            continue;
        }
        if (c == '"' || c == '\'') {
            errors.push_back({"LEXICAL_ERROR", "string/char literals are not supported", file, line, col});
            adv();
            while (!atEnd() && cur() != c) { if (cur() == '\\' && !atEnd()) adv(); adv(); }
            if (!atEnd()) adv();
            lineHasContent = true;
            continue;
        }
        {
            int sl = line, sc = col;
            auto emit = [&](TokKind k, const std::string& txt) {
                Token t; t.kind = k; t.text = txt; t.file = file; t.line = sl; t.col = sc;
                toks.push_back(t); lineHasContent = true;
            };
            if (c == '+' && peek() == '+') { adv(); adv(); errors.push_back({"UNSUPPORTED_FEATURE", "++ not supported", file, sl, sc}); continue; }
            if (c == '-' && peek() == '-') { adv(); adv(); errors.push_back({"UNSUPPORTED_FEATURE", "-- not supported", file, sl, sc}); continue; }
            if (c == '+' && peek() == '=') { adv(); adv(); errors.push_back({"UNSUPPORTED_FEATURE", "+= not supported", file, sl, sc}); continue; }
            if (c == '-' && peek() == '=') { adv(); adv(); errors.push_back({"UNSUPPORTED_FEATURE", "-= not supported", file, sl, sc}); continue; }
            if (c == '*' && peek() == '=') { adv(); adv(); errors.push_back({"UNSUPPORTED_FEATURE", "*= not supported", file, sl, sc}); continue; }
            if (c == '/' && peek() == '=') { adv(); adv(); errors.push_back({"UNSUPPORTED_FEATURE", "/= not supported", file, sl, sc}); continue; }
            if (c == '%' && peek() == '=') { adv(); adv(); errors.push_back({"UNSUPPORTED_FEATURE", "%= not supported", file, sl, sc}); continue; }
            if (c == '<' && peek() == '<') { adv(); adv(); errors.push_back({"UNSUPPORTED_FEATURE", "<< not supported", file, sl, sc}); continue; }
            if (c == '>' && peek() == '>') { adv(); adv(); errors.push_back({"UNSUPPORTED_FEATURE", ">> not supported", file, sl, sc}); continue; }
            if (c == '&' && peek() == '&') { adv(); adv(); emit(TokKind::AND, "&&"); continue; }
            if (c == '|' && peek() == '|') { adv(); adv(); emit(TokKind::OR, "||"); continue; }
            if (c == '<' && peek() == '=') { adv(); adv(); emit(TokKind::LE, "<="); continue; }
            if (c == '>' && peek() == '=') { adv(); adv(); emit(TokKind::GE, ">="); continue; }
            if (c == '=' && peek() == '=') { adv(); adv(); emit(TokKind::EQ, "=="); continue; }
            if (c == '!' && peek() == '=') { adv(); adv(); emit(TokKind::NE, "!="); continue; }
            switch (c) {
                case '{': adv(); emit(TokKind::LBRACE, "{"); break;
                case '}': adv(); emit(TokKind::RBRACE, "}"); break;
                case '(': adv(); emit(TokKind::LPAREN, "("); break;
                case ')': adv(); emit(TokKind::RPAREN, ")"); break;
                case ';': adv(); emit(TokKind::SEMI, ";"); break;
                case '+': adv(); emit(TokKind::PLUS, "+"); break;
                case '-': adv(); emit(TokKind::MINUS, "-"); break;
                case '*': adv(); emit(TokKind::STAR, "*"); break;
                case '/': adv(); emit(TokKind::SLASH, "/"); break;
                case '%': adv(); emit(TokKind::PERCENT, "%"); break;
                case '<': adv(); emit(TokKind::LT, "<"); break;
                case '>': adv(); emit(TokKind::GT, ">"); break;
                case '!': adv(); emit(TokKind::NOT, "!"); break;
                case '=': adv(); emit(TokKind::ASSIGN, "="); break;
                case '?': adv(); errors.push_back({"UNSUPPORTED_FEATURE", "? operator not supported", file, sl, sc}); break;
                case '&': adv(); errors.push_back({"LEXICAL_ERROR", "unexpected '&'", file, sl, sc}); break;
                case '|': adv(); errors.push_back({"LEXICAL_ERROR", "unexpected '|'", file, sl, sc}); break;
                default:
                    errors.push_back({"LEXICAL_ERROR", std::string("unexpected character '") + c + "'", file, sl, sc});
                    adv();
                    break;
            }
        }
    }
    Token end; end.kind = TokKind::END; end.file = file; end.line = line; end.col = col;
    toks.push_back(end);
    return toks;
}