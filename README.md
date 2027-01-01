# Attendify student attendance tracker

A console application written in C99. It loads and stores student attendance records,
searches and sorts them, retrieves student records through a hash table, and detects the
longest streak of consecutive absences using Greedy and Divide-and-Conquer strategies.
It also benchmarks and compares how the algorithms perform.

## Reviewed build

Download the [final Windows ZIP](https://github.com/kneecoleodeon/ATTENDIFY/releases/latest/download/Attendify-Final.zip)
or open the [technical report](docs/ITE14_Report.pdf) and
[defense slides](docs/Attendify-Defense.pptx).

The report and slides use the same 69 cases measured on this reviewed build.
The revised report has eight pages plus the title page. Section X derives the
time bounds and compares them with measured search comparisons, sort counts,
hash probes, and streak operation counts. Individual reflections will be
submitted separately.
See [the project review](docs/Project-Review.md) for the comparison with
[Kier999’s catalog project](https://github.com/Kier999/ITE14_Project-Fork/tree/373799ac0f6e508703df24380ed9c39806c85b7b).
The six C suites include a new integration test for loading, sorting, searching,
hashing, saving and streak analysis. Section XI of the report summarizes all six suites.

Run `python tests/verify.py` with Python 3.9+ and GCC to rebuild in a temporary
folder, run all six C suites, the 26 built-in checks, the demo, the supplemental
checks, the menu scenarios and the memory audit. The script replaces only
`results/test_report.txt`. For the full timed experiments, run the separate
`--bench` command. It can take several minutes on the largest insertion sorts.
The original measurements for this report are in [docs/evidence](docs/evidence/). The four
CSV files supplied in `results/` start with the same data. The measured
threshold for 1,000 unsorted records is 229 queries. A fresh launch uses the
built-in search calibration, which changes strategy at 236. The runtime
calibration changes only within the process that ran the search benchmark.

## Run the live demo

On 64-bit Windows, extract the entire project and double-click **Start Attendify.bat**.
Choose **5** and enter **261-00006**. The sample has timeline `APPPAPPPAA`.
Both algorithms identify January 22 and 23 as the longest consecutive absence.

| Method | Length | Start index | End index |
|---|---:|---:|---:|
| Divide and conquer | 2 | 8 | 9 |
| Greedy | 2 | 8 | 9 |

Each method reads the same timeline independently. Sessions are ordered by date, with
same-date sessions ordered by case-sensitive course code. P and L interrupt a streak.
Count positions from zero and include both endpoints. When two runs tie, the earliest
one wins. With no absences, both methods return length zero and the menu prints dashes
for the endpoints. MATCH requires agreement on all three fields. Runtime is separate.

Use `8` to exit and answer `n` to keep the sample unchanged.
Run `.\attendify.exe --bench-streaks` in PowerShell to compare ten benchmark inputs.
This rewrites only `results/dc_vs_greedy.csv`. A disagreement produces a nonzero exit
code. The reference copy in `docs/evidence/` preserves the timing run used in the report.
Run `.\attendify.exe --demo` for the full application demo. Step 9 uses scratch
data for student 261-00006 on January 22, 2026. It updates MATH from P to L,
then deletes MATH while keeping the ITE14 absence. Step 10 shows that heap sort can
reorder catalog rows while the timeline stays `AAP` and both methods keep length 2
at indices 0–1. Use
`.\attendify.exe --test` for the built-in checks. Open `Attendify.cbp` in
Code::Blocks or run `.\build.bat` to rebuild the supplied executable.

## Reproduce the absence streak comparison

The constrained task is to select one contiguous block of recorded sessions for a
student. Every mark in that block must be A. Maximize its length and break ties by
earliest start. A gap between class dates does not break the block.

The greedy scan extends the current run or resets it on P or L. It keeps the best
run seen so far. Divide and conquer compares the best run in each half with the
run that joins the left suffix to the right prefix. Both take linear time on a
prepared sequence. Greedy uses constant extra space and divide and conquer uses
a logarithmic recursion stack. The menu prepares the timeline before either call.

With GCC on the path, run these commands from the project folder in PowerShell.
The first check compares both algorithms against brute force on 9,841 timelines.
The optional Python 3 check exercises the menu and all ten benchmark cases in
a temporary folder. It checks a 300-session history stored in reverse order and
verifies the same-date streak before and after heap sort with both file orders.

```powershell
gcc -std=c99 -Wall -Wextra -O2 -Iinclude report_checks.c src/data_gen.c src/search.c src/sort.c src/hash.c src/dc_greedy.c -o report_checks
.\report_checks.exe
python tests/check_streaks.py
```

The streak comparison appears in Section IX of [the report](docs/ITE14_Report.pdf)
and on slides 9–10 of [the presentation](docs/Attendify-Defense.pptx).
In Code::Blocks, search for `Rubric 1` through `Rubric 5` in the source and
tests to find the relevant code during the defense.

## Requirements

- GCC (MinGW-w64 on Windows, or gcc on Linux/macOS)
- Git is optional when working from the ZIP.
- Optional: `make` (`mingw32-make` on Windows)

## Build and run

From the project root (the folder that contains `src/` and `include/`):

```sh
gcc -Wall -Wextra -std=c99 -O2 -Iinclude src/*.c -o attendance_tracker
```

| System                   | Run                        |
| ------------------------ | -------------------------- |
| Linux / macOS / Git Bash | `./attendance_tracker`     |
| Windows PowerShell       | `.\attendance_tracker.exe` |

Always run the program from the project root, because it reads `data/attendance.txt` and writes benchmarks to `results/`.

CLI flags (default with no flags opens the interactive menu):

| Flag             | What it does                                                   |
| ---------------- | -------------------------------------------------------------- |
| `--menu`         | Starts the interactive menu (default when no flags are passed) |
| `--demo`         | Runs the automated end-to-end demo                             |
| `--test`         | Runs all 26 built-in verification checks                       |
| `--bench`        | Runs all benchmarks and writes `results/*.csv`                 |
| `--bench-search` | Regenerates `results/search_breakeven.csv` only                |
| `--bench-streaks` | Checks both streak outputs and times the solvers separately |
| `--all`          | Runs `--test`, `--demo`, and `--bench` in order                |
| `--help`, `-h`   | Prints the CLI usage summary                                   |

With `make` (`mingw32-make` on Windows):

| Command         | What it does                                                          |
| --------------- | --------------------------------------------------------------------- |
| `make`          | Builds `attendance_tracker` from every file in `src/`                |
| `make run`      | Builds, then starts the interactive menu                              |
| `make demo`     | Builds, then runs `--demo`                                            |
| `make bench`    | Builds, then exports `results/*.csv`                                  |
| `make test`     | Builds and runs every `tests/test_*.c` plus `--test`                  |
| `make memaudit` | Builds with runtime heap leak and canary checks (`tests/mem_audit.c`) |
| `make clean`    | Deletes built files                                                   |

`make test` and `make clean` use Unix-style commands. On Windows, use Git Bash or WSL for them, or compile individual `tests/test_*.c` files directly.

## Project structure

```
attendance_tracker/
├── include/        Header files (declarations and shared types)
│   ├── engine.h        Includes every module + ATTENDANCE_FILE constant
│   ├── record.h        AttendanceRecord + opaque AttendanceCatalog
│   ├── search.h  sort.h  hash.h  dc_greedy.h  benchmark.h
├── src/            Source files (the real code)
│   ├── main.c  data_gen.c  search.c  sort.c  hash.c  dc_greedy.c  bench.c
├── tests/          test_record.c  test_search.c  test_sort.c  test_hash.c  test_dc_greedy.c
│                   test_integration.c  mem_audit.{h,c}  check_streaks.py  check_io.py  verify.py
├── data/           attendance.txt
├── results/        test_report.txt  sort_metrics.csv  search_breakeven.csv  hash_load.csv  dc_vs_greedy.csv
├── docs/           ITE14_Report.pdf, Attendify-Defense.pptx, project review and benchmark evidence
├── report_checks.c Supplemental checks for the report
├── .gitignore
├── Makefile
└── README.md
```

The folder name must be lowercase `include`. Linux and macOS treat `Include` and `include` as different folders.

## Who owns what

| Module                               | Files                                          | Member                             |
| ------------------------------------ | ---------------------------------------------- | ---------------------------------- |
| Searching and decision logic         | `search.h`, `search.c`                         | Role A — Search Architect          |
| Sorting and instrumentation          | `sort.h`, `sort.c`                             | Role B — Sort & Measure Engineer   |
| Benchmarking                         | `benchmark.h`, `bench.c`                       | Role B coordinates, all contribute |
| Hash table                           | `hash.h`, `hash.c`                             | Role C — Hash & Integration Lead   |
| Record management, menu, integration | `record.h`, `data_gen.c`, `engine.h`, `main.c` | Role C — Hash & Integration Lead   |
| Consecutive-absence analysis         | `dc_greedy.h`, `dc_greedy.c`                   | Role D — D&C & Greedy Analyst      |

## Agreed interfaces

These are the core signatures declared in `include/` that `main.c` and `tests/` call:

```c
AttendanceCatalog *catalog_create(size_t initial_capacity);
void               catalog_destroy(AttendanceCatalog *cat);
int                catalog_add(AttendanceCatalog *cat, const AttendanceRecord *rec);
int                catalog_update(AttendanceCatalog *cat, int student_id, int date_yyyymmdd,
                                  const char *course_code, const AttendanceRecord *new_data);
int                catalog_delete(AttendanceCatalog *cat, int student_id, int date_yyyymmdd,
                                  const char *course_code);
int                catalog_load_file(AttendanceCatalog *cat, const char *path);
int                catalog_save_file(const AttendanceCatalog *cat, const char *path);

int            linear_search_id(const AttendanceRecord *arr, size_t n, int student_id, size_t *out_index, uint64_t *out_comparisons);
int            linear_search_name(const AttendanceRecord *arr, size_t n, const char *name, size_t *out_index, uint64_t *out_comparisons);
int            binary_search_id(const AttendanceRecord *arr, size_t n, int student_id, size_t *out_index, uint64_t *out_comparisons);
int            binary_search_id_recursive(const AttendanceRecord *arr, size_t n, int student_id, size_t *out_index, uint64_t *out_comparisons);
SearchStrategy decide_search_strategy(size_t n, int is_sorted, size_t expected_queries, double cost_of_sort);

typedef struct { uint64_t comparisons; uint64_t moves; uint64_t swaps; double elapsed_ms; } CmpCtx;
int insertion_sort(AttendanceRecord *arr, size_t n, CmpCtx *ctx);
int merge_sort_recursive(AttendanceRecord *arr, size_t n, CmpCtx *ctx);
int merge_sort_iterative(AttendanceRecord *arr, size_t n, CmpCtx *ctx);
int heap_sort(AttendanceRecord *arr, size_t n, CmpCtx *ctx);
int quick_sort(AttendanceRecord *arr, size_t n, CmpCtx *ctx);

HashTable *hash_create(size_t initial_capacity, bool auto_resize);
void       hash_destroy(HashTable *ht);
int        hash_insert(HashTable *ht, const AttendanceRecord *rec, uint64_t *out_probes);
int        hash_find(const HashTable *ht, int student_id, AttendanceRecord *out_rec, uint64_t *out_probes);
int        hash_delete(HashTable *ht, int student_id, uint64_t *out_probes);
void       hash_print_stats(const HashTable *ht);

AbsenceRunResult longest_absence_dc(const char *seq, size_t n);
AbsenceRunResult longest_absence_greedy(const char *seq, size_t n);
AbsenceRunResult longest_absence_bruteforce(const char *seq, size_t n);
int absence_runs_equal(AbsenceRunResult a, AbsenceRunResult b);

int bench_run_all(const char *results_dir);
int bench_dc_vs_greedy(const char *csv_path);
```

Sorting functions track comparisons, moves, swaps, and `clock()` time inside `CmpCtx`.
Search and hash functions report comparison and probe counts via their output pointers.

## Data file format

`data/attendance.txt` stores one attendance record per line:

```
# student_id|name|course_code|date_yyyymmdd|status
261-00001|Aiden Alvarez|ITE14|20260112|P
```

Blank lines and lines starting with `#` are ignored. Status values are `P` (present), `A` (absent), or `L` (late).

Enter a student ID such as `241-00000`, `251-00000`, or `261-00000`. The first
group is a three-digit prefix and the second group is a five-digit serial. Eight-digit
IDs can also be entered without the hyphen. Older positive numeric IDs still load.
Use a nonblank name and course code and a real eight-digit date. Lowercase status
letters are accepted. The separator character cannot
appear in names or course codes. A student can attend multiple courses on a date.
Only one record per student, course and date is allowed in this version.
To update or delete a record, enter its student ID, date, and exact course code
as stored. An update then asks for the replacement values. Streaks cover all
recorded courses.

Loading validates the whole file before replacing the catalog. An empty file
starts an empty roster. An unreadable or invalid file stops startup and leaves
the input unchanged. A save first writes `data/attendance.txt.new` and then
replaces the roster. If a previous partial save exists, compare it with the
original before moving it aside. Windows uses the system file replacement API.
The interface accepts names up to 63 bytes and course codes up to 11 bytes.

The supplied menu sample uses the original attendance file. To test a modified
roster, use a separate extracted copy so that the repeatable menu test can
still find student 261-00006 in the supplied sample.
