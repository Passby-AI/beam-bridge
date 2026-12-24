@echo off
rem Run the solver self-tests at its source and save the observed console output.
rem Usage: pushd bridge-core && tests\run_and_record.bat
setlocal
cd /d "%~dp0.."
if not exist "build\Release\solver_tests.exe" (
  echo solver_tests.exe not found. Build first with build_msvc.bat
  exit /b 1
)
"build\Release\solver_tests.exe" > "%~dp0last_run.log" 2>&1
set EXITCODE=%errorlevel%
type "%~dp0last_run.log"
echo TEST_EXIT=%EXITCODE%
exit /b %EXITCODE%
