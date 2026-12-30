# Attendify project review

## Submission status

The original project builds and its reported algorithm results are reproducible. The reviewed ZIP adds safeguards for attendance data and a sixth C test suite. **Each member still needs to complete their individual reflection.** The worksheet contains prompts and blank lines. Keep only the relevant roles, describe the actual work each person completed and remove prompts before submitting. The defense cover deliberately lists four roles without names.

The comparison uses [Kier999’s ITE14_Project-Fork at 373799a](https://github.com/Kier999/ITE14_Project-Fork/tree/373799ac0f6e508703df24380ed9c39806c85b7b). Its two project PDFs have the same SHA-256 values as the local course brief and rubric. The attendance implementation and the original report links come from [AttendanceTracker_ITE14 at 40786b0](https://github.com/kneecoleodeon/AttendanceTracker_ITE14/tree/40786b0134c806d70f1aa6dbadedb33922e9e394) with local changes. The fork is a library catalog. Its book data, group names and numerical findings belong to a different project.

## What changed in the reviewed ZIP

Line numbers below refer to the original submission. All reproduction tests used temporary data.

| Priority | Original behavior | Correction and verification |
|---|---|---|
| High | In src/data_gen.c from line 202, loading a valid row followed by an invalid row silently returned one record. Saving then lost the invalid row. Loading again appended another copy. | The loader validates a separate catalog, rejects the entire bad import and replaces the live catalog only on success. Eight invalid import scenarios retain the original records. |
| High | In src/main.c from line 745, an empty roster produced 100 invented records that could be saved to the attendance file. | Empty input stays empty. An unreadable or invalid file stops startup with an error. A completed save replaces the original after writing a separate file. A failed save returns an error. |
| High | In src/main.c around lines 432–505, a bad status such as X became P. February 29, 2026 and long fields could enter the catalog. | The menu checks numeric limits, field lengths and status. The catalog validates real dates and field contents. A lowercase valid mark is normalized. February 29, 2024 passes. |
| Medium | In src/data_gen.c from line 82, entering the same absence twice could inflate a streak. | The reviewed version permits one mark per student, course code and date. Add, update and import reject duplicates. The sample has 100 unique sessions. |
| Medium | In src/main.c at line 580, entering zero queries displayed zero but requested a recommendation for one. The menu could also claim a sort succeeded without checking its return value. | The menu passes zero through, rejects negative counts and checks the sort and directory operations. |
| Medium | In src/bench.c around lines 148 and 343, a failed sort or incorrect lookup could still produce measurements. | The benchmark checks sort success, order, query agreement, expected hash hits and misses, and file errors. The streak comparison continues to check length and both endpoints. |
| Medium | Update and delete could select the wrong record when two courses shared a date for the same student. | Both operations now select a session by student ID, course code, and date. A menu regression test verifies that updating and deleting the second course preserves the first. |
| Medium | Heap sort could reorder two courses on the same date and change the longest streak for the same attendance marks. | Timeline preparation now orders same-date sessions by case-sensitive course code. The menu regression checks both file orders and verifies `AAP`, length 2 and indices 0–1 before and after heap sort. |

**Session assumption.** A student can attend different courses on one date. Update and delete use the case-sensitive course code to select the intended session. Streaks span courses and use course code to order any sessions on the same date. A schedule with multiple meetings of the same course on the same day would require a meeting ID. The sample uses one course per student.

## Course rubric and evidence

| Criterion | Weight | What the files and tests demonstrate |
|---|---:|---|
| Search and runtime decisions | 20 | Linear and both binary variants handle duplicate and absent IDs. Raw unsorted input is rejected. At 1,000 unsorted records the reviewed run favors sorting from 229 queries onward. The default decision changes between 235 and 236 queries. Report Section VI and slides 4–5 explain the cost model. |
| Sorting | 20 | Insertion, both merge variants, heap and quicksort passed 45 combinations over three sizes and three input orders. Comparison, move and swap counts matched the report data. See Section VII and slides 6–7. |
| Hashing | 15 | All four loads from 25% to 90% reproduced the probe counts. The supplemental test deleted and restored 7,372 entries at 90% load. The normal directory uses a 70% threshold including tombstones. The controlled benchmark disables resizing. See Section VIII and slide 8. |
| Divide and conquer versus greedy | 15 | Both find the earliest longest consecutive absence. Both matched on all ten benchmark inputs, 2,000 random cases and all 9,841 sequences through length eight against brute force. The menu also passed a reversed 300-session history. See Section IX and slides 9–10. |
| Complexity and measurements | 20 | Section X explains the time and space bounds, including binary search validation and recursion. Reverse insertion required exactly 4,999,950,000 comparisons on 100,000 records. Slide 11 summarizes the bounds. |
| Architecture and defense | 10 | The engine header exposes an opaque catalog. The report has eight pages plus the title page. The deck has 14 slides, five native tables, an embedded chart and notes on every slide. Slide 13 guides the live demonstration. Individual reflections remain unfinished and oral performance cannot be tested from files. |

The rubric weights describe what is assessed. Only the instructor can award points.

## Reproduction results

The report and slides use the reviewed build’s run. The earlier calibration and the previous build are included below to explain how performance changes between runs. The 15 original source links referred to an earlier revision. The final report links to that revision for provenance and identifies the local files for updated measurements. The Code::Blocks project includes all seven source files and seven headers. Compilation used GCC 14.2.0 and the Windows batch build.

| Measurement | Earlier calibration and measurements | Earlier build rerun | Final report and slides |
|---|---:|---:|---:|
| Search break-even at 1,000 records | 236 | 213 | 229 |
| Mean linear comparisons at 1,000 records | 493.62 | 493.62 | 493.62 |
| Mean binary comparisons at 1,000 records | 10.97 | 10.97 | 10.97 |
| Successful sort configurations | 45 | 45 | 45 |
| Hash loads checked | 4 | 4 | 4 |
| Matching D&C and greedy outputs | 10 | 10 | 10 |

Each full run produced 69 rows. Timings, repetition counts, speedups and timing-based thresholds vary. The report and presentation use `docs/evidence/`, identical to `docs/review-runs/reviewed/`. The earlier build rerun remains in `docs/review-runs/original/` for comparison. In a live defense, explain that the default search model uses the saved calibration until another benchmark recalibrates that process.

The fork’s acquisition example returns 160 and 220 for two different knapsack strategies. Attendify keeps its independently computed, equal streak answers. Student 261-00006 has four total absences and a longest streak of two at zero-based indices 8 and 9. Consecutive recorded sessions determine the streak. A present or late mark interrupts it.

## How to demonstrate the checks

1. Extract the reviewed ZIP and run `Start Attendify.bat`. Choose 5, enter 261-00006 and check both output rows. Choose 8 and answer n to keep the sample unchanged.
2. Run `.\attendify.exe --demo` and show steps 9–10. Step 9 updates MATH from P to L and deletes it while the ITE14 absence remains. Step 10 shows heap sort reversing the order of the two same-date catalog rows while the streak timeline stays `AAP`. Both methods still return length 2 at indices 0–1. Both steps use scratch data.
3. Open `results/test_report.txt` for the six C suites, 26 built-in checks, demo, file-handling tests, exhaustive comparison and memory audit. The audited test and demo paths reported zero leaked blocks, invalid frees and damaged guards.
4. Run `python tests/verify.py` with GCC and Python installed to regenerate the verification report. To repeat the full timed experiments, run `.\attendify.exe --bench` from the extracted directory. This replaces the four CSVs in `results/`.
5. Use the report and defense notes for the presentation. The reference fork also has a paginated dataset viewer, a teaching menu and export of every synthetic dataset. Attendify documents seeded generation and keeps its simpler menu. Those optional features are outside the required list of coding artifacts.

The archive includes the reviewed source, launcher, tests, report, presentation, worksheet and benchmark evidence.
