"""Student-owned lowering from student IR to textual LLVM IR."""

def emit_llvm_ir(program_ir):
    raise NotImplementedError("Implement student IR -> LLVM IR translation.")

def invoke_llc(llvm_ir_path, assembly_path, llc="llc"):
    raise NotImplementedError("Invoke llc safely with structured subprocess arguments.")
