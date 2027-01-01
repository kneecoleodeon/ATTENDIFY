# Attendify

Attendify is a C99 console application for recording student attendance and finding the longest streak of missed sessions. Built for ITE 14, it compares search, sorting, hashing, and two approaches to streak analysis using reproducible benchmarks.

[Download the Windows ZIP](https://github.com/kneecoleodeon/ATTENDIFY/releases/latest/download/Attendify-Final.zip) · [Technical report](docs/ITE14_Report.pdf) · [Defense slides](docs/Attendify-Defense.pptx) · [Project review](docs/Project-Review.md)

## Quick start

On 64-bit Windows, extract the entire ZIP and open **Start Attendify.bat**. The package includes the executable and a sample roster of 100 sessions for 10 students.

From a source checkout, run `.\build.bat` with MinGW-w64 GCC or open [Attendify.cbp](Attendify.cbp) in Code::Blocks. On Linux or macOS with GCC and Make installed, run `make` and then `./attendance_tracker`. Start the app from the project folder so it can find [the sample roster](data/attendance.txt).

## Live demo

1. Open the app, choose **5** and enter `261-00006`. The timeline is `APPPAPPPAA`. Both methods return a streak of **2 sessions**, at zero-based indices **8–9** (January 22–23).
2. Choose **8** and answer **n** to keep the sample roster intact.
3. Run `.\attendify.exe --demo` in PowerShell. Step 9 updates and deletes the MATH session while retaining the ITE14 absence on the same date. Step 10 shows both solvers returning the same streak before and after heap sort.

The demo uses temporary data for the same-date scenarios. In normal use, a session is identified by student ID, course code, and date. A **P** (present) or **L** (late) mark interrupts a streak. Tied streaks return the earliest start. Same-date sessions are ordered by case-sensitive course code.

## Algorithms and evidence

| Area | Implementation | Published evidence |
| --- | --- | --- |
| Searching | [Linear and binary search](src/search.c), including the runtime strategy decision | [Break-even measurements](docs/evidence/search_breakeven.csv) |
| Sorting | [Insertion, merge, heap, and quicksort](src/sort.c), with recursive and iterative merge | [Comparisons, moves, swaps, and timings](docs/evidence/sort_metrics.csv) |
| Hashing | [Linear probing with tombstones](src/hash.c) for insert, lookup, and delete | [Probe counts at 25%, 50%, 75%, and 90% load](docs/evidence/hash_load.csv) |
| Absence streaks | [Divide and conquer and greedy](src/dc_greedy.c) with identical tie rules | [Matching lengths, endpoints, and runtimes](docs/evidence/dc_vs_greedy.csv) |

The [benchmark driver](src/bench.c) produced 69 cases for the report. At 1,000 unsorted records, that run favored sorting first from 229 lookups. A fresh launch uses the built-in calibration and switches at 236. Both streak solvers agreed in all ten benchmark cases. The report derives the time bounds in Section X and compares them with measured operation counts.

For the defense, search for `Rubric 1` through `Rubric 5` in Code::Blocks to locate the relevant functions, benchmark counters, and checks. The technical report has eight report pages plus the title page. Individual reflections are submitted separately.

## Verify and benchmark

With Python 3.9+ and GCC installed, run the full verification suite from the project folder.

```sh
python tests/verify.py
```

It runs the six C suites, 26 built-in checks, file and menu regressions, and the memory audit. The [saved verification log](results/test_report.txt) records the results. The [supplemental checks](report_checks.c) include an exhaustive comparison of both streak solvers against brute force on 9,841 short timelines.

| Windows command | Use |
| --- | --- |
| `.\attendify.exe --test` | Run the 26 built-in checks |
| `.\attendify.exe --bench-search` | Rerun the search break-even benchmark |
| `.\attendify.exe --bench-streaks` | Compare both streak solvers on ten inputs |
| `.\attendify.exe --bench` | Regenerate all four CSV files in `results/` |
| `.\attendify.exe --help` | List all command-line options |

On Linux or macOS, replace `.\attendify.exe` with `./attendance_tracker`. Fresh timings depend on the machine. The measurements cited in the report are preserved in [`docs/evidence/`](docs/evidence/).

## Source layout

- [`src/`](src/) and [`include/`](include/) contain the catalog, menu, algorithm implementations, and public interfaces.
- [`data/`](data/) contains the sample roster. Each line uses `student_id|name|course_code|date_yyyymmdd|status`.
- [`tests/`](tests/) contains the C suites and Python verification scripts.
- [`docs/`](docs/) contains the report, defense slides, project review, and benchmark evidence.
- [`results/`](results/) contains benchmark CSVs and the latest test log.
