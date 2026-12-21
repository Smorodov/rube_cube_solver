@echo off
setlocal
set "LOG_DIR=%CD%"
set "PROJECT_DIR=%~dp0"
set "LOG_FILE=%LOG_DIR%\profile.log"
pushd "%PROJECT_DIR%"
>"%LOG_FILE%" echo ============================================================
>>"%LOG_FILE%" echo min2phaseCXX - diagnostic CPU and memory profile
>>"%LOG_FILE%" echo Started: %DATE% %TIME%
>>"%LOG_FILE%" echo Project: %PROJECT_DIR%
>>"%LOG_FILE%" echo ============================================================
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release >>"%LOG_FILE%" 2>&1
if errorlevel 1 goto failed
cmake --build build --config Release --target profile --parallel >>"%LOG_FILE%" 2>&1
if errorlevel 1 goto failed
if exist "build\profile.exe" (
  "build\profile.exe" >>"%LOG_FILE%" 2>&1
) else if exist "build\Release\profile.exe" (
  "build\Release\profile.exe" >>"%LOG_FILE%" 2>&1
) else (
  set "RESULT=2"
  goto failed
)
if errorlevel 1 goto failed
goto success
:failed
set "RESULT=%ERRORLEVEL%"
>>"%LOG_FILE%" echo PROFILE_RESULT=FAILED (exit %RESULT%)
goto finish
:success
set "RESULT=0"
>>"%LOG_FILE%" echo PROFILE_RESULT=SUCCESS
:finish
>>"%LOG_FILE%" echo Finished: %DATE% %TIME%
popd
type "%LOG_FILE%"
echo Log: %LOG_FILE%
exit /b %RESULT%
