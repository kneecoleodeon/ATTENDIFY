#ifndef DC_GREEDY_H
#define DC_GREEDY_H

#include <stddef.h>

/* The earliest longest run of A marks. Indices are inclusive and zero-based.
   When max_len is zero no session is selected and both indices are zero. */
typedef struct AbsenceRunResult {
    size_t max_len;
    size_t start_index;
    size_t end_index;
} AbsenceRunResult;

int absence_runs_equal(AbsenceRunResult a, AbsenceRunResult b);
AbsenceRunResult longest_absence_dc(const char *seq, size_t n);
AbsenceRunResult longest_absence_greedy(const char *seq, size_t n);
AbsenceRunResult longest_absence_bruteforce(const char *seq, size_t n);

#endif
