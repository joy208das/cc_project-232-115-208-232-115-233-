import unittest
from cminorcc.lexer import Lexer, LexError

class LexerTests(unittest.TestCase):
    def test_keywords_and_identifier(self):
        ts = Lexer("int main(void) { return 0; }").tokenize()
        self.assertEqual(ts[0].kind, "INT")
        self.assertEqual(ts[1].kind, "IDENT")
        self.assertEqual(ts[-1].kind, "EOF")

    def test_comments_separate_tokens(self):
        ts = Lexer("a/**/b").tokenize()
        self.assertEqual([t.value for t in ts[:-1]], ["a", "b"])

    def test_leading_zero_rejected(self):
        with self.assertRaises(LexError):
            Lexer("012").tokenize()

    def test_directive_rejected(self):
        with self.assertRaises(LexError):
            Lexer("#include <x>").tokenize()

if __name__ == "__main__":
    unittest.main()
