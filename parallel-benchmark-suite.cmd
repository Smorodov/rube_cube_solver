@echo off
setlocal EnableExtensions EnableDelayedExpansion
rem Полный воспроизводимый прогон сравнения последовательных и OpenMP-запросов.
rem Запуск: parallel-benchmark-suite.cmd [число_задач] [повторы]

set "LOG_DIR=%CD%"
set "PROJECT_DIR=%~dp0"
set "TASKS=%~1"
set "REPEATS=%~2"
if not defined TASKS set "TASKS=2048"
if not defined REPEATS set "REPEATS=3"

set /a TASKS_NUM=TASKS 2>nul
set /a REPEATS_NUM=REPEATS 2>nul
if !TASKS_NUM! LSS 1 goto usage
if !REPEATS_NUM! LSS 1 goto usage

set "LOG_FILE=%LOG_DIR%\parallel-benchmark-suite.log"
set "RESULT=0"
set "EXE="

pushd "%PROJECT_DIR%"
>"%LOG_FILE%" echo ============================================================
>>"%LOG_FILE%" echo min2phaseCXX - OpenMP parallel throughput test suite
>>"%LOG_FILE%" echo Started: %DATE% %TIME%
>>"%LOG_FILE%" echo Project: %PROJECT_DIR%
>>"%LOG_FILE%" echo Log directory: %LOG_DIR%
>>"%LOG_FILE%" echo Tasks per run: !TASKS_NUM!
>>"%LOG_FILE%" echo Repetitions per thread count: !REPEATS_NUM!
>>"%LOG_FILE%" echo Processor environment string: %PROCESSOR_IDENTIFIER%
>>"%LOG_FILE%" echo Logical processors reported by Windows: %NUMBER_OF_PROCESSORS%
>>"%LOG_FILE%" echo CPU model from Windows:
 powershell -NoProfile -Command "(Get-CimInstance Win32_Processor ^| Select-Object -First 1 -ExpandProperty Name)" >>"%LOG_FILE%" 2>&1
>>"%LOG_FILE%" echo Thread counts: 1, 2, 4, 6, 8, 12
>>"%LOG_FILE%" echo ============================================================

set "OMP_DYNAMIC=FALSE"

 echo [1/2] Configure and build benchmark...
>>"%LOG_FILE%" echo.
>>"%LOG_FILE%" echo [BUILD] %DATE% %TIME%
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release >>"%LOG_FILE%" 2>&1
if errorlevel 1 (set "RESULT=1"&goto failed)
cmake --build build --config Release --target parallel-benchmark --parallel >>"%LOG_FILE%" 2>&1
if errorlevel 1 (set "RESULT=1"&goto failed)

if exist "build\parallel-benchmark.exe" set "EXE=%PROJECT_DIR%build\parallel-benchmark.exe"
if not defined EXE if exist "build\Release\parallel-benchmark.exe" set "EXE=%PROJECT_DIR%build\Release\parallel-benchmark.exe"
if not defined EXE (
  >>"%LOG_FILE%" echo ERROR: parallel-benchmark.exe was not found.
  set "RESULT=2"
  goto failed
)
>>"%LOG_FILE%" echo Benchmark executable: !EXE!

 echo [2/2] Run benchmark matrix...
call :run_thread_count 1
if errorlevel 1 set "RESULT=1"
call :run_thread_count 2
if errorlevel 1 set "RESULT=1"
call :run_thread_count 4
if errorlevel 1 set "RESULT=1"
call :run_thread_count 6
if errorlevel 1 set "RESULT=1"
call :run_thread_count 8
if errorlevel 1 set "RESULT=1"
call :run_thread_count 12
if errorlevel 1 set "RESULT=1"

if not "%RESULT%"=="0" goto failed
>>"%LOG_FILE%" echo.
>>"%LOG_FILE%" echo PARALLEL_BENCHMARK_SUITE_RESULT=SUCCESS
goto finish

:run_thread_count
set "THREADS=%~1"
>>"%LOG_FILE%" echo.
>>"%LOG_FILE%" echo ------------------------------------------------------------
>>"%LOG_FILE%" echo THREAD_COUNT=!THREADS!
>>"%LOG_FILE%" echo ------------------------------------------------------------
for /L %%R in (1,1,!REPEATS_NUM!) do (
  >>"%LOG_FILE%" echo.
  >>"%LOG_FILE%" echo [RUN] threads=!THREADS! repetition=%%R/!REPEATS_NUM! started=!DATE! !TIME!
  "!EXE!" !TASKS_NUM! !THREADS! >>"%LOG_FILE%" 2>&1
  if errorlevel 1 (
    >>"%LOG_FILE%" echo RUN_RESULT=FAILED threads=!THREADS! repetition=%%R
    exit /b 1
  ) else (
    >>"%LOG_FILE%" echo RUN_RESULT=SUCCESS threads=!THREADS! repetition=%%R
  )
)
exit /b 0

:failed
>>"%LOG_FILE%" echo PARALLEL_BENCHMARK_SUITE_RESULT=FAILED (code !RESULT!)

:finish
>>"%LOG_FILE%" echo Finished: %DATE% %TIME%
popd
type "%LOG_FILE%"
echo.
echo Log: %LOG_FILE%
exit /b %RESULT%

:usage
echo Usage: parallel-benchmark-suite.cmd [task_count^>=1] [repetitions^>=1]
echo Example: parallel-benchmark-suite.cmd 2048 3
exit /b 2
