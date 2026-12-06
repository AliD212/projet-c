/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Checks that the violation of a precondition stops the program (`assert`).
 * Each call is made in a child process. When the library is built without
 * assertions (release mode), the test is skipped (exit status 77).
 */

#define _POSIX_C_SOURCE 200809L

#include <math.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "grades/cohort.h"
#include "grades/histogram.h"
#include "grades/scale.h"
#include "grades/student.h"
#include "grades/text-buffer.h"

#define SKIP 77

#ifdef EXPECT_ASSERTS
static int failures = 0;

/** Runs `action` in a child process, tells if the child was aborted. */
static bool aborts(void (*action)(void)) {
  fflush(NULL);
  pid_t child = fork();
  if (child == 0) {
    freopen("/dev/null", "w", stderr);
    action();
    _exit(0);
  }
  int status;
  waitpid(child, &status, 0);
  return WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT;
}

static const char* const labels[] = {"A", "B"};
static const double coefficients[] = {1, 2};

static void ok(void) {
  Scale* scale = scale_create_full(2, labels, coefficients, 2);
  Student* student = student_create("1", 2);
  student_set_grade(student, 1, 20);
  scale_destroy(scale);
  student_destroy(student);
}
static void zero_count(void) { scale_create_full(0, labels, coefficients, 2); }
static void zero_coefficient(void) {
  const double bad[] = {1, 0};
  scale_create_full(2, labels, bad, 2);
}
static void negative_coefficient(void) {
  const double bad[] = {-1, 2};
  scale_create_full(2, labels, bad, 2);
}
static void infinite_coefficient(void) {
  const double bad[] = {1, INFINITY};
  scale_create_full(2, labels, bad, 2);
}
static void zero_max_weight(void) {
  scale_create_full(2, labels, coefficients, 0);
}
static void nan_max_weight(void) {
  scale_create_full(2, labels, coefficients, NAN);
}
static void label_with_comma(void) {
  const char* bad[] = {"A,B", "C"};
  scale_create_full(2, bad, coefficients, 2);
}
static void null_label(void) {
  const char* bad[] = {"A", NULL};
  scale_create_full(2, bad, coefficients, 2);
}
static void scale_index(void) {
  Scale* scale = scale_create_full(2, labels, coefficients, 2);
  scale_get_label(scale, 2);
}
static void scale_set_bad_coefficient(void) {
  Scale* scale = scale_create_full(2, labels, coefficients, 2);
  scale_set_coefficient(scale, 0, -2);
}
static void student_index(void) {
  Student* student = student_create("1", 2);
  student_get_grade(student, 2);
}
static void student_invalid_grade(void) {
  Student* student = student_create("1", 2);
  student_set_grade(student, 0, 20.5);
}
static void student_invalid_initial_grade(void) {
  const double bad[] = {1, 21};
  student_create_full("1", 2, bad);
}
static void student_null_id(void) { student_create(NULL, 2); }
static void average_incompatible(void) {
  Scale* scale = scale_create_full(2, labels, coefficients, 2);
  Student* student = student_create("1", 3);
  student_average(student, scale);
}
static void by_label_incompatible(void) {
  Scale* scale = scale_create_full(2, labels, coefficients, 2);
  Student* student = student_create("1", 3);
  student_get_grade_by_label(student, scale, "A", NULL);
}
static void cohort_add_incompatible(void) {
  Scale* scale = scale_create_full(2, labels, coefficients, 2);
  Cohort* cohort = cohort_create(scale);
  Student* student = student_create("1", 3);
  cohort_add(cohort, student);
}
static void cohort_index(void) {
  Cohort* cohort = cohort_create_default();
  cohort_get_student(cohort, 0);
}
static void cohort_scale_size(void) {
  Cohort* cohort = cohort_create_default();
  Scale* scale = scale_create_full(2, labels, coefficients, 2);
  cohort_set_scale(cohort, scale);
}
static void histogram_bad_interval(void) { histogram_create(5, 5, 3); }
static void histogram_no_class(void) { histogram_create(0, 20, 0); }
static void histogram_index(void) {
  Histogram* histogram = histogram_create(0, 20, 3);
  histogram_get_frequency(histogram, 3);
}
static void text_buffer_null(void) { text_buffer_append(NULL, "x"); }
static void null_scale(void) { scale_get_count(NULL); }

#endif  // EXPECT_ASSERTS

int main(void) {
#ifdef EXPECT_ASSERTS
  struct {
    const char* name;
    void (*action)(void);
  } cases[] = {
      {"zero_count", zero_count},
      {"zero_coefficient", zero_coefficient},
      {"negative_coefficient", negative_coefficient},
      {"infinite_coefficient", infinite_coefficient},
      {"zero_max_weight", zero_max_weight},
      {"nan_max_weight", nan_max_weight},
      {"label_with_comma", label_with_comma},
      {"null_label", null_label},
      {"scale_index", scale_index},
      {"scale_set_bad_coefficient", scale_set_bad_coefficient},
      {"student_index", student_index},
      {"student_invalid_grade", student_invalid_grade},
      {"student_invalid_initial_grade", student_invalid_initial_grade},
      {"student_null_id", student_null_id},
      {"average_incompatible", average_incompatible},
      {"by_label_incompatible", by_label_incompatible},
      {"cohort_add_incompatible", cohort_add_incompatible},
      {"cohort_index", cohort_index},
      {"cohort_scale_size", cohort_scale_size},
      {"histogram_bad_interval", histogram_bad_interval},
      {"histogram_no_class", histogram_no_class},
      {"histogram_index", histogram_index},
      {"text_buffer_null", text_buffer_null},
      {"null_scale", null_scale},
  };
  if (aborts(ok)) {
    fprintf(stderr, "a valid call was aborted\n");
    return EXIT_FAILURE;
  }
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    if (!aborts(cases[i].action)) {
      fprintf(stderr, "%s: the precondition is not checked\n", cases[i].name);
      failures++;
    }
  }
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
#else
  fprintf(stderr, "assertions are disabled: test skipped\n");
  return SKIP;
#endif
}
