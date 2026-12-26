#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "engine.h"

int main(void) {
    /* Expected ranges are written independently of both algorithms. */
    const struct { const char *seq; AbsenceRunResult expected; } examples[] = {
        {"",             {0, 0, 0}},
        {"LPP",          {0, 0, 0}},
        {"A",            {1, 0, 0}},
        {"AALAAP",       {2, 0, 1}},
        {"PAAAPAAAP",    {3, 1, 3}},
        {"PPAAAALP",     {4, 2, 5}},
        {"APPPAPPPAA",   {2, 8, 9}}
    };
    for (size_t i = 0; i < sizeof(examples)/sizeof(examples[0]); ++i) {
        const char *s = examples[i].seq;
        assert(absence_runs_equal(longest_absence_dc(s, strlen(s)), examples[i].expected));
        assert(absence_runs_equal(longest_absence_greedy(s, strlen(s)), examples[i].expected));
    }
    assert(!absence_runs_equal((AbsenceRunResult){3,1,3}, (AbsenceRunResult){3,5,7}));
    assert(!absence_runs_equal((AbsenceRunResult){3,1,3}, (AbsenceRunResult){3,1,4}));
    assert(!absence_runs_equal((AbsenceRunResult){3,1,3}, (AbsenceRunResult){2,1,3}));
    const char *fixed[6] = {"", "P", "A", "AAAAAA", "AAPAAAPAA", "PAAAPAAAP"};
    for (int i = 0; i < 6; ++i) {
        size_t len = strlen(fixed[i]);
        AbsenceRunResult bf = longest_absence_bruteforce(fixed[i], len);
        AbsenceRunResult dc = longest_absence_dc(fixed[i], len);
        AbsenceRunResult gr = longest_absence_greedy(fixed[i], len);
        assert(dc.max_len == bf.max_len && dc.start_index == bf.start_index && dc.end_index == bf.end_index);
        assert(gr.max_len == bf.max_len && gr.start_index == bf.start_index && gr.end_index == bf.end_index);
    }

    uint64_t rng = 987654321ULL;
    const char chars[3] = {'P', 'A', 'L'};
    char buf[24];
    for (int t = 0; t < 2000; ++t) {
        rng ^= rng >> 12; rng ^= rng << 25; rng ^= rng >> 27;
        size_t n = (size_t)((rng * 2685821657736338717ULL) % 20ULL) + 1;
        for (size_t i = 0; i < n; ++i) {
            rng ^= rng >> 12; rng ^= rng << 25; rng ^= rng >> 27;
            uint64_t c = (rng * 2685821657736338717ULL) % 10ULL;
            buf[i] = (c < 5) ? chars[1] : (c < 8 ? chars[0] : chars[2]);
        }
        buf[n] = '\0';
        AbsenceRunResult bf = longest_absence_bruteforce(buf, n);
        AbsenceRunResult dc = longest_absence_dc(buf, n);
        AbsenceRunResult gr = longest_absence_greedy(buf, n);
        assert(dc.max_len == bf.max_len && dc.start_index == bf.start_index && dc.end_index == bf.end_index);
        assert(gr.max_len == bf.max_len && gr.start_index == bf.start_index && gr.end_index == bf.end_index);
    }

    printf("All dc_greedy tests passed.\n");
    return 0;
}
