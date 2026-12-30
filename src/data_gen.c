#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "engine.h"

struct AttendanceCatalog {
    AttendanceRecord *records;
    size_t            count;
    size_t            capacity;
    bool              sorted_hint;
};

static uint64_t xorshift64star(uint64_t *state) {
    uint64_t x = (*state != 0ULL) ? *state : DEFAULT_RNG_SEED;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    *state = x;
    return x * 2685821657736338717ULL;
}

static size_t build_2026_weekdays(int *out_dates, size_t max_dates) {
    static const int mdays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int dow = 4;
    size_t n = 0;

    for (int m = 1; m <= 12 && n < max_dates; ++m) {
        for (int d = 1; d <= mdays[m - 1] && n < max_dates; ++d) {
            if (dow >= 1 && dow <= 5) {
                out_dates[n++] = 20260000 + m * 100 + d;
            }
            dow = (dow + 1) % 7;
        }
    }
    return n;
}

static const char *const FIRST_NAMES[32] = {
    "Aiden", "Bella", "Caleb", "Diana", "Ethan", "Fiona", "Gabriel", "Hannah",
    "Isaac", "Julia", "Kevin", "Layla", "Mason", "Nadia", "Owen", "Paige",
    "Quinn", "Rachel", "Samuel", "Tessa", "Uriel", "Valerie", "Wyatt", "Ximena",
    "Yusuf", "Zoe", "Adrian", "Bianca", "Carlos", "Daphne", "Elias", "Freya"
};

static const char *const LAST_NAMES[32] = {
    "Alvarez", "Bautista", "Castro", "Delgado", "Evangelista", "Fernandez",
    "Gonzales", "Hernandez", "Ignacio", "Jimenez", "Keller", "Lim",
    "Mendoza", "Navarro", "Ocampo", "Pascual", "Quintero", "Reyes",
    "Santos", "Torres", "Urbano", "Villanueva", "Wang", "Xavier",
    "Ybanez", "Zamora", "Aquino", "Borja", "Cruz", "Dizon", "Espinoza", "Flores"
};

static const char *const COURSE_CODES[6] = {
    "ITE14", "CS101", "CS201", "IT102", "MATH14", "DSA202"
};

AttendanceCatalog *catalog_create(size_t initial_capacity) {
    AttendanceCatalog *cat = (AttendanceCatalog *)malloc(sizeof(AttendanceCatalog));
    if (!cat) {
        return NULL;
    }
    size_t cap = (initial_capacity > 0) ? initial_capacity : 16;
    if (cap > SIZE_MAX / sizeof(AttendanceRecord)) { free(cat); return NULL; }
    cat->records = (AttendanceRecord *)malloc(cap * sizeof(AttendanceRecord));
    if (!cat->records) {
        free(cat);
        return NULL;
    }
    cat->count = 0;
    cat->capacity = cap;
    cat->sorted_hint = true;
    return cat;
}

void catalog_destroy(AttendanceCatalog *cat) {
    if (!cat) {
        return;
    }
    free(cat->records);
    free(cat);
}

static int valid_field(const char *s, size_t cap) {
    if (!memchr(s, 0, cap) || strpbrk(s, "|\r\n")) return 0;
    return s[strspn(s, " \t")] != '\0';
}

static int valid_record(const AttendanceRecord *r) {
    static const int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    if (!r || r->student_id <= 0 || r->date_yyyymmdd < 10000101 ||
        r->date_yyyymmdd > 99991231 ||
        !valid_field(r->name, sizeof r->name) ||
        !valid_field(r->course_code, sizeof r->course_code) ||
        !(r->status == 'A' || r->status == 'P' || r->status == 'L')) return 0;
    int y = r->date_yyyymmdd / 10000, m = r->date_yyyymmdd / 100 % 100;
    int d = r->date_yyyymmdd % 100;
    int leap = y%4 == 0 && (y%100 != 0 || y%400 == 0);
    return m >= 1 && m <= 12 && d >= 1 && d <= days[m] + (m == 2 && leap);
}

static int compare_sessions(const AttendanceRecord *a, const AttendanceRecord *b) {
    if (a->student_id != b->student_id) return a->student_id < b->student_id ? -1 : 1;
    if (a->date_yyyymmdd != b->date_yyyymmdd) return a->date_yyyymmdd < b->date_yyyymmdd ? -1 : 1;
    return strcmp(a->course_code, b->course_code);
}

static int compare_ptrs(const void *p, const void *q) {
    return compare_sessions(*(const AttendanceRecord *const *)p, *(const AttendanceRecord *const *)q);
}

static int unique_sessions(const AttendanceCatalog *cat) {
    if (cat->count < 2) return 1;
    const AttendanceRecord **index = malloc(cat->count * sizeof(*index));
    if (!index) return 0;
    for (size_t i=0; i<cat->count; i++) index[i] = &cat->records[i];
    qsort(index, cat->count, sizeof(*index), compare_ptrs);
    int ok = 1;
    for (size_t i=1; i<cat->count; i++) {
        if (!compare_sessions(index[i-1], index[i])) { ok = 0; break; }
    }
    free(index);
    return ok;
}

static int append_record(AttendanceCatalog *cat, const AttendanceRecord *rec) {
    if (!cat || !rec) {
        return -1;
    }
    if (cat->count == cat->capacity) {
        size_t new_cap = (cat->capacity < 16) ? 16 : cat->capacity * 2;
        if (new_cap < cat->capacity || new_cap > SIZE_MAX / sizeof(AttendanceRecord)) {
            return -1;
        }
        AttendanceRecord *grown = (AttendanceRecord *)realloc(
            cat->records, new_cap * sizeof(AttendanceRecord));
        if (!grown) {
            return -1;
        }
        cat->records = grown;
        cat->capacity = new_cap;
    }
    bool stays_sorted = cat->sorted_hint &&
                        (cat->count == 0 || cat->records[cat->count - 1].student_id <= rec->student_id);
    cat->records[cat->count++] = *rec;
    cat->sorted_hint = stays_sorted;
    return 0;
}

int catalog_add(AttendanceCatalog *cat, const AttendanceRecord *rec) {
    if (!cat || !valid_record(rec)) return -1;
    for (size_t i=0; i<cat->count; i++)
        if (!compare_sessions(&cat->records[i],rec)) return -1;
    return append_record(cat,rec);
}

static size_t find_session(const AttendanceCatalog *cat, int student_id,
                           int date_yyyymmdd, const char *course_code) {
    for (size_t i = 0; i < cat->count; ++i) {
        const AttendanceRecord *rec = &cat->records[i];
        if (rec->student_id == student_id && rec->date_yyyymmdd == date_yyyymmdd &&
            strcmp(rec->course_code, course_code) == 0) {
            return i;
        }
    }
    return cat->count;
}

int catalog_update(AttendanceCatalog *cat, int student_id, int date_yyyymmdd,
                   const char *course_code, const AttendanceRecord *new_data) {
    if (!cat || !course_code || !valid_record(new_data)) {
        return -1;
    }
    size_t index = find_session(cat, student_id, date_yyyymmdd, course_code);
    if (index == cat->count) {
        return -1;
    }
    for (size_t i = 0; i < cat->count; ++i) {
        if (i != index && compare_sessions(&cat->records[i], new_data) == 0) {
            return -1;
        }
    }
    cat->records[index] = *new_data;
    cat->sorted_hint = false;
    return 0;
}

int catalog_delete(AttendanceCatalog *cat, int student_id, int date_yyyymmdd,
                   const char *course_code) {
    if (!cat || !course_code) {
        return -1;
    }
    size_t index = find_session(cat, student_id, date_yyyymmdd, course_code);
    if (index == cat->count) {
        return -1;
    }
    for (size_t i = index; i + 1 < cat->count; ++i) {
        cat->records[i] = cat->records[i + 1];
    }
    cat->count--;
    return 0;
}

size_t catalog_get_count(const AttendanceCatalog *cat) {
    return cat ? cat->count : 0;
}

int catalog_get_record(const AttendanceCatalog *cat, size_t index, AttendanceRecord *out) {
    if (!cat || !out || index >= cat->count) {
        return -1;
    }
    *out = cat->records[index];
    return 0;
}

int catalog_get_student_id(const AttendanceCatalog *cat, size_t index) {
    return (cat && index < cat->count) ? cat->records[index].student_id : -1;
}

int catalog_get_date(const AttendanceCatalog *cat, size_t index) {
    return (cat && index < cat->count) ? cat->records[index].date_yyyymmdd : -1;
}

char catalog_get_status(const AttendanceCatalog *cat, size_t index) {
    return (cat && index < cat->count) ? cat->records[index].status : '\0';
}

const char *catalog_get_name(const AttendanceCatalog *cat, size_t index) {
    return (cat && index < cat->count) ? cat->records[index].name : NULL;
}

const char *catalog_get_course(const AttendanceCatalog *cat, size_t index) {
    return (cat && index < cat->count) ? cat->records[index].course_code : NULL;
}

bool catalog_get_sorted_hint(const AttendanceCatalog *cat) {
    return cat ? cat->sorted_hint : false;
}

bool student_id_parse(const char *text, int *id) {
    const char *digits = "0123456789";
    char compact[9];
    if (strlen(text) == 9 && text[3] == '-') {
        if (text[0] == '0' || strspn(text, digits) != 3 || strspn(text + 4, digits) != 5) {
            return false;
        }
        memcpy(compact, text, 3);
        memcpy(compact + 3, text + 4, 6);
        text = compact;
    } else if (!*text || text[strspn(text, digits)] != '\0') {
        return false;
    }
    errno = 0;
    long value = strtol(text, NULL, 10);
    if (errno || value < 1 || value > INT_MAX) {
        return false;
    }
    *id = (int)value;
    return true;
}

void student_id_format(int id, char text[STUDENT_ID_TEXT_SIZE]) {
    if (id >= 10000000 && id <= 99999999) {
        snprintf(text, STUDENT_ID_TEXT_SIZE, "%03d-%05d", id / 100000, id % 100000);
    } else {
        snprintf(text, STUDENT_ID_TEXT_SIZE, "%d", id);
    }
}

void catalog_display_record(const AttendanceRecord *rec) {
    if (!rec) {
        return;
    }
    char id[STUDENT_ID_TEXT_SIZE];
    student_id_format(rec->student_id, id);
    printf("%-10s %-24s %-10s %-10d %c\n",
           id, rec->name, rec->course_code,
           rec->date_yyyymmdd, rec->status);
}

void catalog_display_all(const AttendanceCatalog *cat, size_t max_rows) {
    if (!cat || cat->count == 0) {
        printf("Catalog is empty.\n");
        return;
    }
    size_t limit = (max_rows == 0 || max_rows > cat->count) ? cat->count : max_rows;
    printf("%-10s %-24s %-10s %-10s %s\n",
           "StudentID", "Name", "Course", "Date", "Status");
    printf("------------------------------------------------------------------\n");
    for (size_t i = 0; i < limit; ++i) {
        catalog_display_record(&cat->records[i]);
    }
    if (limit < cat->count) {
        printf("... (%zu more record(s) not shown; total %zu)\n",
               cat->count - limit, cat->count);
    }
}

static int parse_record(char *line, AttendanceRecord *rec) {
    char *f[5] = {line};
    for (int i=1; i<5; i++) {
        char *sep = strchr(f[i-1], '|');
        if (!sep) return -1;
        *sep = 0;
        f[i] = sep + 1;
    }
    if (!student_id_parse(f[0], &rec->student_id) ||
        strlen(f[1]) >= sizeof rec->name || strlen(f[2]) >= sizeof rec->course_code ||
        strlen(f[3]) != 8 || strspn(f[3],"0123456789") != 8 || strlen(f[4]) != 1) return -1;
    strcpy(rec->name,f[1]);
    strcpy(rec->course_code,f[2]);
    rec->date_yyyymmdd = (int)strtol(f[3],NULL,10);
    rec->status = (char)toupper((unsigned char)*f[4]);
    return valid_record(rec) ? 0 : -1;
}

// Validate attendance records before replacing the catalog
int catalog_load_file(AttendanceCatalog *cat, const char *path) {
    if (!cat || !path) return -1;
    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    AttendanceCatalog *next = catalog_create(64);
    if (!next) { fclose(fp); return -1; }
    char line[256];
    size_t len=0, number=1;
    int ch, ok=1;
    do {
        ch = fgetc(fp);
        if (ch != '\n' && ch != EOF) {
            if (!ch || len >= sizeof line - 1) { ok=0; break; }
            line[len++] = (char)ch;
            continue;
        }
        if (len && line[len-1]=='\r') len--;
        line[len]=0;
        char *start=line;
        if (number==1 && !strncmp(start, "\xef\xbb\xbf", 3)) start+=3;
        if (*start && *start!='#' && start[strspn(start," \t")]) {
            AttendanceRecord r={0};
            if (next->count >= INT_MAX || parse_record(start,&r) || append_record(next,&r)) {
                ok=0; break;
            }
        }
        number++;
        len=0;
    } while (ch != EOF);
    if (!ok) fprintf(stderr,"Invalid or oversized row in %s at line %zu.\n",path,number);
    if (ferror(fp)) ok=0;
    if (fclose(fp)) ok=0;
    if (ok && !unique_sessions(next)) {
        fprintf(stderr,"Cannot verify unique student, course and date combinations in %s.\n",path);
        ok=0;
    }
    if (ok) {
        AttendanceCatalog previous=*cat;
        *cat=*next;
        *next=previous;
    }
    catalog_destroy(next);
    return ok ? (int)cat->count : -1;
}

// Save the roster through a temporary file
int catalog_save_file(const AttendanceCatalog *cat, const char *path) {
    if (!cat || !path) {
        return -1;
    }
    char tmp[1024];
    int n = snprintf(tmp,sizeof tmp,"%s.new",path);
    if (n < 0 || (size_t)n >= sizeof tmp) return -1;
    FILE *fp = fopen(tmp,"r");
    if (fp) { fclose(fp); return -1; }
    fp = fopen(tmp, "w");
    if (!fp) return -1;
    fprintf(fp, "# student_id|name|course_code|date_yyyymmdd|status\n");
    for (size_t i = 0; i < cat->count; ++i) {
        const AttendanceRecord *r = &cat->records[i];
        char id[STUDENT_ID_TEXT_SIZE];
        student_id_format(r->student_id, id);
        fprintf(fp, "%s|%s|%s|%d|%c\n", id, r->name, r->course_code, r->date_yyyymmdd, r->status);
    }
    int err = ferror(fp);
    if (fclose(fp) != 0) err=1;
#ifdef _WIN32
    if (!err && !MoveFileExA(tmp,path,MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) err=1;
#else
    if (!err && rename(tmp,path)) err=1;
#endif
    if (err) remove(tmp);
    return err ? -1 : 0;
}

const char *data_order_name(DataOrder order) {
    switch (order) {
        case DATA_ORDER_RANDOM:  return "random";
        case DATA_ORDER_SORTED:  return "sorted";
        case DATA_ORDER_REVERSE: return "reverse";
        default:                 return "unknown";
    }
}

// Generate attendance records for the benchmarks
AttendanceCatalog *catalog_generate(size_t n, DataOrder order, uint64_t seed) {
    int weekdays[270];
    size_t num_weekdays = build_2026_weekdays(weekdays, sizeof(weekdays) / sizeof(weekdays[0]));

    AttendanceCatalog *cat = catalog_create(n > 0 ? n : 16);
    if (!cat) {
        return NULL;
    }
    if (n == 0) {
        cat->sorted_hint = true;
        return cat;
    }

    uint64_t rng = (seed != 0ULL) ? seed : DEFAULT_RNG_SEED;
    size_t num_students = (n >= 100) ? (n / 10) : ((n >= 2) ? (n / 2) : n);
    if (num_students == 0) {
        num_students = 1;
    }

    size_t idx = 0;
    for (size_t s = 0; s < num_students && idx < n; ++s) {
        size_t rem_records = n - idx;
        size_t rem_students = num_students - s;
        size_t sessions = rem_records / rem_students + (rem_records % rem_students != 0);
        if (sessions > num_weekdays) {
            sessions = num_weekdays;
        }

        uint64_t r1 = xorshift64star(&rng);
        uint64_t r2 = xorshift64star(&rng);
        const char *fn = FIRST_NAMES[(size_t)(r1 & 31ULL)];
        const char *ln = LAST_NAMES[(size_t)(r2 & 31ULL)];
        const char *course = COURSE_CODES[(size_t)((r1 >> 8) % 6ULL)];
        size_t max_start = (num_weekdays > sessions) ? (num_weekdays - sessions) : 0;
        size_t start_day = (max_start > 0) ? (size_t)((r2 >> 8) % (uint64_t)(max_start + 1)) : 0;

        for (size_t k = 0; k < sessions && idx < n; ++k) {
            AttendanceRecord rec;
            memset(&rec, 0, sizeof(rec));
            rec.student_id = 26100001 + (int)s;
            snprintf(rec.name, sizeof(rec.name), "%s %s #%04zu", fn, ln, s);
            snprintf(rec.course_code, sizeof(rec.course_code), "%s", course);
            rec.date_yyyymmdd = weekdays[start_day + k];

            uint64_t sr = xorshift64star(&rng) % 100ULL;
            rec.status = (sr < 75ULL) ? 'P' : ((sr < 90ULL) ? 'A' : 'L');
            cat->records[idx++] = rec;
        }
    }
    cat->count = idx;

    if (order == DATA_ORDER_SORTED) {
        cat->sorted_hint = true;
    } else if (order == DATA_ORDER_REVERSE) {
        for (size_t i = 0; i < cat->count / 2; ++i) {
            AttendanceRecord tmp = cat->records[i];
            cat->records[i] = cat->records[cat->count - 1 - i];
            cat->records[cat->count - 1 - i] = tmp;
        }
        cat->sorted_hint = false;
    } else {
        for (size_t i = cat->count - 1; i > 0; --i) {
            size_t j = (size_t)(xorshift64star(&rng) % (uint64_t)(i + 1));
            AttendanceRecord tmp = cat->records[i];
            cat->records[i] = cat->records[j];
            cat->records[j] = tmp;
        }
        cat->sorted_hint = false;
    }
    return cat;
}

// Build the absence timeline in date and course-code order
int catalog_extract_student_statuses(const AttendanceCatalog *cat,
                                     int student_id,
                                     char *out_buf,
                                     size_t max_len,
                                     size_t *out_len) {
    if (!cat || !out_buf || max_len == 0) {
        return -1;
    }
    size_t cap = 16;
    size_t n = 0;
    const AttendanceRecord **sessions = malloc(cap * sizeof(*sessions));
    if (!sessions) {
        return -1;
    }

    for (size_t i = 0; i < cat->count; ++i) {
        if (cat->records[i].student_id == student_id) {
            if (n == cap) {
                cap *= 2;
                const AttendanceRecord **grown = realloc(sessions, cap * sizeof(*sessions));
                if (!grown) {
                    free(sessions);
                    return -1;
                }
                sessions = grown;
            }
            sessions[n++] = &cat->records[i];
        }
    }

    for (size_t i = 1; i < n; ++i) {
        const AttendanceRecord *key = sessions[i];
        size_t j = i;
        while (j > 0 && compare_sessions(sessions[j - 1], key) > 0) {
            sessions[j] = sessions[j - 1];
            j--;
        }
        sessions[j] = key;
    }

    size_t copy_n = (n < max_len - 1) ? n : (max_len - 1);
    for (size_t i = 0; i < copy_n; ++i) {
        out_buf[i] = sessions[i]->status;
    }
    out_buf[copy_n] = '\0';
    if (out_len) {
        *out_len = copy_n;
    }
    free(sessions);
    return 0;
}

int catalog_linear_search_id(const AttendanceCatalog *cat, int student_id,
                             size_t *out_index, uint64_t *out_comparisons) {
    if (!cat) {
        return SEARCH_ERR_INVALID;
    }
    return linear_search_id(cat->records, cat->count, student_id, out_index, out_comparisons);
}

int catalog_linear_search_name(const AttendanceCatalog *cat, const char *name,
                               size_t *out_index, uint64_t *out_comparisons) {
    if (!cat) {
        return SEARCH_ERR_INVALID;
    }
    return linear_search_name(cat->records, cat->count, name, out_index, out_comparisons);
}

int catalog_binary_search_id(const AttendanceCatalog *cat, int student_id,
                             size_t *out_index, uint64_t *out_comparisons) {
    if (!cat) {
        return SEARCH_ERR_INVALID;
    }
    if (cat->sorted_hint) {
        return binary_search_id_presorted(cat->records, cat->count, student_id,
                                          out_index, out_comparisons);
    }
    return binary_search_id(cat->records, cat->count, student_id,
                            out_index, out_comparisons);
}

int catalog_binary_search_id_recursive(const AttendanceCatalog *cat, int student_id,
                                       size_t *out_index, uint64_t *out_comparisons) {
    if (!cat) {
        return SEARCH_ERR_INVALID;
    }
    if (cat->sorted_hint) {
        return binary_search_id_recursive_presorted(cat->records, cat->count, student_id,
                                                    out_index, out_comparisons);
    }
    return binary_search_id_recursive(cat->records, cat->count, student_id,
                                      out_index, out_comparisons);
}

int catalog_find_all_by_id(const AttendanceCatalog *cat, int student_id,
                           size_t *out_first, size_t *out_count, uint64_t *out_comparisons) {
    if (!cat) {
        return SEARCH_ERR_INVALID;
    }
    return binary_search_id_range(cat->records, cat->count, student_id,
                                  out_first, out_count, out_comparisons);
}

int catalog_sort(AttendanceCatalog *cat, SortAlgo algo, CmpCtx *ctx) {
    if (!cat) {
        return -1;
    }
    int rc = -1;
    switch (algo) {
        case SORT_INSERTION:       rc = insertion_sort(cat->records, cat->count, ctx); break;
        case SORT_MERGE_RECURSIVE: rc = merge_sort_recursive(cat->records, cat->count, ctx); break;
        case SORT_MERGE_ITERATIVE: rc = merge_sort_iterative(cat->records, cat->count, ctx); break;
        case SORT_HEAP:            rc = heap_sort(cat->records, cat->count, ctx); break;
        case SORT_QUICK:           rc = quick_sort(cat->records, cat->count, ctx); break;
        default:                   return -1;
    }
    if (rc == 0) {
        cat->sorted_hint = true;
    }
    return rc;
}

int catalog_populate_hash(const AttendanceCatalog *cat, HashTable *ht) {
    if (!cat || !ht) {
        return HASH_ERR_INVALID;
    }
    for (size_t i = 0; i < cat->count; ++i) {
        int rc = hash_insert(ht, &cat->records[i], NULL);
        if (rc != HASH_OK) {
            return rc;
        }
    }
    return HASH_OK;
}
