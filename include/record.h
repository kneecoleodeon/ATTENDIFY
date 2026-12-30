#ifndef RECORD_H
#define RECORD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct AttendanceRecord {
    int  student_id;
    char name[64];
    char course_code[12];
    int  date_yyyymmdd;
    char status;            /* 'P' present, 'A' absent, 'L' late */
} AttendanceRecord;

typedef struct AttendanceCatalog AttendanceCatalog;

#define STUDENT_ID_TEXT_SIZE 12

// Convert between numeric keys and the displayed DDD-DDDDD format.
bool student_id_parse(const char *text, int *id);
void student_id_format(int id, char text[STUDENT_ID_TEXT_SIZE]);

typedef enum DataOrder {
    DATA_ORDER_RANDOM  = 0,
    DATA_ORDER_SORTED  = 1,
    DATA_ORDER_REVERSE = 2
} DataOrder;

#define DEFAULT_RNG_SEED 20260414ULL

AttendanceCatalog *catalog_create(size_t initial_capacity);
void               catalog_destroy(AttendanceCatalog *cat);
int                catalog_add(AttendanceCatalog *cat, const AttendanceRecord *rec);
/* Update and delete select an existing session by student ID, date and course. */
int                catalog_update(AttendanceCatalog *cat, int student_id, int date_yyyymmdd,
                                  const char *course_code, const AttendanceRecord *new_data);
int                catalog_delete(AttendanceCatalog *cat, int student_id, int date_yyyymmdd,
                                  const char *course_code);
size_t             catalog_get_count(const AttendanceCatalog *cat);

int                catalog_get_record(const AttendanceCatalog *cat, size_t index, AttendanceRecord *out);
int                catalog_get_student_id(const AttendanceCatalog *cat, size_t index);
int                catalog_get_date(const AttendanceCatalog *cat, size_t index);
char               catalog_get_status(const AttendanceCatalog *cat, size_t index);
const char        *catalog_get_name(const AttendanceCatalog *cat, size_t index);
const char        *catalog_get_course(const AttendanceCatalog *cat, size_t index);
bool               catalog_get_sorted_hint(const AttendanceCatalog *cat);

void               catalog_display_record(const AttendanceRecord *rec);
void               catalog_display_all(const AttendanceCatalog *cat, size_t max_rows);

/* Replace only after validation. Empty input is valid. A session key consists
   of student ID, course code and date. Returns a count or -1 on failure. */
int                catalog_load_file(AttendanceCatalog *cat, const char *path);
int                catalog_save_file(const AttendanceCatalog *cat, const char *path);

AttendanceCatalog *catalog_generate(size_t n, DataOrder order, uint64_t seed);
const char        *data_order_name(DataOrder order);
/* Order one student's timeline by date and then by case-sensitive course code. */
int                catalog_extract_student_statuses(const AttendanceCatalog *cat,
                                                    int student_id,
                                                    char *out_buf,
                                                    size_t max_len,
                                                    size_t *out_len);

#endif
