@echo off
setlocal
set "LOG_DIR=%CD%"
set "PROJECT_DIR=%~dp0"
set "LOG_FILE=%LOG_DIR%\test.log"

pushd "%PROJECT_DIR%"
>"%LOG_FILE%" echo ============================================================
>>"%LOG_FILE%" echo min2phaseCXX - Release tests
>>"%LOG_FILE%" echo Started: %DATE% %TIME%
>>"%LOG_FILE%" echo Project: %PROJECT_DIR%
>>"%LOG_FILE%" echo Build directory: %PROJECT_DIR%build
>>"%LOG_FILE%" echo ============================================================

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release >>"%LOG_FILE%" 2>&1
if errorlevel 1 goto failed
cmake --build build --config Release --target tests --parallel >>"%LOG_FILE%" 2>&1
if errorlevel 1 goto failed

if exist "build\tests.exe" (
  "build\tests.exe" >>"%LOG_FILE%" 2>&1
) else if exist "build\Release\tests.exe" (
  "build\Release\tests.exe" >>"%LOG_FILE%" 2>&1
) else (
  >>"%LOG_FILE%" echo ERROR: tests.exe was not found.
  set "RESULT=2"
  goto failed_result
)
if errorlevel 1 goto failed

goto success

:failed
set "RESULT=%ERRORLEVEL%"
:failed_result
>>"%LOG_FILE%" echo TEST_RESULT=FAILED (exit %RESULT%)
goto finish

:success
set "RESULT=0"
>>"%LOG_FILE%" echo TEST_RESULT=SUCCESS

:finish
>>"%LOG_FILE%" echo Finished: %DATE% %TIME%
popd
type "%LOG_FILE%"
echo Log: %LOG_FILE%
exit /b %RESULT%
