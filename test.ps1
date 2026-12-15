$ErrorActionPreference = "Stop"
py -3 -m unittest discover -s tests -v
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
