$ErrorActionPreference = "Stop"
Write-Host "Python:"
py -3 --version
Write-Host "`nCompiler version:"
.\cminorcc.bat --version
Write-Host "`nCapabilities:"
.\cminorcc.bat --capabilities
Write-Host "`nToken dump smoke test:"
.\cminorcc.bat --dump-tokens examples\hello.cm
if ($LASTEXITCODE -ne 0) { throw "Smoke test failed." }
