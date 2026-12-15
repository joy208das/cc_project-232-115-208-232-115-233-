@echo off
setlocal
set "ROOT=%~dp0"
py -3 -m cminorcc %*
exit /b %ERRORLEVEL%
