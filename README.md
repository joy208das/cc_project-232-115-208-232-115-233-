# C Minor Compiler — Windows Development Package

This is a Windows-oriented starter project based on **C Minor Compiler SRS v1.0**.
It uses Python for the student-owned compiler implementation and Windows
PowerShell / batch files for setup, running, and testing.

> **Target requirement:** The SRS specifies Linux x86-64, System V AMD64 ABI, ELF.
> Windows is a development environment, not a replacement target. The compiler
> can emit Linux-target LLVM IR/assembly, but producing and running the required
> ELF executable requires a compatible Linux toolchain (for example WSL2 or a
> Linux machine). No Ubuntu shell scripts are used in this package.

## 1. Requirements

- Windows 10/11
- Python 3.10 or newer
- Visual Studio Code (recommended, optional)
- Git (optional)
- LLVM `llc` 23.1.3 for the approved LLVM backend path
- For final ELF assemble/link/run verification: Linux x86-64 GNU assembler/linker
  and GCC driver, typically installed inside WSL2 or on a Linux machine

The SRS permits C, C++, Java, or Python as the implementation language.
This starter selects Python.

## 2. Quick start (Windows)

Open PowerShell in this folder:

```powershell
py -3 --version
.\scripts\setup.ps1
.\scripts\check.ps1
```

Run the compiler driver:

```powershell
.\cminorcc.bat --help
.\cminorcc.bat --version
.\cminorcc.bat --capabilities
.\cminorcc.bat --dump-tokens examples\hello.cm
```

You can also run it directly:

```powershell
py -m cminorcc --help
```

## 3. Current implementation status

This package is a **starter scaffold**, not a completed accepted compiler.
The driver, token model, lexer, basic parser/AST, tests, examples and Windows
workflow are provided as a foundation. The semantic analyzer, student IR,
LLVM lowering, backend invocation, and full SRS grammar/acceptance coverage
must be completed and validated by the project team.

Commands that are not implemented yet return a clear "not implemented" error;
they do not pretend to compile source successfully.

## 4. Project stages

1. Lexer — source tokens and line/column tracking.
2. Parser / AST — parse C Minor according to Appendix A.
3. Semantic analysis — scopes, symbol tables, types, calls and returns.
4. Student IR — independent, inspectable representation.
5. LLVM IR lowering — student-owned translation from student IR to LLVM IR.
6. Backend — `llc` emits Linux x86-64 GNU-compatible `.s`.
7. Linux verification — GNU `as` / GCC driver creates `.o` and executable.
8. Tests, evidence, traceability and reports.

## 5. Important SRS constraints

- Input is one self-contained `.cm` or `.c` file; no preprocessing.
- Exactly one `int main(void)` definition.
- Only signed 32-bit `int` values and `void` return functions in baseline.
- Functions have 0–6 `int` parameters; prototypes and recursion are supported.
- No global objects, arrays, pointers, strings, external library calls, or `printf`
  in the compulsory baseline.
- Required stages are student-owned: lexer, parser/AST, semantic analysis,
  separate student IR, and IR-to-backend-IL lowering.
- LLVM `llc` or QBE is the permitted native backend family. This scaffold selects
  LLVM as the planned backend; do not claim QBE support unless implemented.
- At least 50 positive/negative tests and 100 malformed-input robustness cases
  are required by the SRS.

See `docs/SRS_CHECKLIST.md` for a practical checklist.

## 6. Useful commands

```powershell
# Tokenize a source file
.\cminorcc.bat --dump-tokens examples\hello.cm

# Parse and show AST (once parser coverage is extended)
.\cminorcc.bat --dump-ast examples\hello.cm

# Semantic validation (once semantics are implemented)
.\cminorcc.bat --check examples\hello.cm

# Run unit tests
.\scripts\test.ps1
```

## 7. Build / final target notes

The Python compiler itself does not need a C/C++ build step. Install its Python
dependencies (currently none beyond the standard library) with `setup.ps1`.

For the required final target, use a Linux x86-64 environment with the selected
LLVM backend and GNU toolchain. A Windows-native LLVM installation can be used
for some backend tasks if it supports the requested target, but Windows-native
assemblers/linkers generally produce PE/COFF rather than the required ELF.
Do not use GCC or Clang to compile original C Minor source as C.

## 8. Academic integrity

This scaffold is not a substitute for student-owned compulsory compiler logic.
Document third-party packages, copied material, generated code and AI assistance
according to your course rules, and be prepared to explain every implementation
stage.

## 9. Teacher demonstration (Windows)

After setup, double-click `teacher_demo.bat`, or run this in PowerShell:

```powershell
.\teacher_demo.bat
```

It demonstrates the working command-line driver, capability report, real token
output for `examples\hello.cm`, automated lexer tests, and rejection of a
preprocessing directive. It also prints the remaining compiler stages that are
not yet implemented. Do not present this scaffold as a completed compiler or
claim that it produces a Linux executable.
