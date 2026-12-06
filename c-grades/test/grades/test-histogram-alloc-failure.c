/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include <stdint.h>
#include <stdlib.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/histogram.h"

#include "test-support.inc"

int main(void) {
  const double values[] = {1, 2, 3};
  for (int64_t fail = 0;; fail++) {
    counting_start(fail);
    Histogram* a = histogram_create(0, 20, 5);
    Histogram* b = histogram_create_full(values, 3, 0, 20, 5);
    Histogram* c = b == NULL ? NULL : histogram_clone(b);
    histogram_destroy(c);
    histogram_destroy(b);
    histogram_destroy(a);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    assert(outstanding == 0);
    if (!failure_happened) {
      assert(a != NULL && b != NULL && c != NULL);
      break;
    }
  }
  /* copy and fill leave the destination unchanged on failure */
  Histogram* source = histogram_create_full(values, 3, 0, 20, 5);
  Histogram* dest = histogram_create(0, 1, 2);
  Histogram* backup = histogram_clone(dest);
  counting_start(0);
  assert(histogram_copy(dest, source) == NULL);
  counting_start(0);
  assert(histogram_fill_full(dest, 0, 5, 3) == NULL);
  counting_stop();
  assert(histogram_equals(dest, backup));
  /* to_string */
  histogram_init();
  counting_start(0);
  assert(histogram_to_string(source) == NULL);
  counting_stop();
  for (int64_t fail = 0; fail < 4; fail++) {
    counting_start(fail);
    (void)histogram_to_string(source);
    counting_stop();
  }
  histogram_finish();
  histogram_destroy(backup);
  histogram_destroy(dest);
  histogram_destroy(source);
  return EXIT_SUCCESS;
}
