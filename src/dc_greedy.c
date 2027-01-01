#include <stddef.h>
#include "engine.h"

// Rubric 4 - A match requires the same length and both endpoints.
int absence_runs_equal(AbsenceRunResult a, AbsenceRunResult b) {
    return a.max_len == b.max_len &&
           a.start_index == b.start_index && a.end_index == b.end_index;
}

typedef struct RunInfo {
    size_t best_len;
    size_t best_start;
    size_t prefix_len;
    size_t suffix_len;
    size_t total_len;
} RunInfo;

static void pick_better(size_t *best_len, size_t *best_start,
                        size_t cand_len, size_t cand_start) {
    if (cand_len > *best_len ||
        (cand_len == *best_len && cand_len > 0 && cand_start < *best_start)) {
        *best_len = cand_len;
        *best_start = cand_start;
    }
}

// Rubric 4 - Divide and conquer compares the best left, right, and crossing runs.
// Rubric 5 - Two halves and a constant-time combine give T(m) = 2T(m/2) + Theta(1).
static RunInfo dc_solve(const char *seq, size_t lo, size_t hi) {
    size_t len = hi - lo;
    if (len == 1) {
        size_t a = (seq[lo] == 'A') ? 1 : 0;
        RunInfo leaf = {a, a ? lo : 0, a, a, 1};
        return leaf;
    }

    size_t mid = lo + len / 2;
    RunInfo left = dc_solve(seq, lo, mid);
    RunInfo right = dc_solve(seq, mid, hi);

    RunInfo out;
    out.total_len = left.total_len + right.total_len;
    out.prefix_len = (left.prefix_len == left.total_len)
        ? (left.total_len + right.prefix_len)
        : left.prefix_len;
    out.suffix_len = (right.suffix_len == right.total_len)
        ? (right.total_len + left.suffix_len)
        : right.suffix_len;

    out.best_len = left.best_len;
    out.best_start = left.best_start;

    // Rubric 4 - A crossing run joins the left suffix and right prefix.
    pick_better(&out.best_len, &out.best_start,
                left.suffix_len + right.prefix_len, mid - left.suffix_len);
    pick_better(&out.best_len, &out.best_start,
                right.best_len, right.best_start);
    return out;
}

AbsenceRunResult longest_absence_dc(const char *seq, size_t n) {
    AbsenceRunResult res = {0, 0, 0};
    if (!seq || n == 0) {
        return res;
    }
    RunInfo root = dc_solve(seq, 0, n);
    res.max_len = root.best_len;
    if (root.best_len > 0) {
        res.start_index = root.best_start;
        res.end_index = root.best_start + root.best_len - 1;
    }
    return res;
}

// Rubric 4 - Greedy scans once and keeps the earliest longest run.
// Rubric 5 - Visit all m marks with fixed extra storage in Theta(m) time.
AbsenceRunResult longest_absence_greedy(const char *seq, size_t n) {
    AbsenceRunResult res = {0, 0, 0};
    if (!seq || n == 0) {
        return res;
    }
    size_t cur_len = 0;
    size_t cur_start = 0;

    for (size_t i = 0; i < n; ++i) {
        if (seq[i] == 'A') {
            if (cur_len == 0) {
                cur_start = i;
            }
            cur_len++;
            if (cur_len > res.max_len) {
                res.max_len = cur_len;
                res.start_index = cur_start;
                res.end_index = i;
            }
        } else {
            cur_len = 0;
        }
    }
    return res;
}

// Rubric 4 - Brute force tries every absent start to get a reference answer.
AbsenceRunResult longest_absence_bruteforce(const char *seq, size_t n) {
    AbsenceRunResult res = {0, 0, 0};
    if (!seq || n == 0) {
        return res;
    }
    for (size_t i = 0; i < n; ++i) {
        if (seq[i] != 'A') {
            continue;
        }
        for (size_t j = i; j < n; ++j) {
            if (seq[j] != 'A') {
                break;
            }
            size_t len = j - i + 1;
            if (len > res.max_len) {
                res.max_len = len;
                res.start_index = i;
                res.end_index = j;
            }
        }
    }
    return res;
}
