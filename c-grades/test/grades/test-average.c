/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Averages checked against values computed by hand.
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

#define CLOSE(a, b) (fabs((a) - (b)) < 1e-9)

static const char* const labels[] = {"CC1", "CC2", "Exam", "Project"};
static const double coefficients[] = {1, 1.5, 3, 2.5};

/** Average of the grades with the scale of the subject (C = max_weight). */
static double average_of(const double grades[4], double max_weight) {
  Scale* scale = scale_create_full(4, labels, coefficients, max_weight);
  Student* student = student_create_full("1", 4, grades);
  double average = student_average(student, scale);
  student_destroy(student);
  scale_destroy(scale);
  return average;
}

static void test_example_of_the_subject(void) {
  const double grades[] = {12, 8, 14.5, 16};
  /* (2.5 * 16 + 3 * 14.5 + 0.5 * 12) / 6 */
  assert(CLOSE(average_of(grades, 6), 89.5 / 6));
  Scale* scale = scale_create_full(4, labels, coefficients, 6);
  Student* student = student_create_full("21000001", 4, grades);
  double weights[4];
  assert(student_get_weights(student, scale, weights) == weights);
  assert(CLOSE(weights[0], 0.5));
  assert(CLOSE(weights[1], 0));
  assert(CLOSE(weights[2], 3));
  assert(CLOSE(weights[3], 2.5));
  student_init();
  assert(strcmp(student_to_string_kept(student, scale),
                "Student(21000001): CC1=12.00(0.50) Exam=14.50(3.00) "
                "Project=16.00(2.50) -> 14.92") == 0);
  student_finish();
  student_destroy(student);
  scale_destroy(scale);
}

static void test_other_students_of_the_subject(void) {
  const double second[] = {9.5, 11, 7, 13.25};
  assert(CLOSE(average_of(second, 6), 66.125 / 6)); /* 11.02 */
  const double third[] = {15, STUDENT_ABSENT, 18, 10};
  assert(CLOSE(average_of(third, 6), 89.0 / 6)); /* 14.83 */
}

static void test_max_weight_above_the_total(void) {
  const double grades[] = {12, 8, 14.5, 16};
  /* every grade is taken with its coefficient: total weight 8 */
  double expected = (1 * 12 + 1.5 * 8 + 3 * 14.5 + 2.5 * 16) / 8;
  assert(CLOSE(average_of(grades, 8), expected));
  assert(CLOSE(average_of(grades, 8.0001), expected));
  assert(CLOSE(average_of(grades, 100), expected));
}

static void test_max_weight_below_the_smallest_coefficient(void) {
  const double grades[] = {12, 8, 14.5, 16};
  /* only the best grade counts, with the weight 0.25 */
  assert(CLOSE(average_of(grades, 0.25), 16));
  const double grades2[] = {20, 0, 0, 0};
  assert(CLOSE(average_of(grades2, 0.25), 20));
  const double grades3[] = {0, 0, 0, 0};
  assert(CLOSE(average_of(grades3, 0.25), 0));
}

static void test_max_weight_equal_to_an_exact_sum(void) {
  const double grades[] = {12, 8, 14.5, 16};
  /* 16 (2.5) + 14.5 (3) = 5.5: the sum is reached exactly, 12 is discarded */
  assert(CLOSE(average_of(grades, 5.5), (2.5 * 16 + 3 * 14.5) / 5.5));
  /* 16 (2.5) alone */
  assert(CLOSE(average_of(grades, 2.5), 16));
  /* 16, 14.5, 12 (1): 6.5 exactly */
  assert(CLOSE(average_of(grades, 6.5), (2.5 * 16 + 3 * 14.5 + 1 * 12) / 6.5));
  /* all the grades: 8 */
  assert(CLOSE(average_of(grades, 8),
               (2.5 * 16 + 3 * 14.5 + 1 * 12 + 1.5 * 8) / 8));
}

static void test_ties(void) {
  /* equal grades: the lowest index comes first, so CC1 (1) then CC2 (1.5) are
     kept and Exam (3) gets the remaining 0.5 when C = 3 */
  const double grades[] = {10, 10, 10, 10};
  Scale* scale = scale_create_full(4, labels, coefficients, 3);
  Student* student = student_create_full("1", 4, grades);
  double weights[4];
  student_get_weights(student, scale, weights);
  assert(CLOSE(weights[0], 1));
  assert(CLOSE(weights[1], 1.5));
  assert(CLOSE(weights[2], 0.5));
  assert(CLOSE(weights[3], 0));
  assert(CLOSE(student_average(student, scale), 10));
  /* the tie breaks between grades 12, 12, 8, 12 */
  const double grades2[] = {12, 12, 8, 12};
  Student* other = student_create_full("2", 4, grades2);
  student_get_weights(other, scale, weights);
  assert(CLOSE(weights[0], 1));   /* first 12 */
  assert(CLOSE(weights[1], 1.5)); /* second 12 */
  assert(CLOSE(weights[2], 0));
  assert(CLOSE(weights[3], 0.5)); /* third 12, reduced coefficient */
  student_destroy(other);
  student_destroy(student);
  scale_destroy(scale);
}

static void test_absent_grades(void) {
  /* an absent grade counts as 0 */
  const double grades[] = {STUDENT_ABSENT, STUDENT_ABSENT, STUDENT_ABSENT,
                           STUDENT_ABSENT};
  assert(CLOSE(average_of(grades, 6), 0));
  const double some[] = {STUDENT_ABSENT, 10, STUDENT_ABSENT, STUDENT_ABSENT};
  /* 10 (1.5) then three 0 by index: CC1 (1), Exam (3) reduced to 0.5 */
  assert(CLOSE(average_of(some, 6), 15.0 / 6));
  /* a grade 0 and an absent grade are equivalent */
  const double zeros[] = {0, 10, 0, 0};
  assert(CLOSE(average_of(some, 6), average_of(zeros, 6)));
}

static void test_decimals(void) {
  const char* l[] = {"A", "B", "C"};
  const double c[] = {0.1, 0.2, 0.3};
  Scale* scale = scale_create_full(3, l, c, 0.3);
  /* 0.1 + 0.2 reaches 0.3 (up to rounding errors): C is not exceeded */
  const double grades[] = {10, 20, 5};
  Student* student = student_create_full("1", 3, grades);
  double weights[3];
  student_get_weights(student, scale, weights);
  assert(CLOSE(weights[0], 0.1));
  assert(CLOSE(weights[1], 0.2));
  assert(CLOSE(weights[2], 0));
  assert(CLOSE(student_average(student, scale), (0.1 * 10 + 0.2 * 20) / 0.3));
  student_destroy(student);
  scale_destroy(scale);
}

static void test_single_grade_and_final_evaluation(void) {
  const char* l[] = {"Only"};
  const double c[] = {2};
  Scale* scale = scale_create_full(1, l, c, 1);
  Student* student = student_create_full("1", 1, (double[]){13.75});
  assert(CLOSE(student_average(student, scale), 13.75));
  student_destroy(student);
  scale_destroy(scale);
  /* the scale of the final evaluation: the best grades worth 10 out of 15 */
  scale = scale_create_default();
  const double grades[] = {20, 12, 14.5, 9, 15.25};
  student = student_create_full("1", 5, grades);
  /* sorted: 20 (1), 15.25 (5), 14.5 (2), 12 (2), 9 (5): 1 + 5 + 2 + 2 = 10 */
  assert(CLOSE(student_average(student, scale),
               (20 + 5 * 15.25 + 2 * 14.5 + 2 * 12) / 10));
  student_destroy(student);
  scale_destroy(scale);
}

int main(void) {
  test_example_of_the_subject();
  test_other_students_of_the_subject();
  test_max_weight_above_the_total();
  test_max_weight_below_the_smallest_coefficient();
  test_max_weight_equal_to_an_exact_sum();
  test_ties();
  test_absent_grades();
  test_decimals();
  test_single_grade_and_final_evaluation();
  return EXIT_SUCCESS;
}
