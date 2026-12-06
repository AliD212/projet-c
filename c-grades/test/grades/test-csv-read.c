/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include <math.h>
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

static Cohort* read_file(const char* name) {
  FILE* stream = open_data(name);
  char error[256];
  Cohort* cohort = csv_read_cohort(stream, error, sizeof(error));
  if (cohort == NULL) {
    fprintf(stderr, "%s: %s\n", name, error);
  }
  fclose(stream);
  assert(cohort != NULL);
  return cohort;
}

static Cohort* read_text(const char* text) {
  FILE* stream = tmpfile();
  fputs(text, stream);
  rewind(stream);
  Cohort* cohort = csv_read_cohort(stream, NULL, 0);
  fclose(stream);
  return cohort;
}

static void test_subject_example(void) {
  Cohort* cohort = read_file("valid/grades.csv");
  const Scale* scale = cohort_get_scale(cohort);
  assert(scale_get_count(scale) == 4);
  assert(strcmp(scale_get_label(scale, 0), "CC1") == 0);
  assert(strcmp(scale_get_label(scale, 3), "Project") == 0);
  assert(scale_get_coefficient(scale, 0) == 1);
  assert(scale_get_coefficient(scale, 1) == 1.5);
  assert(scale_get_coefficient(scale, 2) == 3);
  assert(scale_get_coefficient(scale, 3) == 2.5);
  assert(scale_get_max_weight(scale) == 6);
  assert(strcmp(scale_get_student_label(scale), "student") == 0);
  assert(strcmp(scale_get_coefficient_label(scale), "coefficient") == 0);
  assert(strcmp(scale_get_average_label(scale), "average") == 0);
  assert(cohort_get_count(cohort) == 3);
  const Student* third = cohort_get_student(cohort, 2);
  assert(strcmp(student_get_id(third), "21000003") == 0);
  assert(student_get_grade(third, 0) == 15);
  assert(!student_is_present(third, 1)); /* empty cell: absent */
  assert(student_get_grade(third, 2) == 18);
  const Student* second = cohort_get_student(cohort, 1);
  assert(student_get_grade(second, 3) == 13.25);
  cohort_destroy(cohort);
}

static void test_optional_cells_and_formats(void) {
  Cohort* cohort = read_file("valid/optional-cells.csv");
  const Scale* scale = cohort_get_scale(cohort);
  assert(strcmp(scale_get_student_label(scale), "") == 0);
  assert(strcmp(scale_get_coefficient_label(scale), "") == 0);
  assert(strcmp(scale_get_average_label(scale), "") == 0);
  cohort_destroy(cohort);
  /* line endings: CRLF and no end of line at the end of the file */
  Cohort* crlf = read_file("valid/crlf.csv");
  Cohort* lf = read_file("valid/grades.csv");
  assert(cohort_get_count(crlf) == 2);
  assert(scale_get_max_weight(cohort_get_scale(crlf)) == 6);
  assert(strcmp(scale_get_average_label(cohort_get_scale(crlf)), "average") ==
         0);
  assert(
      student_equals(cohort_get_student(crlf, 0), cohort_get_student(lf, 0)));
  cohort_destroy(crlf);
  cohort_destroy(lf);
  cohort = read_file("valid/no-trailing-newline.csv");
  assert(cohort_get_count(cohort) == 1);
  cohort_destroy(cohort);
  /* student numbers are kept as written */
  cohort = read_file("valid/leading-zeros.csv");
  assert(strcmp(student_get_id(cohort_get_student(cohort, 0)), "00012345") ==
         0);
  cohort_destroy(cohort);
}

static void test_special_files(void) {
  Cohort* cohort = read_file("valid/empty-students.csv");
  assert(cohort_get_count(cohort) == 0);
  cohort_destroy(cohort);
  cohort = read_file("valid/one-grade.csv");
  assert(scale_get_count(cohort_get_scale(cohort)) == 1);
  assert(cohort_get_count(cohort) == 3);
  assert(!student_is_present(cohort_get_student(cohort, 1), 0));
  cohort_destroy(cohort);
  cohort = read_file("valid/many-columns.csv");
  assert(scale_get_count(cohort_get_scale(cohort)) == 12);
  assert(cohort_get_count(cohort) == 5);
  assert(scale_get_max_weight(cohort_get_scale(cohort)) == 15);
  cohort_destroy(cohort);
  cohort = read_file("valid/extremes.csv");
  const Student* student = cohort_get_student(cohort, 2);
  assert(student_get_grade(student, 0) == 20);                  /* "20.0" */
  assert(student_get_grade(student, 1) == 0);                   /* "0.0" */
  assert(student_get_grade(student, 2) == 7);                   /* "+7" */
  assert(student_get_grade(student, 3) == 10);                  /* "1e1" */
  assert(student_is_present(cohort_get_student(cohort, 0), 0)); /* "0" */
  cohort_destroy(cohort);
  cohort = read_file("valid/decimals.csv");
  assert(scale_get_coefficient(cohort_get_scale(cohort), 3) == 2.25);
  assert(scale_get_max_weight(cohort_get_scale(cohort)) == 0.3);
  assert(student_get_grade(cohort_get_student(cohort, 0), 3) == 10.125);
  cohort_destroy(cohort);
}

static void test_tolerances(void) {
  /* spaces around numbers, empty lines, empty student number */
  Cohort* cohort =
      read_text("s,A,B,m\ncoef, 1 ,2.5 , 3\n\n 1 , 10 ,\t,\n\n,20,15,\n\n");
  assert(cohort != NULL);
  assert(cohort_get_count(cohort) == 2);
  assert(scale_get_coefficient(cohort_get_scale(cohort), 1) == 2.5);
  assert(!student_is_present(cohort_get_student(cohort, 0), 1)); /* blank */
  assert(strcmp(student_get_id(cohort_get_student(cohort, 1)), "") == 0);
  assert(student_get_grade(cohort_get_student(cohort, 0), 0) == 10);
  cohort_destroy(cohort);
  /* the last cell is ignored when reading, even if it is filled */
  cohort = read_text("s,A,m\nc,1,5\n1,10,whatever\n");
  assert(cohort != NULL &&
         student_get_grade(cohort_get_student(cohort, 0), 0) == 10);
  cohort_destroy(cohort);
}

static void test_read_scale(void) {
  FILE* stream = open_data("valid/grades.csv");
  Scale* scale = csv_read_scale(stream, NULL, 0);
  assert(scale != NULL);
  assert(scale_get_count(scale) == 4);
  assert(scale_get_max_weight(scale) == 6);
  fclose(stream);
  scale_destroy(scale);
  /* the students lines are not needed */
  stream = open_data("invalid/grade-above-20.csv");
  scale = csv_read_scale(stream, NULL, 0);
  assert(scale != NULL);
  fclose(stream);
  scale_destroy(scale);
  stream = open_data("invalid/only-header.csv");
  assert(csv_read_scale(stream, NULL, 0) == NULL);
  fclose(stream);
}

/** A read error of the stream is reported. */
static void test_stream_error(void) {
  FILE* stream = fopen("/dev/null", "w");
  char error[100];
  assert(csv_read_cohort(stream, error, sizeof(error)) == NULL);
  assert(strstr(error, "read error") != NULL);
  fclose(stream);
}

int main(void) {
  test_subject_example();
  test_optional_cells_and_formats();
  test_special_files();
  test_tolerances();
  test_read_scale();
  test_stream_error();
  return EXIT_SUCCESS;
}
