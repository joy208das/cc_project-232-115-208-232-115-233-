"""Small inspectable AST node definitions; expand to cover Appendix A."""
from dataclasses import dataclass, field
from typing import Any

@dataclass
class Node:
    line: int = 1
    column: int = 1

@dataclass
class Program(Node):
    declarations: list[Any] = field(default_factory=list)

@dataclass
class Function(Node):
    return_type: str = "int"
    name: str = ""
    parameters: list[Any] = field(default_factory=list)
    body: Any = None
    is_prototype: bool = False

@dataclass
class Block(Node):
    items: list[Any] = field(default_factory=list)

@dataclass
class Integer(Node):
    value: int = 0

@dataclass
class Identifier(Node):
    name: str = ""
