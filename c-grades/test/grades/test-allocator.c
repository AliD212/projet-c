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

#include "grades/grades.h"
#include "grades/scale.h"

#include "test-support.inc"

int main(void) {
  /* the default allocator is the standard one */
  assert(grades_malloc == malloc);
  assert(grades_realloc == realloc);
  assert(grades_free == free);

  /* grades_strdup copies and uses the replaceable allocator */
  counting_start(-1);
  char* copy = grades_strdup("hello");
  assert(copy != NULL);
  assert(strcmp(copy, "hello") == 0);
  assert(allocations == 1);
  grades_free(copy);
  assert(counting_outstanding() == 0);
  copy = grades_strdup("");
  assert(copy != NULL && copy[0] == '\0');
  grades_free(copy);

  /* a failing allocation is reported */
  counting_start(0);
  assert(grades_strdup("hello") == NULL);
  assert(failure_happened);
  assert(counting_outstanding() == 0);

  /* the library really goes through the replaceable functions: this is the
     test of exercise 23 applied to the scale */
  counting_start(-1);
  Scale* scale = scale_create_default();
  assert(scale != NULL);
  assert(allocations > 0);
  scale_destroy(scale);
  assert(counting_outstanding() == 0);
  counting_stop();
  assert(grades_malloc == malloc);
  return EXIT_SUCCESS;
}
