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

#include "grades/histogram.h"

static void test_create_and_get(void) {
  histogram_init();
  Histogram* histogram = histogram_create(0, 20, 10);
  assert(histogram != NULL);
  assert(histogram_get_min(histogram) == 0);
  assert(histogram_get_max(histogram) == 20);
  assert(histogram_get_classes(histogram) == 10);
  assert(histogram_get_total(histogram) == 0);
  assert(histogram_get_max_frequency(histogram) == 0);
  for (size_t i = 0; i < 10; i++) {
    assert(histogram_get_frequency(histogram, i) == 0);
    assert(histogram_get_lower_bound(histogram, i) == 2.0 * (double)i);
    assert(histogram_get_upper_bound(histogram, i) == 2.0 * (double)i + 2);
  }
  assert(histogram_get_upper_bound(histogram, 9) == 20); /* exactly max */
  histogram_destroy(histogram);
  histogram_destroy(NULL);
  histogram_finish();
}

static void test_classes_of_values(void) {
  Histogram* histogram = histogram_create(0, 20, 10);
  size_t index = 99;
  assert(histogram_find_class(histogram, 0, &index) && index == 0);
  assert(histogram_find_class(histogram, 1.999, &index) && index == 0);
  assert(histogram_find_class(histogram, 2, &index) && index == 1);
  assert(histogram_find_class(histogram, 6, &index) && index == 3);
  assert(histogram_find_class(histogram, 17.99, &index) && index == 8);
  assert(histogram_find_class(histogram, 18, &index) && index == 9);
  assert(histogram_find_class(histogram, 19.99, &index) && index == 9);
  assert(histogram_find_class(histogram, 20, &index) && index == 9); /* max */
  assert(histogram_find_class(histogram, 20, NULL));
  index = 99;
  assert(!histogram_find_class(histogram, -0.001, &index));
  assert(!histogram_find_class(histogram, 20.001, &index));
  assert(!histogram_find_class(histogram, NAN, &index));
  assert(!histogram_find_class(histogram, INFINITY, &index));
  assert(index == 99);
  histogram_destroy(histogram);
}

static void test_add_and_counts(void) {
  Histogram* histogram = histogram_create(0, 20, 4);
  const double values[] = {0, 4.99, 5, 10, 12, 14.9, 15, 20, 20};
  for (size_t i = 0; i < 9; i++) {
    assert(histogram_add(histogram, values[i]));
  }
  assert(!histogram_add(histogram, 21));
  assert(!histogram_add(histogram, -1));
  assert(!histogram_add(histogram, NAN));
  assert(histogram_get_total(histogram) == 9);
  assert(histogram_get_frequency(histogram, 0) == 2); /* 0, 4.99 */
  assert(histogram_get_frequency(histogram, 1) == 1); /* 5 */
  assert(histogram_get_frequency(histogram, 2) == 3); /* 10, 12, 14.9 */
  assert(histogram_get_frequency(histogram, 3) == 3); /* 15, 20, 20 */
  assert(histogram_get_max_frequency(histogram) == 3);
  histogram_destroy(histogram);
}

static void test_create_full(void) {
  const double values[] = {0, 1, 2, 3, 19, 20, 25, -3};
  Histogram* histogram = histogram_create_full(values, 8, 0, 20, 2);
  assert(histogram != NULL);
  assert(histogram_get_total(histogram) == 6); /* 25 and -3 are ignored */
  assert(histogram_get_frequency(histogram, 0) == 4);
  assert(histogram_get_frequency(histogram, 1) == 2);
  histogram_destroy(histogram);
  histogram = histogram_create_full(NULL, 0, 0, 20, 5);
  assert(histogram != NULL && histogram_get_total(histogram) == 0);
  histogram_destroy(histogram);
}

static void test_other_intervals(void) {
  /* negative and decimal bounds, one class */
  Histogram* histogram = histogram_create(-1.5, 1.5, 3);
  assert(histogram_add(histogram, -1.5));
  assert(histogram_add(histogram, -0.5)); /* class 1 */
  assert(histogram_add(histogram, 0.49));
  assert(histogram_add(histogram, 1.5));
  assert(histogram_get_frequency(histogram, 0) == 1);
  assert(histogram_get_frequency(histogram, 1) == 2);
  assert(histogram_get_frequency(histogram, 2) == 1);
  histogram_destroy(histogram);
  histogram = histogram_create(0, 20, 1);
  assert(histogram_add(histogram, 0) && histogram_add(histogram, 20));
  assert(histogram_get_frequency(histogram, 0) == 2);
  histogram_destroy(histogram);
  /* the values at the limits of a class are counted in the same class as
     the exact computation gives, for many classes */
  for (size_t classes = 1; classes <= 40; classes++) {
    histogram = histogram_create(0, 20, classes);
    for (size_t i = 0; i < classes; i++) {
      double lower = histogram_get_lower_bound(histogram, i);
      size_t found;
      assert(histogram_find_class(histogram, lower, &found));
      assert(found == i || (found + 1 == i && lower < 20));
    }
    histogram_destroy(histogram);
  }
}

static void test_copy_clone_equals_string(void) {
  histogram_init();
  Histogram* histogram =
      histogram_create_full((double[]){0, 5, 5, 20}, 4, 0, 20, 4);
  assert(strcmp(histogram_to_string(histogram),
                "Histogram[0, 20] 4 classes, 4 values: 1 2 0 1") == 0);
  Histogram* clone = histogram_clone(histogram);
  assert(clone != NULL && clone != histogram);
  assert(histogram_equals(histogram, clone));
  histogram_add(clone, 10);
  assert(!histogram_equals(histogram, clone));
  assert(histogram_get_total(histogram) == 4);
  Histogram* other = histogram_create(0, 1, 2);
  assert(histogram_copy(other, histogram) == other);
  assert(histogram_equals(other, histogram));
  assert(histogram_get_classes(other) == 4);
  assert(histogram_copy(other, other) == other);
  assert(histogram_equals(other, histogram));
  Histogram* different = histogram_create(0, 21, 4);
  assert(!histogram_equals(different, histogram));
  histogram_destroy(different);
  assert(histogram_fill_full(other, 1, 3, 6) == other);
  assert(histogram_get_classes(other) == 6 && histogram_get_total(other) == 0);
  histogram_destroy(other);
  histogram_destroy(clone);
  histogram_destroy(histogram);
  histogram_finish();
}

int main(void) {
  test_create_and_get();
  test_classes_of_values();
  test_add_and_counts();
  test_create_full();
  test_other_intervals();
  test_copy_clone_equals_string();
  return EXIT_SUCCESS;
}
