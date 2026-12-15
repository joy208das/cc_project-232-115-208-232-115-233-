#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "ir.h"
#include "lower.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>
#include <sys/wait.h>
#include <unistd.h>

static std::string readFile(const std::string& p, bool& ok) {
    std::ifstream f(p, std::ios::binary);
    if (!f) { ok = false; return ""; }
    std::ostringstream ss; ss << f.rdbuf();
    ok = true; return ss.str();
}

static bool endsWith(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

static int runCmd(const std::vector<std::string>& args) {
    pid_t pid = fork();
    if (pid == 0) {
        std::vector<char*> cargs;
        for (auto& a : args) cargs.push_back(const_cast<char*>(a.c_str()));
        cargs.push_back(nullptr);
        execvp(cargs[0], cargs.data());
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return 1;
}

static void printTokens(const std::vector<Token>& toks) {
    for (auto& t : toks) {
        const char* kind = "TOKEN";
        switch (t.kind) {
            case TokKind::END: kind = "END"; break;
            case TokKind::IDENT: kind = "IDENT"; break;
            case TokKind::INT_LIT: kind = "INT_LIT"; break;
            case TokKind::KW_INT: kind = "KW_INT"; break;
            case TokKind::KW_VOID: kind = "KW_VOID"; break;
            case TokKind::KW_IF: kind = "KW_IF"; break;
            case TokKind::KW_ELSE: kind = "KW_ELSE"; break;
            case TokKind::KW_WHILE: kind = "KW_WHILE"; break;
            case TokKind::KW_FOR: kind = "KW_FOR"; break;
            case TokKind::KW_BREAK: kind = "KW_BREAK"; break;
            case TokKind::KW_CONTINUE: kind = "KW_CONTINUE"; break;
            case TokKind::KW_RETURN: kind = "KW_RETURN"; break;
            case TokKind::LBRACE: kind = "LBRACE"; break;
            case TokKind::RBRACE: kind = "RBRACE"; break;
            case TokKind::LPAREN: kind = "LPAREN"; break;
            case TokKind::RPAREN: kind = "RPAREN"; break;
            case TokKind::SEMI: kind = "SEMI"; break;
            case TokKind::COMMA: kind = "COMMA"; break;
            case TokKind::PLUS: kind = "PLUS"; break;
            case TokKind::MINUS: kind = "MINUS"; break;
            case TokKind::STAR: kind = "STAR"; break;
            case TokKind::SLASH: kind = "SLASH"; break;
            case TokKind::PERCENT: kind = "PERCENT"; break;
            case TokKind::LT: kind = "LT"; break;
            case TokKind::LE: kind = "LE"; break;
            case TokKind::GT: kind = "GT"; break;
            case TokKind::GE: kind = "GE"; break;
            case TokKind::EQ: kind = "EQ"; break;
            case TokKind::NE: kind = "NE"; break;
            case TokKind::NOT: kind = "NOT"; break;
            case TokKind::AND: kind = "AND"; break;
            case TokKind::OR: kind = "OR"; break;
            case TokKind::ASSIGN: kind = "ASSIGN"; break;
        }
        std::cout << kind << " '" << t.text << "' at " << t.file << ":" << t.line << ":" << t.col << "\n";
    }
}

static void ind(int n) { for (int i = 0; i < n; i++) std::cout << "  "; }

static void printExpr(std::shared_ptr<Expr> e, int indent) {
    if (!e) return;
    ind(indent);
    if (e->kind == "int") std::cout << "Int(" << e->intVal << ")\n";
    else if (e->kind == "ident") std::cout << "Ident(" << e->name << ")\n";
    else if (e->kind == "call") {
        std::cout << "Call(" << e->name << ")\n";
        for (auto& c : e->children) printExpr(c, indent + 1);
    } else if (e->kind == "binary") {
        std::cout << "Binary(" << e->op << ")\n";
        for (auto& c : e->children) printExpr(c, indent + 1);
    } else if (e->kind == "unary") {
        std::cout << "Unary(" << e->op << ")\n";
        for (auto& c : e->children) printExpr(c, indent + 1);
    } else if (e->kind == "assign") {
        std::cout << "Assign\n";
        for (auto& c : e->children) printExpr(c, indent + 1);
    } else if (e->kind == "paren") {
        std::cout << "Paren\n";
        for (auto& c : e->children) printExpr(c, indent + 1);
    } else std::cout << "Expr(" << e->kind << ")\n";
}

static void printStmt(std::shared_ptr<Stmt> s, int indent) {
    if (!s) return;
    ind(indent);
    std::cout << "Stmt(" << s->kind << ")\n";
    if (s->kind == "block") for (auto& st : s->stmts) printStmt(st, indent + 1);
    else if (s->kind == "decl") {
        ind(indent + 1);
        std::cout << "Decl(" << s->decl->name << ")\n";
        if (s->decl->init) printExpr(s->decl->init, indent + 2);
    } else if (s->kind == "expr") printExpr(s->expr, indent + 1);
    else if (s->kind == "if") {
        printExpr(s->cond, indent + 1);
        printStmt(s->thenS, indent + 1);
        if (s->elseS) { ind(indent + 1); std::cout << "Else\n"; printStmt(s->elseS, indent + 2); }
    } else if (s->kind == "while") {
        printExpr(s->cond, indent + 1);
        printStmt(s->body, indent + 1);
    } else if (s->kind == "for") {
        if (s->initS) printStmt(s->initS, indent + 1);
        if (s->cond) printExpr(s->cond, indent + 1);
        if (s->update) printExpr(s->update, indent + 1);
        printStmt(s->body, indent + 1);
    } else if (s->kind == "return") {
        if (s->expr) printExpr(s->expr, indent + 1);
    }
}

static void printProgram(std::shared_ptr<Program> p) {
    for (auto& f : p->funcs) {
        std::cout << "Func(" << (f->returnsVoid ? "void" : "int") << " " << f->name << ") params:";
        for (auto& par : f->params) std::cout << " " << par.name;
        std::cout << "\n";
        if (f->hasBody) printStmt(f->body, 1);
    }
}

static void printSymbols(Semantic& sem) {
    for (auto& fs : sem.funcs) {
        std::cout << "FUNC " << fs.name << " returns=" << (fs.returnsVoid ? "void" : "int")
                  << " params=" << fs.paramCount << " defined=" << fs.defined
                  << " at " << fs.line << ":" << fs.col << "\n";
    }
}

static void printIR(const IRProgram& ir) {
    for (auto& f : ir.funcs) {
        std::cout << "FUNC " << (f.returnsVoid ? "void" : "int") << " " << f.name << "(";
        for (size_t i = 0; i < f.params.size(); i++) {
            if (i) std::cout << ", ";
            std::cout << "int " << f.params[i];
        }
        std::cout << ")\n";
        for (auto& in : f.insts) {
            if (in.op == "label") std::cout << in.label << ":\n";
            else if (in.op == "store") std::cout << "  " << in.dst << " = " << in.a << "\n";
            else if (in.op == "mov") std::cout << "  " << in.dst << " = " << in.a << "\n";
            else if (in.op == "ret") std::cout << "  ret " << in.a << "\n";
            else if (in.op == "ret_void") std::cout << "  ret\n";
            else if (in.op == "jmp") std::cout << "  jmp " << in.a << "\n";
            else if (in.op == "br") std::cout << "  br " << in.a << ", " << in.b << "\n";
            else if (in.op == "call") std::cout << "  " << in.dst << " = call " << in.label << "(" << in.b << ")\n";
            else std::cout << "  " << in.dst << " = " << in.op << " " << in.a << ", " << in.b << "\n";
        }
    }
}

static void printCapabilities() {
    std::cout << "C Minor Compiler\n";
    std::cout << "Language: C Minor (course subset)\n";
    std::cout << "Target: x86-64 Linux, System V AMD64 ABI\n";
    std::cout << "Backend: LLVM IR text -> llc\n";
    std::cout << "Preprocessing: disabled\n";
    std::cout << "Types: signed 32-bit int; void return\n";
    std::cout << "Limits: 32 KiB source, 4000 tokens, 16 block nesting, 32 functions, 6 params\n";
}

int main(int argc, char** argv) {
    std::string input, output;
    std::string backend = "llvm";
    bool checkOnly = false;
    bool dumpTokens = false, dumpAst = false, dumpSymbols = false, dumpIR = false;
    bool emitBackend = false;
    bool showHelp = false, showVersion = false, showCap = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-h" || a == "--help") showHelp = true;
        else if (a == "--version") showVersion = true;
        else if (a == "--capabilities") showCap = true;
        else if (a == "--check") checkOnly = true;
        else if (a == "--dump-tokens") dumpTokens = true;
        else if (a == "--dump-ast") dumpAst = true;
        else if (a == "--dump-symbols") dumpSymbols = true;
        else if (a == "--dump-ir") dumpIR = true;
        else if (a == "--emit-backend-ir") emitBackend = true;
        else if (a == "-o") { if (i + 1 < argc) output = argv[++i]; }
        else if (a.rfind("--backend=", 0) == 0) backend = a.substr(10);
        else if (!a.empty() && a[0] != '-') { if (input.empty()) input = a; else { std::cerr << "COMMAND_ERROR: extra input\n"; return 2; } }
        else { std::cerr << "COMMAND_ERROR: unknown option " << a << "\n"; return 2; }
    }
    if (showHelp) {
        std::cout << "Usage: cminorcc <file.cm> [-o out.s] [--check] [--dump-tokens|--dump-ast|--dump-symbols|--dump-ir|--emit-backend-ir] [--capabilities] [--version]\n";
        return 0;
    }
    if (showVersion) { std::cout << "cminorcc 1.0\n"; return 0; }
    if (showCap) { printCapabilities(); return 0; }
    if (input.empty()) { std::cerr << "COMMAND_ERROR: no input file\n"; return 2; }
    if (!endsWith(input, ".cm") && !endsWith(input, ".c")) {
        std::cerr << "COMMAND_ERROR: input must be .cm or .c\n";
        return 2;
    }
    bool ok = false;
    std::string src = readFile(input, ok);
    if (!ok) { std::cerr << "IO_ERROR: cannot read " << input << "\n"; return 1; }
    if (src.size() > 32 * 1024) { std::cerr << "LIMIT_ERROR: source exceeds 32 KiB\n"; return 1; }

    Lexer lex(src, input);
    std::vector<LexError> lexErrs;
    auto toks = lex.tokenize(lexErrs);
    if (!lexErrs.empty()) {
        for (auto& e : lexErrs) std::cerr << e.code << " " << e.file << ":" << e.line << ":" << e.col << ": " << e.msg << "\n";
        return 1;
    }
    if (dumpTokens) { printTokens(toks); return 0; }

    Parser parser(toks);
    std::vector<ParseError> parseErrs;
    auto prog = parser.parse(parseErrs);
    if (!parseErrs.empty()) {
        for (auto& e : parseErrs) std::cerr << e.code << " " << e.file << ":" << e.line << ":" << e.col << ": " << e.msg << "\n";
        return 1;
    }
    if (dumpAst) { printProgram(prog); return 0; }

    Semantic sem;
    sem.analyze(prog);
    if (!sem.errors.empty()) {
        for (auto& e : sem.errors) std::cerr << e.code << " " << e.file << ":" << e.line << ":" << e.col << ": " << e.msg << "\n";
        return 1;
    }
    if (dumpSymbols) { printSymbols(sem); return 0; }

    IRGen irgen;
    irgen.generate(prog);
    if (dumpIR) { printIR(irgen.ir); return 0; }

    if (checkOnly) return 0;

    Lower lower;
    std::string ll = lower.lower(irgen.ir);
    if (emitBackend) {
        if (!output.empty()) {
            std::ofstream f(output);
            f << ll;
        } else {
            std::cout << ll;
        }
        return 0;
    }

    std::string tmpLl = "/tmp/cminor_" + std::to_string(getpid()) + ".ll";
    std::string finalOut = output.empty() ? input.substr(0, input.size() - (endsWith(input, ".cm") ? 3 : 2)) + ".s" : output;
    {
        std::ofstream f(tmpLl);
        if (!f) { std::cerr << "IO_ERROR: cannot write temp .ll\n"; return 1; }
        f << ll;
    }
    std::string tmpS = finalOut + ".tmp." + std::to_string(getpid());
    int rc = runCmd({"llc", "-O0", "-mtriple=x86_64-pc-linux-gnu", "-filetype=asm", tmpLl, "-o", tmpS});
    if (rc != 0) {
        std::cerr << "BACKEND_ERROR: llc failed with status " << rc << "\n";
        std::remove(tmpLl.c_str());
        std::remove(tmpS.c_str());
        return 1;
    }
    std::remove(tmpLl.c_str());
    if (std::rename(tmpS.c_str(), finalOut.c_str()) != 0) {
        std::cerr << "IO_ERROR: failed to move assembly to " << finalOut << "\n";
        std::remove(tmpS.c_str());
        return 1;
    }
    return 0;
}