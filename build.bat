@echo off
setlocal
cd /d "%~dp0"
wmake all
if errorlevel 1 exit /b %errorlevel%
exit /b 0
