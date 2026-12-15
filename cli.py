"""Command-line entry point for the C Minor compiler scaffold."""
import argparse
import sys
from pathlib import Path
from . import __version__
from .lexer import Lexer, LexError

CAPABILITIES = """C Minor compiler scaffold
Language: C Minor SRS 1.0
Implementation: Python
Target: Linux x86-64, System V AMD64 ABI, ELF (required final target)
Planned backend: LLVM llc (not yet integrated)
Source forms: .cm, .c
Preprocessing: disabled
Status: lexer/basic parser scaffold; semantic analysis, student IR and backend pending
"""

def build_parser():
    p = argparse.ArgumentParser(prog="cminorcc", description="C Minor compiler")
    p.add_argument("source", nargs="?", help="one .cm or .c source file")
    p.add_argument("-o", dest="output", help="output path")
    p.add_argument("--check", action="store_true")
    p.add_argument("--dump-tokens", action="store_true")
    p.add_argument("--dump-ast", action="store_true")
    p.add_argument("--dump-symbols", action="store_true")
    p.add_argument("--dump-ir", action="store_true")
    p.add_argument("--emit-backend-ir", action="store_true")
    p.add_argument("--capabilities", action="store_true")
    p.add_argument("--version", action="store_true")
    p.add_argument("--backend", choices=("llvm", "qbe"), default="llvm")
    return p

def main(argv=None):
    args = build_parser().parse_args(argv)
    if args.version:
        print(f"cminorcc {__version__}")
        return 0
    if args.capabilities:
        print(CAPABILITIES)
        return 0
    if not args.source:
        print("COMMAND_ERROR: provide one .cm or .c source file", file=sys.stderr)
        return 2
    path = Path(args.source)
    if path.suffix.lower() not in (".cm", ".c"):
        print("COMMAND_ERROR: source extension must be .cm or .c", file=sys.stderr)
        return 2
    try:
        source = path.read_text(encoding="ascii")
    except (OSError, UnicodeError) as exc:
        print(f"IO_ERROR: {path}: {exc}", file=sys.stderr)
        return 1

    try:
        tokens = Lexer(source, str(path)).tokenize()
    except LexError as exc:
        print(str(exc), file=sys.stderr)
        return 1

    if args.dump_tokens:
        for token in tokens:
            print(token)
        return 0

    if args.dump_ast:
        print("NOT_IMPLEMENTED: extend parser and AST before using --dump-ast")
        return 1
    if args.dump_symbols or args.dump_ir or args.emit_backend_ir or args.check:
        print("NOT_IMPLEMENTED: semantic analysis / student IR / backend stages are not complete")
        return 1

    print("NOT_IMPLEMENTED: full compilation pipeline is not complete; see README.md", file=sys.stderr)
    return 1

if __name__ == "__main__":
    raise SystemExit(main())
