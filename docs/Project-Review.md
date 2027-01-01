# Attendify validation and benchmark notes

This review supports the [technical report](ITE14_Report.pdf), [defense slides](Attendify-Defense.pptx), and Windows submission package. The baseline attendance implementation is [ATTENDIFY at `40786b0`](https://github.com/kneecoleodeon/ATTENDIFY/tree/40786b0134c806d70f1aa6dbadedb33922e9e394). The [ITE 14 library catalog project at `373799a`](https://github.com/Kier999/ITE14_Project-Fork/tree/373799ac0f6e508703df24380ed9c39806c85b7b) served as a course reference.

## Data integrity and regression coverage

| Scenario | Verified behavior |
| --- | --- |
| Invalid import | The loader validates a temporary catalog. All eight rejected imports preserved the existing records. |
| Empty or unreadable roster | An empty roster stays empty. An unreadable file produces a startup error. |
| Failed save | The app writes a temporary file before replacing the roster. A failed save preserves the original file. |
| Invalid attendance record | Invalid dates, unrecognized marks, overlong fields, and duplicate session keys are rejected. Valid lowercase marks are normalized. |
| Same-date update or delete | The operation selects the session by student ID, course code, and date. Editing and deleting MATH leaves the ITE14 absence intact. |
| Same-date streak after a sort | The timeline orders sessions by date and then by case-sensitive course code. Both solvers return length 2 at indices 0–1 for `AAP` before and after heap sort. |

Streaks span all recorded courses for a student. Recording multiple meetings of the same course on one day would require a meeting ID. The supplied roster assigns one course to each student.

## Evidence by rubric criterion

| Criterion | Weight | Evidence |
| --- | ---: | --- |
| Search and runtime decisions | 20 | Linear and both binary variants cover empty and single-record inputs, duplicate IDs, and missing keys. The raw-array binary entry validates order. Section VI and slides 4–5 derive the break-even threshold. |
| Sorting | 20 | Insertion, both merge variants, heap, and quicksort passed 45 combinations of size and input order. Section VII and slides 6–7 compare counts and timings. |
| Hashing | 15 | The fixed-capacity benchmark measures probes at 25%, 50%, 75%, and 90% load. The 90% supplemental test deleted and restored 7,372 IDs. Section VIII and slide 8 explain tombstones and probe growth. |
| Divide and conquer versus greedy | 15 | Both methods matched on all ten benchmark inputs, 2,000 random tests, and all 9,841 timelines through length eight. Section IX and slides 9–10 cover the algorithms and comparison. |
| Complexity and measurements | 20 | Section X derives time and space bounds and relates them to recorded counts. Reverse insertion used 4,999,950,000 comparisons on 100,000 records. The ten instrumented streak runs confirmed the predicted counts. Slide 11 summarizes the bounds. |
| Architecture and defense | 10 | The catalog has an opaque interface. The report has eight body pages and the 13-slide deck includes speaker notes. The README provides the live demo. |

## Benchmark provenance

The report and slides cite the same 69-case run in [`docs/evidence/`](evidence/), preserved in the [reviewed run archive](review-runs/reviewed/). The [baseline rerun](review-runs/original/) provides a comparison. Timings, speedups, and timing-based thresholds can vary by machine and run.

| Measurement | Earlier calibration or results | Baseline rerun | Report and slides |
| --- | ---: | ---: | ---: |
| Search break-even at 1,000 unsorted records | 236 | 213 | 229 |
| Mean linear comparisons at 1,000 records | 493.62 | 493.62 | 493.62 |
| Mean binary comparisons at 1,000 records | 10.97 | 10.97 | 10.97 |
| Successful sorting configurations | 45 | 45 | 45 |
| Hash loads checked | 4 | 4 | 4 |
| Matching streak outputs | 10 | 10 | 10 |

The startup search model uses built-in estimates until a search benchmark recalibrates the running process. The interactive hash directory rebuilds at a 70% threshold that accounts for tombstones. The fixed-capacity load benchmark disables resizing.

## Run the checks

Follow the [live demo](../README.md#live-demo) for the sample streak and same-date scenarios. Run `python tests/verify.py` with GCC and Python installed to regenerate the [verification log](../results/test_report.txt). GCC 14.2.0 built the reviewed Windows package. The audited test and demo paths reported zero leaked blocks, invalid frees, and guard errors.
