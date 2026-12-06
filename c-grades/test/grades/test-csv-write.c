/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/cohort.h"
#include "grades/csv.h"
#include "grades/scale.h"
#include "grades/student.h"

#include "test-support.inc"

/** Content of a stream (a temporary file) as a string. */
static char* slurp(FILE* stream) {
  int64_t size = ftell(stream);
  char* text = malloc((size_t)size + 1);
  rewind(stream);
  assert(fread(text, 1, (size_t)size, stream) == (size_t)size);
  text[size] = '\0';
  return text;
}

static Cohort* read_file(const char* name) {
  FILE* stream = open_data(name);
  Cohort* cohort = csv_read_cohort(stream, NULL, 0);
  fclose(stream);
  assert(cohort != NULL);
  return cohort;
}

static void test_write_with_averages(void) {
  Cohort* cohort = read_file("valid/grades.csv");
  FILE* stream = tmpfile();
  assert(csv_write_cohort(cohort, stream, true) == cohort);
  char* text = slurp(stream);
  assert(strcmp(text,
                "student,CC1,CC2,Exam,Project,average\n"
                "coefficient,1,1.5,3,2.5,6\n"
                "21000001,12,8,14.5,16,14.92\n"
                "21000002,9.5,11,7,13.25,11.02\n"
                "21000003,15,,18,10,14.83\n") == 0);
  free(text);
  fclose(stream);
  cohort_destroy(cohort);
}

static void test_write_without_averages_is_identity(void) {
  /* the files of the data directory are written back identically (they are
     in the canonical form: LF, no useless zero, no space) */
  const char* files[] = {"valid/grades.csv",         "valid/absent-grades.csv",
                         "valid/ties.csv",           "valid/decimals.csv",
                         "valid/optional-cells.csv", "valid/many-columns.csv",
                         "valid/leading-zeros.csv",  "valid/one-grade.csv",
                         "valid/empty-students.csv"};
  for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
    Cohort* cohort = read_file(files[i]);
    FILE* stream = tmpfile();
    assert(csv_write_cohort(cohort, stream, false) == cohort);
    char* written = slurp(stream);
    FILE* original = open_data(files[i]);
    fseek(original, 0, SEEK_END);
    char* expected = slurp(original);
    if (strcmp(written, expected) != 0) {
      fprintf(stderr, "%s differs:\n%s\n--\n%s\n", files[i], written, expected);
      exit(EXIT_FAILURE);
    }
    free(expected);
    free(written);
    fclose(original);
    fclose(stream);
    cohort_destroy(cohort);
  }
}

/** Writing then reading gives back the same cohort. */
static void test_round_trip(void) {
  Cohort* cohort = read_file("valid/decimals.csv");
  /* values that need all the digits */
  Student* student = student_create_full(
      "x", 4, (double[]){0.1, 19.999999999999, 1.0 / 3, 20});
  cohort_add(cohort, student);
  student_destroy(student);
  FILE* stream = tmpfile();
  assert(csv_write_cohort(cohort, stream, true) == cohort);
  rewind(stream);
  Cohort* read = csv_read_cohort(stream, NULL, 0);
  assert(read != NULL);
  assert(cohort_get_count(read) == cohort_get_count(cohort));
  assert(scale_equals(cohort_get_scale(read), cohort_get_scale(cohort)));
  for (size_t i = 0; i < cohort_get_count(read); i++) {
    for (size_t j = 0; j < 4; j++) {
      double a = student_get_grade(cohort_get_student(read, i), j);
      double b = student_get_grade(cohort_get_student(cohort, i), j);
      assert(a - b < 1e-12 && b - a < 1e-12);
    }
  }
  cohort_destroy(read);
  fclose(stream);
  cohort_destroy(cohort);
}

static void test_write_scale(void) {
  Cohort* cohort = read_file("valid/grades.csv");
  FILE* stream = tmpfile();
  assert(csv_write_scale(cohort_get_scale(cohort), stream) ==
         cohort_get_scale(cohort));
  char* text = slurp(stream);
  assert(strcmp(text,
                "student,CC1,CC2,Exam,Project,average\n"
                "coefficient,1,1.5,3,2.5,6\n") == 0);
  free(text);
  rewind(stream);
  Scale* scale = csv_read_scale(stream, NULL, 0);
  assert(scale_equals(scale, cohort_get_scale(cohort)));
  scale_destroy(scale);
  fclose(stream);
  cohort_destroy(cohort);
}

static void test_write_errors(void) {
  Cohort* cohort = read_file("valid/grades.csv");
  FILE* input = fopen("/dev/null", "r"); /* not opened for writing */
  assert(csv_write_cohort(cohort, input, true) == NULL);
  assert(csv_write_scale(cohort_get_scale(cohort), input) == NULL);
  fclose(input);
  /* a full device */
  FILE* full = fopen("/dev/full", "w");
  if (full != NULL) {
    assert(csv_write_cohort(cohort, full, true) == NULL);
    fclose(full);
  }
  cohort_destroy(cohort);
}

int main(void) {
  test_write_with_averages();
  test_write_without_averages_is_identity();
  test_round_trip();
  test_write_scale();
  test_write_errors();
  return EXIT_SUCCESS;
}
