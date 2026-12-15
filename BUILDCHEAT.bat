@echo off
where cmake >nul 2>nul || (echo [!] Install CMake and VS2022 C++ workload. & pause & exit /b)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || (pause & exit /b)
cmake --build build --config Release || (pause & exit /b)
copy /y DivResOverlay.ini build\Release\ >nul 2>nul
echo.
echo Built: build\Release\DivResOverlay.exe
pause
