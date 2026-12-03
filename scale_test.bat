@echo off
cd /d "%~dp0"
if not exist build cmake -B build -G Ninja
cmake --build build || (echo Build failed. & pause & exit /b 1)
for %%n in (50000 100000 150000 200000 250000 300000 350000 400000 450000 500000) do (
    build\afrm_generate_cases.exe %%n %%n data\scale_%%n.csv
    build\afrm_test_runner.exe data\scale_%%n.csv results > nul
    del data\scale_%%n.csv results\scale_%%n_results_*.csv
    echo Tested %%n flights
)
build\afrm_results_charts.exe results
build\afrm_cpu_chart.exe results
pause
