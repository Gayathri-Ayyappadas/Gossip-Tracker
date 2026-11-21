@echo off
cd /d "%~dp0"
where python >nul 2>nul || (echo Python not found. Install it from python.org and tick "Add Python to PATH". & pause & exit /b)
python server.py
pause
