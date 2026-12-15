$ErrorActionPreference = "Stop"
Write-Host "Checking Python..."
py -3 --version
Write-Host "Creating virtual environment..."
if (-not (Test-Path ".venv")) { py -3 -m venv .venv }
Write-Host "Installing project in editable mode..."
& ".\.venv\Scripts\python.exe" -m pip install --upgrade pip
& ".\.venv\Scripts\python.exe" -m pip install -e .
Write-Host "Setup complete. Run .\cminorcc.bat --help"
