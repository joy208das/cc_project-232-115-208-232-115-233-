# Developer notes

## Selected implementation choices

- Implementation language: Python (permitted by SRS Section 2).
- Scanner: handwritten (permitted; token policy and actions are student-authored).
- Parser: parser module reserved for handwritten implementation.
- Planned backend: LLVM `llc`; QBE is not claimed as implemented.
- Windows workflow: PowerShell and `.bat`.
- Required emitted target: Linux x86-64 GNU-compatible assembly / ELF executable.

## Safety and correctness requirements for backend integration

Use `subprocess.run([...], shell=False, check=False)` with a list of arguments.
Do not interpolate source paths into shell command strings. Write backend output
to a temporary path and replace the final `.s` only after successful completion.
Preserve an existing destination assembly file if backend generation fails.
