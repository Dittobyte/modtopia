@echo off
rem build.cmd [-j N] [Debug|Release]: configures (first time) and builds Modtopia into build\<config> with clang and the Visual Studio C
rem library, at low priority, then runs the tests. Gentle by default: 2 jobs.
setlocal
set "ROOT=%~dp0.."
set "JOBS=2"
set "CONFIG=Release"
:args
if "%~1"=="" goto run
if "%~1"=="-j" goto jobs
set "CONFIG=%~1"
shift
goto args
:jobs
set "JOBS=%~2"
shift
shift
goto args
:run
set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if exist "%VCVARS%" call "%VCVARS%" >nul 2>nul
set "PATH=C:\Program Files\LLVM\bin;%PATH%"
set "B=%ROOT%\build\%CONFIG%"
if exist "%B%\build.ninja" goto build
cmake -S "%ROOT%" -B "%B%" -G Ninja -DCMAKE_BUILD_TYPE=%CONFIG% -DCMAKE_C_COMPILER=clang
if errorlevel 1 exit /b 1
:build
start "" /b /low /wait cmake --build "%B%" -j %JOBS%
if errorlevel 1 exit /b 1
ctest --test-dir "%B%" --output-on-failure
exit /b %ERRORLEVEL%
