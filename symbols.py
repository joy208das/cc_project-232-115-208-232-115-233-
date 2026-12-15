"""Symbol table foundation. Extend with source locations and function signatures."""
from dataclasses import dataclass, field

@dataclass
class Symbol:
    name: str
    kind: str
    type_name: str = "int"
    line: int = 1
    column: int = 1

@dataclass
class Scope:
    parent: "Scope | None" = None
    symbols: dict[str, Symbol] = field(default_factory=dict)

    def declare(self, symbol: Symbol):
        if symbol.name in self.symbols:
            raise ValueError(f"duplicate declaration: {symbol.name}")
        self.symbols[symbol.name] = symbol

    def lookup(self, name: str):
        scope = self
        while scope is not None:
            if name in scope.symbols:
                return scope.symbols[name]
            scope = scope.parent
        return None
