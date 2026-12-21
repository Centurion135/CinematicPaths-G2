@echo off
rem Needs Visual Studio 2022 ("Desktop development with C++", includes CMake)
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32 -DCMAKE_BUILD_TYPE=Release || goto :end
cmake --build build --config Release || goto :end
echo.
echo DONE: build\CinematicPaths.vdf - copy it to "Gothic II\Data"
:end
pause
