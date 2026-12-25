@echo off
rem smwos-nx: builds the given targets of app\out\pc:  tools\smwos_pc_target.bat <jobs> <targets...>
call "%~dp0pc_env.bat" || exit /b 1
cmake --build "%~dp0..\app\out\pc" -j %*
