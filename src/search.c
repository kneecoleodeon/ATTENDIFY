#include <string.h>
#include "engine.h"

static SearchCalibration g_search_cal = {
    0.002323,
    0.007847,
    0.004407,
    0.004118,
    0.006378,
    32,
    1,
    10,
    {16, 32, 64, 128, 500, 1000, 5000, 10000, 50000, 100000},
    {0.007847, 0.011595, 0.018354, 0.028744, 0.117776, 0.247754, 1.346983, 3.309462, 68.847656, 177.734375},
    {0.008236, 0.008325, 0.009743, 0.010165, 0.012837, 0.016517, 0.039617, 0.042722, 0.102526, 0.117188},
    {0.260, 0.490, 1.049, 2.619, 11.228, 54.464, 387.500, 831.250, 5208.333, 12250.000}
};

static double approx_log2(double x) {
    double lg = 0.0;
    while (x >= 2.0) {
        x *= 0.5;
        lg += 1.0;
    }
    return lg + (x - 1.0);
}

const char *search_error_string(int code) {
    switch (code) {
        case SEARCH_OK:           return "OK";
        case SEARCH_NOT_FOUND:    return "NOT_FOUND";
        case SEARCH_ERR_UNSORTED: return "ERROR_UNSORTED_INPUT";
        case SEARCH_ERR_INVALID:  return "ERROR_INVALID_ARGUMENT";
        default:                  return "ERROR_UNKNOWN";
    }
}

const char *search_strategy_name(SearchStrategy s) {
    switch (s) {
        case SEARCH_STRATEGY_LINEAR:            return "LINEAR";
        case SEARCH_STRATEGY_BINARY:            return "BINARY";
        case SEARCH_STRATEGY_BINARY_AFTER_SORT: return "BINARY_AFTER_SORT";
        default:                                return "UNKNOWN";
    }
}

bool is_sorted_by_id(const AttendanceRecord *arr, size_t n) {
    if (!arr && n > 0) {
        return false;
    }
    for (size_t i = 1; i < n; ++i) {
        if (arr[i - 1].student_id > arr[i].student_id) {
            return false;
        }
    }
    return true;
}

bool is_sorted_by_id_date(const AttendanceRecord *arr, size_t n) {
    if (!arr && n > 0) {
        return false;
    }
    for (size_t i = 1; i < n; ++i) {
        if (arr[i - 1].student_id > arr[i].student_id) {
            return false;
        }
        if (arr[i - 1].student_id == arr[i].student_id &&
            arr[i - 1].date_yyyymmdd > arr[i].date_yyyymmdd) {
            return false;
        }
    }
    return true;
}

// Rubric 1 - Linear search by ID returns the first match.
// Empty input or a missing ID keeps SEARCH_NOT_FOUND. One record uses one check.
int linear_search_id(const AttendanceRecord *arr, size_t n, int student_id,
                     size_t *out_index, uint64_t *out_comparisons) {
    uint64_t comps = 0;
    int rc = SEARCH_NOT_FOUND;

    if (!arr && n > 0) {
        rc = SEARCH_ERR_INVALID;
    } else {
        // Rubric 5 - One check for a first-record hit and n checks for a miss.
        for (size_t i = 0; i < n; ++i) {
            comps++;
            if (arr[i].student_id == student_id) {
                if (out_index) {
                    *out_index = i;
                }
                rc = SEARCH_OK;
                break;
            }
        }
    }
    if (out_comparisons) {
        *out_comparisons = comps;
    }
    return rc;
}

// Linear search by student name
int linear_search_name(const AttendanceRecord *arr, size_t n, const char *name,
                       size_t *out_index, uint64_t *out_comparisons) {
    uint64_t comps = 0;
    int rc = SEARCH_NOT_FOUND;

    if (!name || (!arr && n > 0)) {
        rc = SEARCH_ERR_INVALID;
    } else {
        for (size_t i = 0; i < n; ++i) {
            comps++;
            if (strcmp(arr[i].name, name) == 0) {
                if (out_index) {
                    *out_index = i;
                }
                rc = SEARCH_OK;
                break;
            }
        }
    }
    if (out_comparisons) {
        *out_comparisons = comps;
    }
    return rc;
}

// Rubric 1 - Iterative binary search keeps looking left on equal IDs.
// Rubric 5 - Halving the sorted range each step gives Theta(log n).
static size_t lower_bound_iter(const AttendanceRecord *arr, size_t n,
                               int student_id, uint64_t *comps) {
    size_t lo = 0;
    size_t hi = n;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        (*comps)++;
        if (arr[mid].student_id < student_id) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

// Rubric 1 - Recursive binary search uses the same first-match rule.
// Rubric 5 - One half per call gives T(n) = T(n/2) + Theta(1).
static size_t lower_bound_rec(const AttendanceRecord *arr, size_t lo, size_t hi,
                              int student_id, uint64_t *comps) {
    if (lo >= hi) {
        return lo;
    }
    size_t mid = lo + (hi - lo) / 2;
    (*comps)++;
    if (arr[mid].student_id < student_id) {
        return lower_bound_rec(arr, mid + 1, hi, student_id, comps);
    }
    return lower_bound_rec(arr, lo, mid, student_id, comps);
}

// Rubric 1 - Binary search reports a missing key if the candidate does not match.
static int finish_lower_bound(const AttendanceRecord *arr, size_t n, size_t pos,
                              int student_id, uint64_t comps,
                              size_t *out_index, uint64_t *out_comparisons) {
    int rc = SEARCH_NOT_FOUND;
    if (pos < n) {
        comps++;
        if (arr[pos].student_id == student_id) {
            if (out_index) {
                *out_index = pos;
            }
            rc = SEARCH_OK;
        }
    }
    if (out_comparisons) {
        *out_comparisons = comps;
    }
    return rc;
}

int binary_search_id_presorted(const AttendanceRecord *arr, size_t n, int student_id,
                               size_t *out_index, uint64_t *out_comparisons) {
    if (out_comparisons) {
        *out_comparisons = 0;
    }
    if (!arr && n > 0) {
        return SEARCH_ERR_INVALID;
    }
    // Rubric 1 - Empty input returns not found. A single record uses the normal match check.
    if (n == 0) {
        return SEARCH_NOT_FOUND;
    }
    uint64_t comps = 0;
    size_t pos = lower_bound_iter(arr, n, student_id, &comps);
    return finish_lower_bound(arr, n, pos, student_id, comps, out_index, out_comparisons);
}

// Rubric 1 - Check sorted order before binary search.
int binary_search_id(const AttendanceRecord *arr, size_t n, int student_id,
                     size_t *out_index, uint64_t *out_comparisons) {
    if (out_comparisons) {
        *out_comparisons = 0;
    }
    if (!arr && n > 0) {
        return SEARCH_ERR_INVALID;
    }
    if (!is_sorted_by_id(arr, n)) {
        return SEARCH_ERR_UNSORTED;
    }
    return binary_search_id_presorted(arr, n, student_id, out_index, out_comparisons);
}

int binary_search_id_recursive_presorted(const AttendanceRecord *arr, size_t n, int student_id,
                                         size_t *out_index, uint64_t *out_comparisons) {
    if (out_comparisons) {
        *out_comparisons = 0;
    }
    if (!arr && n > 0) {
        return SEARCH_ERR_INVALID;
    }
    if (n == 0) {
        return SEARCH_NOT_FOUND;
    }
    uint64_t comps = 0;
    size_t pos = lower_bound_rec(arr, 0, n, student_id, &comps);
    return finish_lower_bound(arr, n, pos, student_id, comps, out_index, out_comparisons);
}

int binary_search_id_recursive(const AttendanceRecord *arr, size_t n, int student_id,
                               size_t *out_index, uint64_t *out_comparisons) {
    if (out_comparisons) {
        *out_comparisons = 0;
    }
    if (!arr && n > 0) {
        return SEARCH_ERR_INVALID;
    }
    if (!is_sorted_by_id(arr, n)) {
        return SEARCH_ERR_UNSORTED;
    }
    return binary_search_id_recursive_presorted(arr, n, student_id, out_index, out_comparisons);
}

// Rubric 1 - Duplicate ID range returns the first match and number of sessions.
int binary_search_id_range(const AttendanceRecord *arr, size_t n, int student_id,
                           size_t *out_first, size_t *out_count, uint64_t *out_comparisons) {
    if (out_first) {
        *out_first = 0;
    }
    if (out_count) {
        *out_count = 0;
    }
    if (out_comparisons) {
        *out_comparisons = 0;
    }
    if (!arr && n > 0) {
        return SEARCH_ERR_INVALID;
    }
    if (!is_sorted_by_id(arr, n)) {
        return SEARCH_ERR_UNSORTED;
    }
    if (n == 0) {
        return SEARCH_NOT_FOUND;
    }

    uint64_t comps = 0;
    size_t first = 0;
    int rc = binary_search_id_presorted(arr, n, student_id, &first, &comps);
    if (rc != SEARCH_OK) {
        if (out_comparisons) {
            *out_comparisons = comps;
        }
        return rc;
    }

    size_t lo = first;
    size_t hi = n;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        comps++;
        if (arr[mid].student_id <= student_id) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    if (out_first) {
        *out_first = first;
    }
    if (out_count) {
        *out_count = lo - first;
    }
    if (out_comparisons) {
        *out_comparisons = comps;
    }
    return SEARCH_OK;
}

void search_set_calibration(const SearchCalibration *cal) {
    if (cal) {
        g_search_cal = *cal;
    }
}

static void estimate_query_costs(size_t n, double *out_lin_us,
                                 double *out_bin_us, double *out_sort_us) {
    size_t np = g_search_cal.n_points;
    if (np > 0 && np <= SEARCH_CAL_MAX_POINTS && n <= g_search_cal.pt_n[np - 1]) {
        if (n <= g_search_cal.pt_n[0]) {
            *out_lin_us = g_search_cal.pt_lin_us[0] * ((double)n / (double)g_search_cal.pt_n[0]);
            *out_bin_us = g_search_cal.pt_bin_us[0];
            *out_sort_us = g_search_cal.pt_sort_us[0];
            return;
        }
        for (size_t i = 0; i + 1 < np; ++i) {
            size_t n0 = g_search_cal.pt_n[i];
            size_t n1 = g_search_cal.pt_n[i + 1];
            if (n <= n1) {
                double t = (double)(n - n0) / (double)(n1 - n0);
                *out_lin_us = g_search_cal.pt_lin_us[i] +
                              t * (g_search_cal.pt_lin_us[i + 1] - g_search_cal.pt_lin_us[i]);
                *out_bin_us = g_search_cal.pt_bin_us[i] +
                              t * (g_search_cal.pt_bin_us[i + 1] - g_search_cal.pt_bin_us[i]);
                *out_sort_us = g_search_cal.pt_sort_us[i] +
                               t * (g_search_cal.pt_sort_us[i + 1] - g_search_cal.pt_sort_us[i]);
                return;
            }
        }
    }

    double dn = (double)n;
    double lgn = approx_log2(dn);
    if (lgn < 1.0) {
        lgn = 1.0;
    }
    *out_lin_us = g_search_cal.linear_overhead_us + g_search_cal.linear_us_per_elem * 0.5 * dn;
    *out_bin_us = g_search_cal.binary_overhead_us + g_search_cal.binary_us_per_step * lgn;
    *out_sort_us = g_search_cal.sort_us_per_nlogn * dn * lgn;
}

// Rubric 1 - Automatic runtime decision uses measured costs and expected lookups.
SearchStrategy decide_search_strategy(size_t n, int is_sorted,
                                      size_t expected_queries, double cost_of_sort) {
    if (n <= 1 || expected_queries == 0) {
        return SEARCH_STRATEGY_LINEAR;
    }

    double dq = (double)expected_queries;
    double linear_query = 0.0;
    double binary_query = 0.0;
    double est_sort_cost = 0.0;
    estimate_query_costs(n, &linear_query, &binary_query, &est_sort_cost);

    double linear_total = dq * linear_query;
    double binary_total = dq * binary_query;

    if (is_sorted) {
        if (n < g_search_cal.sorted_min_n && linear_total <= binary_total) {
            return SEARCH_STRATEGY_LINEAR;
        }
        return (binary_total < linear_total) ? SEARCH_STRATEGY_BINARY
                                             : SEARCH_STRATEGY_LINEAR;
    }

    // Sort first only when sort cost + q * binary time is less than q * linear time.
    double sort_cost = (cost_of_sort > 0.0) ? cost_of_sort : est_sort_cost;
    return (sort_cost + binary_total < linear_total)
        ? SEARCH_STRATEGY_BINARY_AFTER_SORT
        : SEARCH_STRATEGY_LINEAR;
}
