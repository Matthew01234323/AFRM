@echo off
cd /d "%~dp0"
if not exist build cmake -B build -G Ninja
cmake --build build || (echo Build failed. & pause & exit /b 1)
build\afrm_results_charts.exe results
build\afrm_cpu_chart.exe results
pause
