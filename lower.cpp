#include "lower.h"
#include <sstream>
#include <map>
#include <algorithm>
#include <cctype>

static bool isIntLit(const std::string& s) {
    if (s.empty()) return false;
    size_t i = 0;
    if (s[0] == '-') i = 1;
    if (i >= s.size()) return false;
    for (; i < s.size(); i++) if (!isdigit((unsigned char)s[i])) return false;
    return true;
}

std::string Lower::lower(const IRProgram& ir) {
    std::ostringstream out;
    out << "target triple = \"x86_64-pc-linux-gnu\"\n\n";
    for (auto& f : ir.funcs) out << emitFunc(f) << "\n";
    return out.str();
}

std::string Lower::emitFunc(const IRFunc& f) {
    std::ostringstream body;
    std::map<std::string, std::string> valMap;
    std::vector<std::string> allocasNeeded;
    int ssaCounter = 0;
    auto S = [&](const std::string& nm) { return "%s" + std::to_string(ssaCounter++) + "_" + nm; };
    auto addAlloca = [&](const std::string& name) -> std::string {
        std::string a = "%" + name + "_slot";
        if (name == "0" || isIntLit(name)) return "";
        if (std::find(allocasNeeded.begin(), allocasNeeded.end(), a) == allocasNeeded.end())
            allocasNeeded.push_back(a);
        return a;
    };
    auto loadVar = [&](const std::string& name) -> std::string {
        std::string slot = addAlloca(name);
        std::string t = S("ld");
        body << "  " << t << " = load i32, i32* " << slot << "\n";
        return t;
    };
    auto storeVar = [&](const std::string& name, const std::string& val) {
        std::string slot = addAlloca(name);
        body << "  store i32 " << val << ", i32* " << slot << "\n";
    };
    auto getVal = [&](const std::string& s) -> std::string {
        if (s.empty()) {
            std::string t = S("zero");
            body << "  " << t << " = add i32 0, 0\n";
            return t;
        }
        if (valMap.count(s)) return valMap[s];
        if (isIntLit(s)) {
            std::string t = S("lit");
            body << "  " << t << " = add i32 " << s << ", 0\n";
            return t;
        }
        return loadVar(s);
    };
    for (size_t i = 0; i < f.insts.size(); i++) {
        auto& in = f.insts[i];
        if (in.op == "label") { body << in.label << ":\n"; continue; }
        if (in.op == "store") {
            std::string v = getVal(in.a);
            storeVar(in.dst, v);
            valMap.erase(in.dst);
            continue;
        }
        if (in.op == "mov") {
            std::string src;
            if (in.a.empty() || isIntLit(in.a)) src = getVal(in.a);
            else if (valMap.count(in.a)) src = valMap[in.a];
            else src = loadVar(in.a);
            if (in.b.empty() || in.b == "0") {
                storeVar(in.dst, src);
                valMap.erase(in.dst);
            } else {
                valMap[in.dst] = src;
            }
            continue;
        }
        if (in.op == "add" || in.op == "sub" || in.op == "mul" || in.op == "sdiv" || in.op == "srem") {
            std::string a = getVal(in.a);
            std::string b = getVal(in.b);
            std::string t = S(in.op);
            body << "  " << t << " = " << in.op << " i32 " << a << ", " << b << "\n";
            valMap[in.dst] = t;
            continue;
        }
        if (in.op == "slt" || in.op == "sle" || in.op == "sgt" || in.op == "sge" || in.op == "eq" || in.op == "ne") {
            std::string a = getVal(in.a);
            std::string b = getVal(in.b);
            std::string t = S("cmp");
            body << "  " << t << " = icmp " << in.op << " i32 " << a << ", " << b << "\n";
            valMap[in.dst] = t;
            continue;
        }
        if (in.op == "neg") {
            std::string a = getVal(in.a);
            std::string t = S("neg");
            body << "  " << t << " = sub i32 0, " << a << "\n";
            valMap[in.dst] = t;
            continue;
        }
        if (in.op == "zext") {
            std::string a;
            if (valMap.count(in.a)) a = valMap[in.a];
            else if (in.a.empty()) { a = S("z0"); body << "  " << a << " = add i32 0, 0\n"; }
            else a = loadVar(in.a);
            std::string t = S("zext");
            body << "  " << t << " = zext i1 " << a << " to i32\n";
            valMap[in.dst] = t;
            continue;
        }
        if (in.op == "br") {
            std::string cond;
            if (valMap.count(in.a)) cond = valMap[in.a];
            else cond = getVal(in.a);
            std::string target = in.b;
            std::string elseTarget = "entry";
            for (size_t j = i + 1; j < f.insts.size(); j++) {
                if (f.insts[j].op == "label") { elseTarget = f.insts[j].label; break; }
            }
            body << "  br i1 " << cond << ", label %" << target << ", label %" << elseTarget << "\n";
            continue;
        }
        if (in.op == "jmp") {
            body << "  br label %" << in.a << "\n";
            continue;
        }
        if (in.op == "call") {
            std::string args;
            size_t p = 0;
            while (p < in.b.size()) {
                size_t q = in.b.find(',', p);
                if (q == std::string::npos) q = in.b.size();
                std::string a = in.b.substr(p, q - p);
                if (!a.empty()) {
                    std::string v = getVal(a);
                    if (!args.empty()) args += ", ";
                    args += "i32 " + v;
                }
                p = q + 1;
            }
            std::string t = S("call");
            body << "  " << t << " = call i32 @" << in.label << "(" << args << ")\n";
            valMap[in.dst] = t;
            continue;
        }
        if (in.op == "ret") {
            std::string v;
            if (valMap.count(in.a)) v = valMap[in.a];
            else v = getVal(in.a);
            body << "  ret i32 " << v << "\n";
            continue;
        }
        if (in.op == "ret_void") {
            body << "  ret void\n";
            continue;
        }
    }
    std::ostringstream out;
    std::string retT = f.returnsVoid ? "void" : "i32";
    out << "define " << retT << " @" << f.name << "(";
    for (size_t i = 0; i < f.params.size(); i++) {
        if (i) out << ", ";
        out << "i32 %" << f.params[i] << "_arg";
    }
    out << ") {\n";
    out << "entry:\n";
    for (auto& p : f.params) out << "  %" << p << "_slot = alloca i32\n";
    for (auto& a : allocasNeeded) out << "  " << a << " = alloca i32\n";
    for (auto& p : f.params)
        out << "  store i32 %" << p << "_arg, i32* %" << p << "_slot\n";
    out << body.str();
    bool hasRet = false;
    for (auto& in : f.insts) if (in.op == "ret" || in.op == "ret_void") hasRet = true;
    if (!hasRet) {
        if (f.returnsVoid) out << "  ret void\n";
        else out << "  ret i32 0\n";
    }
    out << "}\n";
    return out.str();
}