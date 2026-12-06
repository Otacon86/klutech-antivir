@echo off
setlocal
cd /d "%~dp0"
if errorlevel 1 exit /b %errorlevel%
wmake w2k
if errorlevel 1 exit /b %errorlevel%
exit /b 0
