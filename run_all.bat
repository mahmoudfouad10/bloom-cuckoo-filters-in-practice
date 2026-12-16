@echo off
rem one command: data, build, test, benchmark, tables and plots
if not exist results mkdir results
python scripts/download_data.py || exit /b 1
python scripts/get_fastfilter.py || exit /b 1
python scripts/env_info.py || exit /b 1
call build.bat || exit /b 1

for %%t in (test_keys test_bloom test_cuckoo test_fast test_urls test_libs) do (
    bin\%%t.exe || exit /b 1
)

bin\tune.exe || exit /b 1
bin\benchmark_fast.exe || exit /b 1
bin\benchmark_libs.exe || exit /b 1
bin\benchmark_ribbon.exe || exit /b 1

python scripts/summary.py || exit /b 1
python scripts/stats.py || exit /b 1
python scripts/plots.py || exit /b 1
python scripts/plots_libs.py || exit /b 1
python scripts/plots_scaling.py || exit /b 1
python scripts/make_tables.py || exit /b 1
