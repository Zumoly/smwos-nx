@echo off
rem smwos-nx: the PC build at low priority:  tools\smwos_pc_low.bat <jobs>
call "%~dp0pc_env.bat" || exit /b 1
start "" /low /b /wait cmake --build "%~dp0..\app\out\pc" -j %1 -- -k 20
exit /b %errorlevel%
