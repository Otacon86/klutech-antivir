@echo off
setlocal
set "RESULT=1"
set "KAVEXT_STATUS=NOT CREATED"
set "KAVDOS_STATUS=NOT CREATED"
set "KAVWMINI_STATUS=NOT CREATED"
set "KAVDOS_BYTES=0"
set "KAVWMINI_BYTES=0"
cd /d "%~dp0"
if errorlevel 1 goto failed

if exist "D:\clamav\sigtool.exe" (
    set "CLAMAV_HOME=D:\clamav"
    set "PATH=D:\clamav;%PATH%"
) else if exist "D:\clamav\bin\sigtool.exe" (
    set "CLAMAV_HOME=D:\clamav\bin"
    set "PATH=D:\clamav\bin;%PATH%"
)

if not exist "CLAMAV" mkdir "CLAMAV"
if errorlevel 1 goto failed
if not exist "CLAMAV\*.cvd" (
    echo Keine .cvd-Datei in CLAMAV\ gefunden.
    echo Kopieren Sie main.cvd und/oder daily.cvd in diesen Ordner.
    goto failed
)

echo Erzeuge Datenbanken direkt in VIRENDB\...
python -c "import sys; sys.exit(0 if sys.version_info >= (3, 8) else 1)" >nul 2>nul
if not errorlevel 1 goto use_python

py -3 -c "import sys; sys.exit(0 if sys.version_info >= (3, 8) else 1)" >nul 2>nul
if not errorlevel 1 goto use_py

echo Python 3.8 oder neuer wurde nicht gefunden.
goto failed

:use_python
python "tools\update_db.py"
if errorlevel 1 goto generator_failed
goto verify_generated

:use_py
py -3 "tools\update_db.py"
if errorlevel 1 goto generator_failed

:verify_generated
if not exist "VIRENDB\KAVEXT.HDB" if not exist "VIRENDB\KAVEXT.NDB" goto missing_kavext
set "KAVEXT_STATUS=CREATED/UPDATED"
if not exist "VIRENDB\KAVDOS.DAT" goto missing_kavdos
for %%A in ("VIRENDB\KAVDOS.DAT") do set "KAVDOS_BYTES=%%~zA"
if %KAVDOS_BYTES% GTR 262144 goto oversized_kavdos
set "KAVDOS_STATUS=CREATED/UPDATED"
if not exist "VIRENDB\KAVWMINI.DAT" goto missing_kavwmini
for %%A in ("VIRENDB\KAVWMINI.DAT") do set "KAVWMINI_BYTES=%%~zA"
if %KAVWMINI_BYTES% GTR 1228800 goto oversized_kavwmini
set "KAVWMINI_STATUS=CREATED/UPDATED"

set "RESULT=0"
if exist "KAVDOSDB\." rd /s /q "KAVDOSDB"
if exist "KAVEXT\." rd /s /q "KAVEXT"
if exist "KAVWMINI\." rd /s /q "KAVWMINI"
goto finish

:generator_failed
set "KAVEXT_STATUS=NOT CONFIRMED (GENERATOR FAILED)"
set "KAVDOS_STATUS=NOT CONFIRMED (GENERATOR FAILED)"
set "KAVWMINI_STATUS=NOT CONFIRMED (GENERATOR FAILED)"
goto failed

:missing_kavext
echo VIRENDB\KAVEXT.HDB oder VIRENDB\KAVEXT.NDB wurde nicht erzeugt.
goto failed

:missing_kavdos
echo VIRENDB\KAVDOS.DAT wurde nicht erzeugt.
goto failed

:oversized_kavdos
echo VIRENDB\KAVDOS.DAT ist %KAVDOS_BYTES% Bytes gross; Maximum: 262144 Bytes.
goto failed

:missing_kavwmini
echo VIRENDB\KAVWMINI.DAT wurde nicht erzeugt.
goto failed

:oversized_kavwmini
echo VIRENDB\KAVWMINI.DAT ist %KAVWMINI_BYTES% Bytes gross; Maximum: 1228800 Bytes.
goto failed

:failed
set "RESULT=1"

:finish
echo.
echo Datenbank-Status:
echo   VIRENDB\KAVEXT.*:   %KAVEXT_STATUS%
echo   VIRENDB\KAVDOS.*:   %KAVDOS_STATUS%
echo   VIRENDB\KAVWMINI.*: %KAVWMINI_STATUS%
if "%KAVDOS_STATUS%"=="CREATED/UPDATED" echo   KAVDOS-Groesse: %KAVDOS_BYTES% / 262144 Bytes
if "%KAVWMINI_STATUS%"=="CREATED/UPDATED" echo   KAVWMINI-Groesse: %KAVWMINI_BYTES% / 1228800 Bytes
if exist "KAVDOSDB\." echo Hinweis: KAVDOSDB\ blieb erhalten.
if exist "KAVEXT\." echo Hinweis: KAVEXT\ blieb erhalten.
if exist "KAVWMINI\." echo Hinweis: KAVWMINI\ blieb erhalten.
if "%RESULT%"=="0" (
    echo Alle drei Datenbanktypen liegen im gemeinsamen Ordner VIRENDB\.
) else (
    echo Datenbank-Aktualisierung fehlgeschlagen.
)
echo.
pause
exit /b %RESULT%
