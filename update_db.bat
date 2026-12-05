@echo off
setlocal
set "RESULT=1"
cd /d "%~dp0"

if exist "D:\clamav\sigtool.exe" (
    set "CLAMAV_HOME=D:\clamav"
    set "PATH=D:\clamav;%PATH%"
) else if exist "D:\clamav\bin\sigtool.exe" (
    set "CLAMAV_HOME=D:\clamav\bin"
    set "PATH=D:\clamav\bin;%PATH%"
)

if not exist "virendb" mkdir "virendb"
if errorlevel 1 goto failed

if not exist "CLAMAV" mkdir "CLAMAV"
if errorlevel 1 goto failed
if not exist "CLAMAV\*.cvd" (
    echo Keine .cvd-Datei in CLAMAV\ gefunden.
    echo Kopieren Sie main.cvd und/oder daily.cvd oder eine andere .cvd-Datei in diesen Ordner.
    goto failed
)

<<<<<<< HEAD
=======
echo Erzeuge kompakte VIRENDB und erweiterte KAVextended-Datenbank...

>>>>>>> 7137a16 (Add KAVextended workflow and update project files)
python -c "import sys; sys.exit(0 if sys.version_info >= (3, 8) else 1)" >nul 2>nul
if not errorlevel 1 goto use_python

py -3 -c "import sys; sys.exit(0 if sys.version_info >= (3, 8) else 1)" >nul 2>nul
if not errorlevel 1 goto use_py

echo Python 3.8 or newer was not found. Install Python or the py launcher.
goto failed

:use_python
python "tools\update_db.py"
set "RESULT=%ERRORLEVEL%"
goto finish

:use_py
py -3 "tools\update_db.py"
set "RESULT=%ERRORLEVEL%"
goto finish

:failed
set "RESULT=1"

:finish
if "%RESULT%"=="0" (
<<<<<<< HEAD
    echo Database update completed successfully.
=======
    echo VIRENDB and KAVextended database update completed successfully.
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)
) else (
    echo Database update failed. See the message above.
)
echo.
pause
exit /b %RESULT%