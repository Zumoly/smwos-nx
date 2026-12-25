@echo off
start "" /belownormal /b /wait cmd /c "%~dp0build_switch.bat"
exit /b %errorlevel%
