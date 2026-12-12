@echo off
rem Compila SimC Forever (Mago) con MSVC + ninja. Build incrementale: pochi secondi.
set "ROOT=%~dp0.."
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
set "CM=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "NJ=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja"
set "PATH=%NJ%;%PATH%"
"%CM%" -S "%ROOT%" -B "%ROOT%\build-win" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=OFF > "%ROOT%\build-win-configure.log" 2>&1
if errorlevel 1 ( echo CONFIGURE_FALLITO >> "%ROOT%\build-win-configure.log" & exit /b 1 )
"%CM%" --build "%ROOT%\build-win" --target simc > "%ROOT%\build-win.log" 2>&1
echo FINE_BUILD_%errorlevel% >> "%ROOT%\build-win.log"
