@echo off
rem smwos-nx: uam (app\thirdparty\uam) with LLVM clang and tools\uam_win_shim (no MinGW on this PC).
call "%~dp0pc_env.bat" || exit /b 1
set "ROOT=%~dp0.."
set "SHIM=%~dp0uam_win_shim"
cmake -S "%ROOT%\app\thirdparty\uam" -B "%ROOT%\out\deko3d_tools\uam-build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=C:/PROGRA~1/LLVM/bin/clang.exe -DCMAKE_CXX_COMPILER=C:/PROGRA~1/LLVM/bin/clang++.exe "-DCMAKE_C_FLAGS=-I%SHIM% -w -DNOMINMAX -D_CRT_SECURE_NO_WARNINGS" "-DCMAKE_CXX_FLAGS=-I%SHIM% -w -DNOMINMAX -D_CRT_SECURE_NO_WARNINGS" || exit /b 1
ninja -k 0 -C "%ROOT%\out\deko3d_tools\uam-build" uam_tool
