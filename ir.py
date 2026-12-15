"""Independent student IR — must not be a renamed copy of LLVM IR or QBE IL."""

@dataclass
class Instruction:
    opcode: str
    operands: tuple = ()

@dataclass
class FunctionIR:
    name: str
    instructions: list

def lower_ast_to_student_ir(program):
    raise NotImplementedError("Design and implement the documented student IR.")
