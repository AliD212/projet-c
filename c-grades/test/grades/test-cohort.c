/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/cohort.h"
#include "grades/scale.h"
#include "grades/student.h"

static const char* const labels[] = {"CC1", "CC2", "Exam", "Project"};
static const double coefficients[] = {1, 1.5, 3, 2.5};

static Cohort* sample(void) {
  Scale* scale = scale_create_full(4, labels, coefficients, 6);
  Cohort* cohort = cohort_create(scale);
  scale_destroy(scale);
  assert(cohort != NULL);
  const double a[] = {12, 8, 14.5, 16};
  const double b[] = {9.5, 11, 7, 13.25};
  const double c[] = {15, STUDENT_ABSENT, 18, 10};
  const double* all[] = {a, b, c};
  for (int i = 0; i < 3; i++) {
    char id[16];
    snprintf(id, sizeof(id), "2100000%d", i + 1);
    Student* student = student_create_full(id, 4, all[i]);
    assert(cohort_add(cohort, student) != NULL);
    student_destroy(student);
  }
  return cohort;
}

static void test_create_and_add(void) {
  cohort_init();
  Cohort* cohort = sample();
  assert(cohort_get_count(cohort) == 3);
  assert(scale_get_count(cohort_get_scale(cohort)) == 4);
  assert(strcmp(student_get_id(cohort_get_student(cohort, 0)), "21000001") ==
         0);
  assert(strcmp(student_get_id(cohort_get_student(cohort, 2)), "21000003") ==
         0);
  /* the scale and the students are cloned */
  Student* added = student_create_full("9", 4, (double[]){1, 2, 3, 4});
  Student* stored = cohort_add(cohort, added);
  assert(stored != NULL && stored != added);
  student_set_grade(added, 0, 20);
  assert(student_get_grade(stored, 0) == 1);
  student_destroy(added);
  assert(cohort_get_count(cohort) == 4);
  /* many students: the storage grows */
  for (int i = 0; i < 100; i++) {
    assert(cohort_add(cohort, stored) != NULL);
  }
  assert(cohort_get_count(cohort) == 104);
  cohort_destroy(cohort);
  cohort_destroy(NULL);
  cohort_finish();
}

static void test_default(void) {
  Cohort* cohort = cohort_create_default();
  assert(cohort != NULL);
  assert(cohort_get_count(cohort) == 0);
  assert(scale_get_count(cohort_get_scale(cohort)) == 5);
  cohort_destroy(cohort);
}

static void test_find_and_modify(void) {
  Cohort* cohort = sample();
  Student* student = cohort_find(cohort, "21000002");
  assert(student != NULL && student == cohort_get_student(cohort, 1));
  assert(cohort_find(cohort, "nobody") == NULL);
  assert(cohort_find(cohort, "") == NULL);
  student_set_grade(student, 2, 20);
  assert(student_get_grade(cohort_get_student(cohort, 1), 2) == 20);
  cohort_destroy(cohort);
}

static void test_average(void) {
  Cohort* cohort = sample();
  assert(fabs(cohort_get_average(cohort, 0) - 89.5 / 6) < 1e-9);
  assert(fabs(cohort_get_average(cohort, 1) - 66.125 / 6) < 1e-9);
  assert(fabs(cohort_get_average(cohort, 2) - 89.0 / 6) < 1e-9);
  /* the average follows the scale of the cohort */
  Scale* scale = scale_clone(cohort_get_scale(cohort));
  scale_set_max_weight(scale, 100);
  assert(cohort_set_scale(cohort, scale) == cohort);
  assert(scale_get_max_weight(cohort_get_scale(cohort)) == 100);
  assert(cohort_get_average(cohort, 0) > 0);
  assert(fabs(cohort_get_average(cohort, 0) -
              (12 + 1.5 * 8 + 3 * 14.5 + 2.5 * 16) / 8) < 1e-9);
  scale_destroy(scale);
  cohort_destroy(cohort);
}

static void test_copy_clone_equals(void) {
  Cohort* cohort = sample();
  Cohort* clone = cohort_clone(cohort);
  assert(clone != NULL && clone != cohort);
  assert(cohort_equals(cohort, clone));
  assert(cohort_get_student(clone, 0) != cohort_get_student(cohort, 0));
  student_set_grade(cohort_get_student(clone, 0), 0, 1);
  assert(!cohort_equals(cohort, clone));
  Cohort* other = cohort_create_default();
  assert(cohort_copy(other, cohort) == other);
  assert(cohort_equals(other, cohort));
  assert(cohort_copy(other, other) == other);
  assert(cohort_equals(other, cohort));
  assert(cohort_copy(other, clone) == other);
  assert(cohort_equals(other, clone));
  /* another count of students, another scale */
  Cohort* empty = cohort_create(cohort_get_scale(cohort));
  assert(!cohort_equals(empty, cohort));
  Scale* scale = scale_clone(cohort_get_scale(cohort));
  scale_set_label(scale, 0, "Other");
  assert(cohort_set_scale(empty, scale) == empty);
  Cohort* same_size = cohort_create(scale);
  assert(!cohort_equals(empty, cohort));
  assert(cohort_equals(empty, same_size));
  scale_destroy(scale);
  cohort_destroy(same_size);
  cohort_destroy(empty);
  cohort_destroy(other);
  cohort_destroy(clone);
  cohort_destroy(cohort);
}

static void test_to_string(void) {
  cohort_init();
  Cohort* cohort = sample();
  assert(strcmp(cohort_to_string(cohort),
                "Scale(max weight 6): CC1*1 CC2*1.5 Exam*3 Project*2.5\n"
                "Student(21000001): [12, 8, 14.5, 16]\n"
                "Student(21000002): [9.5, 11, 7, 13.25]\n"
                "Student(21000003): [15, -, 18, 10]") == 0);
  cohort_destroy(cohort);
  cohort = cohort_create_default();
  assert(strncmp(cohort_to_string(cohort), "Scale(max weight 10)", 20) == 0);
  cohort_destroy(cohort);
  cohort_finish();
}

static void test_binary(void) {
  Cohort* cohort = sample();
  FILE* stream = tmpfile();
  assert(cohort_fwrite(cohort, stream) == cohort);
  rewind(stream);
  Cohort* read = cohort_create_default();
  assert(cohort_fread(read, stream) == read);
  assert(cohort_equals(read, cohort));
  assert(!student_is_present(cohort_get_student(read, 2), 1));
  fclose(stream);
  /* an empty cohort */
  Cohort* empty = cohort_create_default();
  stream = tmpfile();
  assert(cohort_fwrite(empty, stream) == empty);
  rewind(stream);
  assert(cohort_fread(read, stream) == read);
  assert(cohort_equals(read, empty));
  fclose(stream);
  cohort_destroy(empty);
  cohort_destroy(read);
  cohort_destroy(cohort);
}

static void test_binary_errors(void) {
  Cohort* cohort = sample();
  FILE* stream = tmpfile();
  cohort_fwrite(cohort, stream);
  int64_t size = ftell(stream);
  char* content = malloc((size_t)size);
  rewind(stream);
  assert(fread(content, 1, (size_t)size, stream) == (size_t)size);
  Cohort* read = cohort_create_default();
  Cohort* backup = cohort_clone(read);
  /* every truncation is refused and the destination is unchanged */
  for (int64_t length = 0; length < size; length++) {
    FILE* cut = tmpfile();
    fwrite(content, 1, (size_t)length, cut);
    rewind(cut);
    assert(cohort_fread(read, cut) == NULL);
    assert(cohort_equals(read, backup));
    fclose(cut);
  }
  /* a wrong signature */
  content[0] = 'X';
  FILE* wrong = tmpfile();
  fwrite(content, 1, (size_t)size, wrong);
  rewind(wrong);
  assert(cohort_fread(read, wrong) == NULL);
  fclose(wrong);
  /* not a file of the library */
  FILE* text = fopen("/dev/null", "r");
  assert(cohort_fwrite(cohort, text) == NULL);
  fclose(text);
  free(content);
  fclose(stream);
  cohort_destroy(backup);
  cohort_destroy(read);
  cohort_destroy(cohort);
}

/** A student that does not fit the scale makes the binary file invalid. */
static void test_binary_incompatible_student(void) {
  Scale* scale = scale_create_full(4, labels, coefficients, 6);
  Cohort* cohort = cohort_create(scale);
  FILE* stream = tmpfile();
  assert(cohort_fwrite(cohort, stream) == cohort);
  /* rewrite the file: same header, then one student with 3 grades */
  int64_t size = ftell(stream);
  char* content = malloc((size_t)size);
  rewind(stream);
  assert(fread(content, 1, (size_t)size, stream) == (size_t)size);
  FILE* forged = tmpfile();
  fwrite(content, 1, (size_t)size - sizeof(unsigned int), forged);
  unsigned int one = 1;
  fwrite(&one, sizeof(one), 1, forged);
  Student* short_student = student_create("1", 3);
  assert(student_fwrite(short_student, forged) == short_student);
  rewind(forged);
  Cohort* read = cohort_create_default();
  assert(cohort_fread(read, forged) == NULL);
  student_destroy(short_student);
  cohort_destroy(read);
  fclose(forged);
  free(content);
  fclose(stream);
  cohort_destroy(cohort);
  scale_destroy(scale);
}

int main(void) {
  test_binary_incompatible_student();
  test_create_and_add();
  test_default();
  test_find_and_modify();
  test_average();
  test_copy_clone_equals();
  test_to_string();
  test_binary();
  test_binary_errors();
  return EXIT_SUCCESS;
}
