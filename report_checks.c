/* Supplemental checks for AttendanceTracker_ITE14, revision 40786b0.
   From the repository root, with this file copied there:
   gcc -std=c99 -Wall -Wextra -O2 -Iinclude report_checks.c src/data_gen.c src/search.c src/sort.c src/hash.c src/dc_greedy.c -o report_checks
   Run without -DNDEBUG. Does not change the attendance data or CSV files. */
#include "engine.h"
#include <assert.h>
#include <stdio.h>

static void load_trial(int n) {
    HashTable *ht = hash_create(16381, false);
    assert(ht);
    uint64_t probes, insertion = 0, deletion = 0, misses = 0, lookup = 0;
    AttendanceRecord r = {0, "Demo", "ITE14", 20260105, 'P'}, out;
    const int base = 20260001;
    for (int i=0; i<n; ++i) {
        r.student_id = base+i;
        assert(hash_insert(ht,&r,&probes)==HASH_OK);
        insertion += probes;
    }
    for (int i=0; i<n; ++i) {
        assert(hash_find(ht,base+i,&out,&probes)==HASH_OK && out.student_id==base+i);
        lookup += probes;
    }
    for (int i=0; i<10000; ++i) {
        assert(hash_find(ht,50000001+i,&out,&probes)==HASH_NOT_FOUND);
        misses += probes;
    }
    for (int i=0; i<n; i+=2) {
        assert(hash_delete(ht,base+i,&probes)==HASH_OK);
        deletion += probes;
    }
    for (int i=0; i<n; ++i) {
        int status = hash_find(ht,base+i,&out,NULL);
        assert(i%2 ? status==HASH_OK && out.student_id==base+i : status==HASH_NOT_FOUND);
    }
    assert(hash_get_tombstone_count(ht)==(size_t)(n+1)/2);
    for (int i=0; i<n; i+=2) {
        r.student_id=base+i;
        assert(hash_insert(ht,&r,NULL)==HASH_OK);
    }
    assert(hash_get_count(ht)==(size_t)n && hash_get_tombstone_count(ht)==0);
    for (int i=0; i<n; ++i)
        assert(hash_find(ht,base+i,&out,NULL)==HASH_OK && out.student_id==base+i);
    printf("%d,%.4f,%.4f,%.4f,%d,%.4f,0\n",n,(double)insertion/n,(double)lookup/n,
           misses/10000.0,(n+1)/2,(double)deletion/((n+1)/2));
    hash_destroy(ht);
}

static int equal(AbsenceRunResult a, AbsenceRunResult b) {
    return a.max_len==b.max_len && a.start_index==b.start_index && a.end_index==b.end_index;
}

int main(void) {
    printf("Record bytes: %zu\n",sizeof(AttendanceRecord));
    int n[]={4095,8191,12286,14743};
    puts("inserted,insert_mean,hit_mean,miss_mean,deleted,delete_mean,final_tombstones");
    for (int j=0; j<4; ++j) load_trial(n[j]);
    char s[9]={0};
    int count=0;
    // Rubric 4 - Compare with brute force on all 9,841 timelines of lengths 0 to 8.
    for (int len=0, limit=1; len<=8; ++len, limit*=3) {
        for (int j=0; j<limit; ++j) {
            int code=j;
            for (int k=0; k<len; ++k,code/=3) s[k]="PAL"[code%3];
            AbsenceRunResult ref=longest_absence_bruteforce(s,len);
            assert(equal(ref,longest_absence_greedy(s,len)));
            assert(equal(ref,longest_absence_dc(s,len)));
            ++count;
        }
    }
    printf("All %d sequences of length 0 through 8 agree.\n",count);
    size_t sizes[]={16,24,32,64,128,500,1000,5000,10000,50000,100000};
    puts("n,sorted_one_query,first_strict_win_on_unsorted_within_1000_queries");
    for (int i=0; i<11; ++i) {
        size_t q=1;
        while (q<=1000 && decide_search_strategy(sizes[i],0,q,0.0)==SEARCH_STRATEGY_LINEAR) ++q;
        printf("%zu,%s,%zu\n",sizes[i],search_strategy_name(decide_search_strategy(sizes[i],1,1,0)),q>1000?0:q);
    }
    return 0;
}
