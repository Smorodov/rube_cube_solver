@echo off
setlocal
set "ROOT=%~dp0"
set "LOG=%CD%\single-solve-benchmark.log"
set "EXE=%ROOT%build\single-solve-parallel-benchmark.exe"
if not exist "%EXE%" set "EXE=%ROOT%build\Release\single-solve-parallel-benchmark.exe"
if not exist "%EXE%" (
  echo Benchmark executable not found: "%EXE%"
  echo Build first with build.cmd
  exit /b 2
)
>"%LOG%" echo ============================================================
>>"%LOG%" echo min2phaseCXX - one-cube internal OpenMP benchmark
>>"%LOG%" echo Started: %DATE% %TIME%
>>"%LOG%" echo Executable: %EXE%
>>"%LOG%" echo ============================================================
for %%T in (1 2 4 6) do (
  >>"%LOG%" echo.
  >>"%LOG%" echo ---------------- THREADS=%%T ----------------
  "%EXE%" 3 %%T >>"%LOG%" 2>&1
  if errorlevel 1 goto failed
)
>>"%LOG%" echo.
>>"%LOG%" echo BENCHMARK_RESULT=SUCCESS
goto finish
:failed
set "RESULT=%ERRORLEVEL%"
>>"%LOG%" echo BENCHMARK_RESULT=FAILED (exit %RESULT%)
:finish
>>"%LOG%" echo Finished: %DATE% %TIME%
type "%LOG%"
if not defined RESULT set "RESULT=0"
exit /b %RESULT%
