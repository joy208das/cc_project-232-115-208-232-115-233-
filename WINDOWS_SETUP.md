# Windows setup

1. Install Python 3.10+ and enable the Python launcher (`py`).
2. Open PowerShell in the extracted project folder.
3. Run `Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass` if your
   machine blocks local PowerShell scripts.
4. Run `.\scripts\setup.ps1`.
5. Run `.\scripts\test.ps1`.
6. Run `.\scripts\check.ps1`.

No Ubuntu `apt`, Bash, Makefile, or shell script is needed for this Python
development scaffold.

## Final Linux ELF requirement

The SRS acceptance target remains Linux x86-64 ELF. Plan a final verification
environment with the selected approved backend, GNU assembler, GCC linker
driver, and Linux runtime. Windows-native MinGW output is not a substitute for
Linux ELF evidence.
