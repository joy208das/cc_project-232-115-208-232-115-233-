# SRS v1.0 implementation and acceptance checklist

Use this as a work tracker. A checkbox is not evidence of completion; attach test
IDs, observed results and evidence as required by CM-VER-001.

## Compulsory stages

- [ ] Lexer: all keywords, identifiers, decimal literal restrictions, comments,
      operators, CRLF/LF locations, directives and line-splicing diagnostics.
- [ ] Parser: every Appendix A production, precedence and associativity.
- [ ] AST: source spans and deterministic `--dump-ast`.
- [ ] Semantics: file-level function signatures, prototype compatibility,
      parameter/block/for scopes, shadowing, declaration-before-use, type/lvalue,
      call count, break/continue and return restrictions.
- [ ] Symbol dump: deterministic `--dump-symbols`.
- [ ] Student IR: distinct documented representation; constants, identities,
      operations, branches, labels, calls, returns and function boundaries.
- [ ] IR dump: deterministic `--dump-ir`.
- [ ] LLVM lowering: student-written IR-to-LLVM-IR conversion.
- [ ] Backend: `llc -O0 -mtriple=x86_64-pc-linux-gnu -filetype=asm`.
- [ ] GNU assembler/linker: `.s` -> `.o` -> executable on Linux x86-64.
- [ ] CLI: all flags, exit codes, diagnostics, output preservation and capabilities.
- [ ] Tests: at least 50 distinct positive/negative cases.
- [ ] Robustness: at least 100 malformed/mutated cases, 5-second timeout each.
- [ ] Evidence: tokens, AST, symbols, student IR, LLVM IR, `.s`, `.o`, executable.
- [ ] Documentation, dependency versions, traceability ledger and walkthrough.

## Language profile reminders

- Exactly one `int main(void)` definition.
- One self-contained `.cm` or `.c` input file; no preprocessing.
- Signed 32-bit `int`; `void` only as return type / empty parameter marker.
- 0–6 `int` parameters; direct calls; prototypes and recursion.
- Local scalar declarations only; nested shadowing allowed.
- Operators: `+ - * / % < <= > >= == != ! && || =`, unary `+ - !`.
- Statements: blocks, `if/else`, `while`, `for`, `break`, `continue`, `return`,
  expression and null statements.
- Every `int` function's final top-level block item must be `return <expr>;`.
- No globals, arrays, pointers, strings, chars, floating types, variadics,
  external library calls, preprocessor or comma operator in baseline.

## Required output trace

Source -> tokens -> AST -> symbols/diagnostics -> student IR -> backend IL ->
assembly -> object -> executable.

Include at least one loop and one recursive or ordinary function call.
