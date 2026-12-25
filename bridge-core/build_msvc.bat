@echo off
rem BridgeCore MSVC build + test helper (course machine).
rem Override Eigen path via environment variable BRIDGE_EIGEN_INCLUDE.
setlocal
if "%BRIDGE_EIGEN_INCLUDE%"=="" (
  echo BRIDGE_EIGEN_INCLUDE is not set.
  echo Set it to the Eigen 3.4 directory containing Eigen\Core, then rerun this script.
  exit /b 1
)
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 (echo VCVARS_FAILED & exit /b 1)
where cmake >nul 2>&1
if errorlevel 1 (echo CMAKE_NOT_FOUND & exit /b 1)
cd /d "%~dp0"
rem PATH may contain a Ninja with a non-MSVC default; -G "Visual Studio" selects the MSVC generator explicitly.
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DBRIDGE_EIGEN_INCLUDE="%BRIDGE_EIGEN_INCLUDE%"
if errorlevel 1 exit /b 1
cmake --build build --config Release
if errorlevel 1 exit /b 1
"build\Release\solver_tests.exe"
exit /b %errorlevel%
