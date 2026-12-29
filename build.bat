@echo off
rem Double-click to build OpenFruit. Needs Python 3. Pass a folder to also copy the result there.
cd /d "%~dp0"
python build.py %*
if errorlevel 1 echo BUILD FAILED
pause
