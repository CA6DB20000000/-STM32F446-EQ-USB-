@echo off
title F446 EQ Control Panel
cd /d "%~dp0"

echo.
echo  ==========================================
echo    F446 USB Sound Card - 10-Band EQ
echo  ==========================================
echo.
echo  Starting local server, app window will open...
echo  Keep this window OPEN while using the panel.
echo  Close the app window or press Ctrl+C to stop.
echo.

"%~dp0python\python.exe" "%~dp0eq_app.py"

echo.
echo  Server stopped.
pause
