/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/scale.h"

static const char* const labels[] = {"CC1", "CC2", "Exam", "Project"};
static const double coefficients[] = {1, 1.5, 3, 2.5};

static Scale* make_scale(void) {
  Scale* scale = scale_create_full(4, labels, coefficients, 6);
  assert(scale != NULL);
  return scale;
}

static void test_create_and_get(void) {
  scale_init();
  Scale* scale = make_scale();
  assert(scale_get_count(scale) == 4);
  for (size_t i = 0; i < 4; i++) {
    assert(strcmp(scale_get_label(scale, i), labels[i]) == 0);
    assert(scale_get_coefficient(scale, i) == coefficients[i]);
  }
  assert(scale_get_max_weight(scale) == 6);
  assert(scale_get_total_weight(scale) == 8);
  /* the labels are copied */
  assert(scale_get_label(scale, 0) != labels[0]);
  /* default content of the optional CSV cells */
  assert(strcmp(scale_get_student_label(scale), "student") == 0);
  assert(strcmp(scale_get_coefficient_label(scale), "coefficient") == 0);
  assert(strcmp(scale_get_average_label(scale), "average") == 0);
  scale_destroy(scale);
  scale_destroy(NULL);
  scale_finish();
}

static void test_default(void) {
  Scale* scale = scale_create_default();
  assert(scale != NULL);
  assert(scale_get_count(scale) == 5);
  assert(strcmp(scale_get_label(scale, 0), "presence") == 0);
  assert(strcmp(scale_get_label(scale, 1), "cc1") == 0);
  assert(strcmp(scale_get_label(scale, 2), "cc2") == 0);
  assert(strcmp(scale_get_label(scale, 3), "exam") == 0);
  assert(strcmp(scale_get_label(scale, 4), "project") == 0);
  assert(scale_get_coefficient(scale, 0) == 1);
  assert(scale_get_coefficient(scale, 1) == 2);
  assert(scale_get_coefficient(scale, 2) == 2);
  assert(scale_get_coefficient(scale, 3) == 5);
  assert(scale_get_coefficient(scale, 4) == 5);
  assert(scale_get_max_weight(scale) == 10);
  assert(scale_get_total_weight(scale) == 15);
  scale_destroy(scale);
}

static void test_fill_full(void) {
  Scale* scale = scale_create_default();
  const char* one[] = {"Only"};
  const double coefficient[] = {0.25};
  /* the previous content is replaced */
  assert(scale_fill_full(scale, 1, one, coefficient, 2.75) == scale);
  assert(scale_get_count(scale) == 1);
  assert(strcmp(scale_get_label(scale, 0), "Only") == 0);
  assert(scale_get_coefficient(scale, 0) == 0.25);
  assert(scale_get_max_weight(scale) == 2.75);
  scale_destroy(scale);
}

static void test_labels(void) {
  assert(scale_is_valid_label(""));
  assert(scale_is_valid_label("Exam 1"));
  assert(!scale_is_valid_label("a,b"));
  assert(!scale_is_valid_label("a\nb"));
  assert(!scale_is_valid_label("a\rb"));
  Scale* scale = make_scale();
  size_t index = 99;
  assert(scale_find_label(scale, "Exam", &index));
  assert(index == 2);
  assert(scale_find_label(scale, "CC1", NULL));
  assert(!scale_find_label(scale, "exam", &index)); /* case sensitive */
  assert(index == 2);                               /* unchanged */
  assert(!scale_find_label(scale, "", &index));
  /* the first label wins when there are duplicates */
  const char* twice[] = {"A", "B", "A"};
  const double c[] = {1, 1, 1};
  Scale* duplicated = scale_create_full(3, twice, c, 2);
  assert(scale_find_label(duplicated, "A", &index) && index == 0);
  scale_destroy(duplicated);
  scale_destroy(scale);
}

static void test_mutators(void) {
  Scale* scale = make_scale();
  assert(scale_set_label(scale, 1, "Test") == scale);
  assert(strcmp(scale_get_label(scale, 1), "Test") == 0);
  assert(strcmp(scale_get_label(scale, 0), "CC1") == 0);
  assert(scale_set_coefficient(scale, 3, 4.5) == scale);
  assert(scale_get_coefficient(scale, 3) == 4.5);
  assert(scale_get_total_weight(scale) == 10);
  assert(scale_set_max_weight(scale, 7.25) == scale);
  assert(scale_get_max_weight(scale) == 7.25);
  assert(scale_set_student_label(scale, "") == scale);
  assert(scale_set_coefficient_label(scale, "coef") == scale);
  assert(scale_set_average_label(scale, "mean") == scale);
  assert(strcmp(scale_get_student_label(scale), "") == 0);
  assert(strcmp(scale_get_coefficient_label(scale), "coef") == 0);
  assert(strcmp(scale_get_average_label(scale), "mean") == 0);
  scale_destroy(scale);
}

static void test_copy_clone_equals(void) {
  Scale* scale = make_scale();
  scale_set_average_label(scale, "");
  Scale* clone = scale_clone(scale);
  assert(clone != NULL && clone != scale);
  assert(scale_equals(scale, clone));
  assert(scale_get_label(clone, 0) != scale_get_label(scale, 0));
  /* the clone is independent */
  scale_set_label(clone, 0, "Changed");
  assert(!scale_equals(scale, clone));
  assert(strcmp(scale_get_label(scale, 0), "CC1") == 0);
  /* copy into a scale of another size */
  Scale* other = scale_create_default();
  assert(scale_copy(other, scale) == other);
  assert(scale_equals(other, scale));
  assert(scale_get_count(other) == 4);
  /* copy on itself */
  assert(scale_copy(other, other) == other);
  assert(scale_equals(other, scale));
  /* every field takes part in the comparison */
  scale_set_coefficient(other, 0, 9);
  assert(!scale_equals(other, scale));
  scale_copy(other, scale);
  scale_set_max_weight(other, 5);
  assert(!scale_equals(other, scale));
  scale_copy(other, scale);
  scale_set_student_label(other, "x");
  assert(!scale_equals(other, scale));
  scale_copy(other, scale);
  scale_set_coefficient_label(other, "x");
  assert(!scale_equals(other, scale));
  scale_copy(other, scale);
  scale_set_average_label(other, "x");
  assert(!scale_equals(other, scale));
  scale_destroy(other);
  scale_destroy(clone);
  scale_destroy(scale);
}

int main(void) {
  test_create_and_get();
  test_default();
  test_fill_full();
  test_labels();
  test_mutators();
  test_copy_clone_equals();
  return EXIT_SUCCESS;
}
