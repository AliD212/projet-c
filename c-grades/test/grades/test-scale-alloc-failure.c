/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Makes each allocation fail in turn and checks that the functions report the
 * failure, leave their arguments unchanged and leak nothing.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "grades/scale.h"

#include "test-support.inc"

static const char* const labels[] = {"CC1", "CC2", "Exam", "Project"};
static const double coefficients[] = {1, 1.5, 3, 2.5};

static void test_create(void) {
  for (int64_t fail = 0;; fail++) {
    counting_start(fail);
    Scale* scale = scale_create_full(4, labels, coefficients, 6);
    if (scale != NULL) {
      assert(scale_get_count(scale) == 4);
      scale_destroy(scale);
    }
    int64_t outstanding = counting_outstanding();
    counting_stop();
    assert(outstanding == 0);
    if (!failure_happened) {
      assert(scale != NULL);
      return;
    }
    assert(scale == NULL);
    assert(fail < 100);
  }
}

static void test_default_and_clone(void) {
  Scale* model = scale_create_default();
  for (int64_t fail = 0;; fail++) {
    counting_start(fail);
    Scale* scale = scale_create_default();
    Scale* clone = scale == NULL ? NULL : scale_clone(scale);
    scale_destroy(clone);
    scale_destroy(scale);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    assert(outstanding == 0);
    if (!failure_happened) {
      assert(clone != NULL);
      break;
    }
    assert(fail < 100);
  }
  for (int64_t fail = 0;; fail++) {
    counting_start(fail);
    Scale* clone = scale_clone(model);
    scale_destroy(clone);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    assert(outstanding == 0);
    if (!failure_happened) {
      break;
    }
    assert(clone == NULL);
  }
  scale_destroy(model);
}

/** On failure, the destination keeps its previous content. */
static void test_copy_and_fill(void) {
  Scale* source = scale_create_full(4, labels, coefficients, 6);
  for (int64_t fail = 0;; fail++) {
    Scale* dest = scale_create_default();
    Scale* backup = scale_clone(dest);
    counting_start(fail);
    Scale* result = scale_copy(dest, source);
    counting_stop();
    if (failure_happened) {
      assert(result == NULL);
      assert(scale_equals(dest, backup));
    } else {
      assert(result == dest);
      assert(scale_equals(dest, source));
    }
    scale_destroy(dest);
    scale_destroy(backup);
    if (!failure_happened) {
      break;
    }
  }
  for (int64_t fail = 0;; fail++) {
    Scale* dest = scale_create_default();
    Scale* backup = scale_clone(dest);
    counting_start(fail);
    Scale* result = scale_fill_full(dest, 4, labels, coefficients, 6);
    counting_stop();
    if (failure_happened) {
      assert(result == NULL);
      assert(scale_equals(dest, backup));
    } else {
      assert(result == dest);
    }
    scale_destroy(dest);
    scale_destroy(backup);
    if (!failure_happened) {
      break;
    }
  }
  scale_destroy(source);
}

static void test_setters(void) {
  Scale* scale = scale_create_default();
  Scale* backup = scale_clone(scale);
  counting_start(0);
  assert(scale_set_label(scale, 0, "x") == NULL);
  counting_start(0);
  assert(scale_set_student_label(scale, "x") == NULL);
  counting_start(0);
  assert(scale_set_coefficient_label(scale, "x") == NULL);
  counting_start(0);
  assert(scale_set_average_label(scale, "x") == NULL);
  counting_stop();
  assert(scale_equals(scale, backup));
  scale_destroy(backup);
  scale_destroy(scale);
}

static void test_to_string(void) {
  Scale* scale = scale_create_default();
  scale_init();
  counting_start(0);
  assert(scale_to_string(scale) == NULL);
  counting_stop();
  assert(scale_to_string(scale) != NULL);
  for (int64_t fail = 0; fail < 3; fail++) {
    counting_start(fail);
    (void)scale_to_string(scale);
    counting_stop();
  }
  scale_finish();
  scale_destroy(scale);
}

static void test_read(void) {
  Scale* source = scale_create_full(4, labels, coefficients, 6);
  FILE* stream = tmpfile();
  scale_fwrite(source, stream);
  for (int64_t fail = 0;; fail++) {
    rewind(stream);
    Scale* dest = scale_create_default();
    Scale* backup = scale_clone(dest);
    counting_start(fail);
    Scale* result = scale_fread(dest, stream);
    counting_stop();
    if (failure_happened) {
      assert(result == NULL);
      assert(scale_equals(dest, backup));
    } else {
      assert(result == dest && scale_equals(dest, source));
    }
    scale_destroy(dest);
    scale_destroy(backup);
    if (!failure_happened) {
      break;
    }
  }
  /* no leak when the reading itself fails midway, whatever the allocator */
  int64_t size = ftell(stream);
  for (int64_t length = 0; length < size; length += 7) {
    rewind(stream);
    char* content = malloc((size_t)size);
    assert(fread(content, 1, (size_t)size, stream) == (size_t)size);
    FILE* cut = tmpfile();
    fwrite(content, 1, (size_t)length, cut);
    rewind(cut);
    Scale* dest = scale_create_default();
    counting_start(-1);
    Scale* again = scale_fread(dest, cut);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    assert(again == NULL);
    assert(outstanding == 0);
    scale_destroy(dest);
    fclose(cut);
    free(content);
  }
  fclose(stream);
  scale_destroy(source);
}

int main(void) {
  test_create();
  test_default_and_clone();
  test_copy_and_fill();
  test_setters();
  test_to_string();
  test_read();
  return EXIT_SUCCESS;
}
