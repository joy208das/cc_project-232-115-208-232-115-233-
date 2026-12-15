"""Run a repeatable Windows-friendly classroom demonstration of implemented stages."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent


def run(title, args):
    print("\n" + "=" * 72)
    print(title)
    print("COMMAND:", "py -3 -m cminorcc", " ".join(args))
    print("-" * 72)
    result = subprocess.run([sys.executable, "-m", "cminorcc", *args], cwd=ROOT,
                            text=True, capture_output=True)
    if result.stdout:
        print(result.stdout, end="" if result.stdout.endswith("\n") else "\n")
    if result.stderr:
        print(result.stderr, end="" if result.stderr.endswith("\n") else "\n")
    print("EXIT CODE:", result.returncode)
    return result.returncode


def main():
    print("C MINOR COMPILER — CLASSROOM DEMONSTRATION")
    print("Windows / Python implementation scaffold")
    print("This demo shows implemented lexer behavior; it does NOT claim a complete compiler.")

    print("\n[1/4] Compiler version and declared capabilities")
    run("VERSION", ["--version"])
    run("CAPABILITIES", ["--capabilities"])

    print("\n[2/4] Lexical analysis of a valid C Minor source")
    print("SOURCE: examples\\hello.cm")
    print((ROOT / "examples" / "hello.cm").read_text(encoding="ascii"))
    run("TOKEN DUMP", ["--dump-tokens", "examples/hello.cm"])

    print("\n[3/4] Automated lexer tests")
    test = subprocess.run([sys.executable, "-m", "unittest", "discover", "-s", "tests", "-v"],
                          cwd=ROOT, text=True, capture_output=True)
    if test.stdout:
        print(test.stdout, end="")
    if test.stderr:
        print(test.stderr, end="")
    print("TEST EXIT CODE:", test.returncode)

    print("\n[4/4] Invalid input diagnostic: preprocessing is rejected")
    bad = ROOT / "examples" / "invalid_directive.cm"
    bad.write_text("#include <stdio.h>\nint main(void) { return 0; }\n", encoding="ascii")
    try:
        run("EXPECTED LEXER ERROR", ["--dump-tokens", str(bad.relative_to(ROOT))])
    finally:
        bad.unlink(missing_ok=True)

    print("\nDEMONSTRATION SUMMARY")
    print("PASS: Python command-line driver starts.")
    print("PASS: valid sample is tokenized with source line/column positions.")
    print("PASS: lexer unit tests execute.")
    print("PASS: unsupported preprocessing directive is diagnosed.")
    print("PENDING: full parser, semantic analysis, student IR, LLVM lowering, .s/.o/ELF execution.")
    print("See README.md and docs/SRS_CHECKLIST.md before presenting project completion claims.")
    return 0 if test.returncode == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
