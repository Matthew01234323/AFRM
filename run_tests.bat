@echo off
cd /d "%~dp0"
if not exist build cmake -B build -G Ninja
cmake --build build || (echo Build failed. & pause & exit /b 1)

echo.
echo ===== Stage 1: Unit =====
build\afrm_unit_tests.exe || if /i not "%1"=="all" goto stopped

echo.
echo ===== Stage 2: Integration =====
build\afrm_integration_tests.exe || if /i not "%1"=="all" goto stopped
build\afrm_generate_cases.exe 9000 2026 data\generated_flights.csv
build\afrm_test_runner.exe data\test_flights.csv results
build\afrm_test_runner.exe data\generated_flights.csv results || if /i not "%1"=="all" goto stopped

echo.
echo ===== Stage 3: System =====
powershell -ExecutionPolicy Bypass -File tests\system\run_system_tests.ps1 || if /i not "%1"=="all" goto stopped

echo.
echo ===== Stage 4: Acceptance =====
build\afrm_test_runner.exe data\acceptance_flights.csv results

echo.
echo All stages run.
pause
exit /b 0

:stopped
echo.
echo Stage failed - later stages not run. Use "run_tests.bat all" to run every stage anyway.
pause
exit /b 1
