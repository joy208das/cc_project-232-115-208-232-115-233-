"""Parser placeholder. Implement every compulsory Appendix A production here."""
class ParseError(Exception):
    pass

class Parser:
    def __init__(self, tokens):
        self.tokens = tokens
        self.pos = 0

    def parse(self):
        raise NotImplementedError(
            "Parser coverage is pending. Implement Appendix A in docs/SRS_CHECKLIST.md."
        )
