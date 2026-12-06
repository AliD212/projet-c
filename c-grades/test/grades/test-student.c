/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/scale.h"
#include "grades/student.h"

static const char* const labels[] = {"CC1", "CC2", "Exam", "Project"};
static const double coefficients[] = {1, 1.5, 3, 2.5};

static void test_create_and_get(void) {
  const double grades[] = {12, STUDENT_ABSENT, 14.5, 0};
  Student* student = student_create_full("21000001", 4, grades);
  assert(student != NULL);
  assert(strcmp(student_get_id(student), "21000001") == 0);
  assert(student_get_count(student) == 4);
  assert(student_get_grade(student, 0) == 12);
  assert(student_get_grade(student, 1) == 0); /* absent counts as 0 */
  assert(student_get_grade(student, 2) == 14.5);
  assert(student_get_grade(student, 3) == 0);
  assert(student_is_present(student, 0));
  assert(!student_is_present(student, 1)); /* absent... */
  assert(student_is_present(student, 3));  /* ...unlike a real 0 */
  student_destroy(student);
  student_destroy(NULL);
  /* the array is copied */
  double mutable_grades[] = {1, 2};
  student = student_create_full("x", 2, mutable_grades);
  mutable_grades[0] = 20;
  assert(student_get_grade(student, 0) == 1);
  student_destroy(student);
}

static void test_create_all_absent(void) {
  Student* student = student_create("42", 3);
  assert(student != NULL);
  assert(student_get_count(student) == 3);
  for (size_t i = 0; i < 3; i++) {
    assert(!student_is_present(student, i));
    assert(student_get_grade(student, i) == 0);
  }
  student_destroy(student);
  /* a student without grade is possible */
  student = student_create("empty", 0);
  assert(student != NULL && student_get_count(student) == 0);
  student_destroy(student);
  student = student_create_full("empty", 0, NULL);
  assert(student != NULL && student_get_count(student) == 0);
  student_destroy(student);
  student = student_create("", 1); /* an empty number is accepted */
  assert(strcmp(student_get_id(student), "") == 0);
  student_destroy(student);
}

static void test_fill_full(void) {
  Student* student = student_create("1", 3);
  const double grades[] = {10, 20};
  assert(student_fill_full(student, "2", 2, grades) == student);
  assert(strcmp(student_get_id(student), "2") == 0);
  assert(student_get_count(student) == 2);
  assert(student_get_grade(student, 1) == 20);
  student_destroy(student);
}

static void test_valid_grade(void) {
  assert(student_is_valid_grade(0));
  assert(student_is_valid_grade(20));
  assert(student_is_valid_grade(13.75));
  assert(!student_is_valid_grade(-0.01));
  assert(!student_is_valid_grade(20.01));
  assert(!student_is_valid_grade(NAN));
  assert(!student_is_valid_grade(INFINITY));
  assert(!student_is_valid_grade(-INFINITY));
}

static void test_mutators(void) {
  Student* student = student_create("1", 3);
  assert(student_set_grade(student, 1, 13.75) == student);
  assert(student_is_present(student, 1));
  assert(student_get_grade(student, 1) == 13.75);
  assert(!student_is_present(student, 0));
  assert(student_set_grade(student, 1, 0) == student);
  assert(student_is_present(student, 1)); /* a present 0 */
  assert(student_clear_grade(student, 1) == student);
  assert(!student_is_present(student, 1));
  assert(student_set_id(student, "2100000000000000000000") == student);
  assert(strcmp(student_get_id(student), "2100000000000000000000") == 0);
  student_destroy(student);
}

static void test_by_label(void) {
  Scale* scale = scale_create_full(4, labels, coefficients, 6);
  Student* student = student_create("1", 4);
  double grade = -1;
  assert(student_set_grade_by_label(student, scale, "Exam", 15.5) == student);
  assert(student_get_grade(student, 2) == 15.5);
  assert(student_get_grade_by_label(student, scale, "Exam", &grade));
  assert(grade == 15.5);
  assert(student_get_grade_by_label(student, scale, "CC1", &grade));
  assert(grade == 0); /* absent */
  assert(student_get_grade_by_label(student, scale, "CC1", NULL));
  grade = -1;
  assert(!student_get_grade_by_label(student, scale, "Unknown", &grade));
  assert(grade == -1);
  assert(student_set_grade_by_label(student, scale, "Unknown", 10) == NULL);
  student_destroy(student);
  scale_destroy(scale);
}

static void test_compatibility(void) {
  Scale* scale = scale_create_full(4, labels, coefficients, 6);
  Student* four = student_create("1", 4);
  Student* three = student_create("1", 3);
  Student* zero = student_create("1", 0);
  assert(student_is_compatible(four, scale));
  assert(!student_is_compatible(three, scale));
  assert(!student_is_compatible(zero, scale));
  student_set_grade(four, 0, 20);
  assert(student_is_compatible(four, scale));
  student_destroy(four);
  student_destroy(three);
  student_destroy(zero);
  scale_destroy(scale);
}

int main(void) {
  test_create_and_get();
  test_create_all_absent();
  test_fill_full();
  test_valid_grade();
  test_mutators();
  test_by_label();
  test_compatibility();
  return EXIT_SUCCESS;
}
