# Bloom and Cuckoo Filters in Practice

## Run

Needs g++ (C++17), and Python with the packages in `requirements.txt`.

    pip install -r requirements.txt
    run_all.bat

This downloads the Tranco list, builds everything, runs the tests, runs the benchmarks and
writes every table and plot. Hardware, compiler and flags are saved in `results/env.txt`.

To tune parameters on the training instances:

    bin\tune.exe

## Data

- `data/top-1m.csv`: Tranco list (rank,domain), the copy used in the paper is in the repo. `python scripts/download_data.py <list id>` downloads another version.
- `fastfilter_cpp`: FastFilter/fastfilter_cpp, commit 7c5bf187d5096ccbcec6a16e02975d0af3328b01. `scripts/get_fastfilter.py` downloads it and applies the Windows fixes.

## Folders

- `src` filters and key generators
- `bench` benchmarks and tuning
- `tests` correctness tests
- `scripts` data download, statistics and plots
- `results` CSV output
- `plots` figures
- `paper` LaTeX source
- `archive` old benchmark versions
