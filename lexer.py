"""Handwritten lexer foundation. Positions are 1-based as required by the SRS."""
from dataclasses import dataclass

@dataclass(frozen=True)
class Token:
    kind: str
    value: str
    file: str
    line: int
    column: int

    def __str__(self):
        return f"{self.line}:{self.column} {self.kind} {self.value!r}"

class LexError(Exception):
    pass

KEYWORDS = {"int", "void", "if", "else", "while", "for", "break",
            "continue", "return"}
SINGLE = set("(){};,")
OPERATORS = ("<=", ">=", "==", "!=", "&&", "||",
             "+", "-", "*", "/", "%", "<", ">", "!", "=")
UNSUPPORTED_MULTI = ("++", "--", "+=", "-=", "*=", "/=", "%=",
                     "<<", ">>", "&=", "|=", "^=")

class Lexer:
    def __init__(self, source: str, filename="<input>"):
        self.s = source
        self.filename = filename
        self.i = 0
        self.line = 1
        self.col = 1
        self.line_has_token = False

    def _peek(self, n=0):
        j = self.i + n
        return self.s[j] if j < len(self.s) else ""

    def _advance(self):
        ch = self._peek()
        if not ch:
            return ""
        self.i += 1
        if ch == "\n":
            self.line += 1
            self.col = 1
            self.line_has_token = False
        elif ch == "\r" and self._peek() == "\n":
            pass
        else:
            self.col += 1
        return ch

    def _error(self, code, message, line=None, col=None):
        raise LexError(f"{code}: {self.filename}:{line or self.line}:{col or self.col}: {message}")

    def tokenize(self):
        out = []
        while self._peek():
            ch = self._peek()
            if ch in " \t\v\f":
                self._advance()
                continue
            if ch == "\r" and self._peek(1) == "\n":
                self._advance(); self._advance()
                continue
            if ch == "\n":
                self._advance()
                continue
            if ch == "\\" and self._peek(1) in ("\n", "\r"):
                self._error("UNSUPPORTED_LINE_SPLICING", "backslash-newline splicing is not supported")
            if ch == "/" and self._peek(1) == "/":
                while self._peek() and self._peek() not in "\r\n":
                    self._advance()
                continue
            if ch == "/" and self._peek(1) == "*":
                start_line, start_col = self.line, self.col
                self._advance(); self._advance()
                while self._peek() and not (self._peek() == "*" and self._peek(1) == "/"):
                    self._advance()
                if not self._peek():
                    self._error("LEXICAL_ERROR", "unterminated block comment", start_line, start_col)
                self._advance(); self._advance()
                continue

            line, col = self.line, self.col
            if ch in "#":
                self._error("UNSUPPORTED_PREPROCESSING_DIRECTIVE",
                            "preprocessing directives are not supported", line, col)
            if ch == "%" and self._peek(1) == ":":
                self._error("UNSUPPORTED_PREPROCESSING_DIRECTIVE",
                            "preprocessing directives are not supported", line, col)
            if ord(ch) > 127:
                self._error("LEXICAL_ERROR", "non-ASCII source character", line, col)

            if ch.isascii() and (ch.isalpha() or ch == "_"):
                value = ""
                while self._peek().isascii() and (self._peek().isalnum() or self._peek() == "_"):
                    value += self._advance()
                kind = value.upper() if value in KEYWORDS else "IDENT"
                out.append(Token(kind, value, self.filename, line, col))
                self.line_has_token = True
                continue

            if ch.isdigit():
                value = ""
                while self._peek().isascii() and self._peek().isdigit():
                    value += self._advance()
                if (len(value) > 1 and value.startswith("0")) or int(value) > 2147483647:
                    self._error("UNSUPPORTED_FEATURE", f"invalid decimal integer literal {value}", line, col)
                if self._peek() and (self._peek().isalpha() or self._peek() == "."):
                    self._error("UNSUPPORTED_FEATURE", f"unsupported integer literal form near {value}", line, col)
                out.append(Token("INT_LITERAL", value, self.filename, line, col))
                self.line_has_token = True
                continue

            if ch in "\"'":
                self._error("UNSUPPORTED_FEATURE", "string and character literals are not in the baseline", line, col)

            two = ch + self._peek(1)
            if two in UNSUPPORTED_MULTI:
                self._error("UNSUPPORTED_FEATURE", f"unsupported operator {two}", line, col)
            if two in OPERATORS:
                self._advance(); self._advance()
                out.append(Token(two, two, self.filename, line, col))
                self.line_has_token = True
                continue
            if ch in OPERATORS or ch in SINGLE:
                self._advance()
                out.append(Token(ch, ch, self.filename, line, col))
                self.line_has_token = True
                continue
            self._error("LEXICAL_ERROR", f"unknown character {ch!r}", line, col)

        out.append(Token("EOF", "", self.filename, self.line, self.col))
        return out
