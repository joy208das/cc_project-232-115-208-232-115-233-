param(
    [ValidateSet("hello", "factorial", "loops")]
    [string]$Name = "hello"
)
$ErrorActionPreference = "Stop"
.\cminorcc.bat --dump-tokens "examples\$Name.cm"
