/* Exercise the public interfaces together on scratch data only. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "engine.h"

int main(void) {
    const char *path = "test_integration_tmp.txt";
    AttendanceCatalog *cat = catalog_create(1);
    AttendanceCatalog *copy = catalog_create(1);
    HashTable *ht = hash_create(7, false);
    AttendanceRecord r[] = {
        {42,"Student","ITE14",20240229,'A'},
        {17,"Another","ITE14",20240228,'P'},
        {42,"Student","ITE14",20240228,'A'},
        {42,"Student","ITE14",20240227,'L'}
    };
    assert(cat && copy && ht);
    for (int i=0; i<4; i++) assert(catalog_add(cat,&r[i])==0);
    assert(catalog_add(cat,&r[0])!=0);
    assert(catalog_update(cat,42,20240228,"ITE14",&r[0])!=0);
    assert(catalog_get_count(cat)==4);
    size_t first=0, count=0;
    assert(catalog_binary_search_id(cat,42,&first,NULL)==SEARCH_ERR_UNSORTED);
    CmpCtx ctx;
    assert(catalog_sort(cat,SORT_MERGE_RECURSIVE,&ctx)==0);
    assert(catalog_find_all_by_id(cat,42,&first,&count,NULL)==SEARCH_OK);
    assert(first==1 && count==3);
    assert(catalog_populate_hash(cat,ht)==HASH_OK);
    AttendanceRecord found;
    assert(hash_get_count(ht)==2 && hash_find(ht,42,&found,NULL)==HASH_OK);
    assert(found.date_yyyymmdd==20240229);
    assert(catalog_save_file(cat,path)==0);
    assert(catalog_load_file(copy,path)==4 && catalog_load_file(copy,path)==4);
    assert(catalog_get_sorted_hint(copy) && catalog_get_count(copy)==4);
    char seq[4];
    size_t n=0;
    assert(!catalog_extract_student_statuses(copy,42,seq,sizeof seq,&n));
    assert(n==3 && !strcmp(seq,"LAA"));
    AbsenceRunResult expected = {2,1,2};
    assert(absence_runs_equal(expected,longest_absence_dc(seq,n)));
    assert(absence_runs_equal(expected,longest_absence_greedy(seq,n)));
    puts("PASS  ID range 1..3, hash date 20240229, file reload, streak LAA = 2 [1..2].");

    const char *bad[]={
        "42|Student|ITE14|20260229|A", "0|N|X|20260201|P", "9|N|X|20260201|Aextra",
        "9|N|X|20260201|Q", "9|N|X|20260201|L|extra", "9||X|20260201|A",
        "9876543210123456789|N|X|20260201|P", "1|N|X|20260201|L"
    };
    for(size_t i=0;i<sizeof bad/sizeof bad[0];i++) {
        FILE *fp=fopen(path,"w");
        assert(fp);
        fprintf(fp,"1|N|X|20260201|P\n%s\n",bad[i]);
        assert(!fclose(fp));
        assert(catalog_load_file(copy,path)<0);
        assert(catalog_get_count(copy)==4 && catalog_get_sorted_hint(copy));
        assert(catalog_get_date(copy,3)==20240229 && catalog_get_status(copy,3)=='A');
    }
    puts("PASS  Eight invalid imports rejected with the original catalog preserved.");
    assert(catalog_delete(copy,17,20240228,"ITE14")==0);
    assert(catalog_get_count(copy)==3);
    assert(hash_delete(ht,17,NULL)==HASH_OK && hash_find(ht,42,&found,NULL)==HASH_OK);
    assert(decide_search_strategy(1000,0,235,0)==SEARCH_STRATEGY_LINEAR);
    assert(decide_search_strategy(1000,0,236,0)==SEARCH_STRATEGY_BINARY_AFTER_SORT);
    puts("PASS  Directory deletion and the 235/236 default search decision.");
    hash_destroy(ht);
    catalog_destroy(copy);
    catalog_destroy(cat);
    assert(remove(path)==0);
    return 0;
}
