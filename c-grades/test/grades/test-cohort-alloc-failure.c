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

#include "grades/cohort.h"
#include "grades/scale.h"
#include "grades/student.h"

#include "test-support.inc"

/** A cohort of `count` students (built with the standard allocator). */
static Cohort* make_cohort(int count) {
  Cohort* cohort = cohort_create_default();
  for (int i = 0; i < count; i++) {
    char id[16];
    snprintf(id, sizeof(id), "%d", i);
    Student* student =
        student_create_full(id, 5, (double[]){1, 2, STUDENT_ABSENT, 4, 5});
    assert(cohort_add(cohort, student) != NULL);
    student_destroy(student);
  }
  return cohort;
}

static void test_create_add(void) {
  Student* student = student_create_full("s", 5, (double[]){1, 2, 3, 4, 5});
  for (int64_t fail = 0;; fail++) {
    counting_start(fail);
    Cohort* cohort = cohort_create_default();
    for (int i = 0; cohort != NULL && i < 20; i++) { /* forces a growth */
      Student* added = cohort_add(cohort, student);
      if (added == NULL) {
        assert(cohort_get_count(cohort) == (size_t)i);
        break;
      }
    }
    Cohort* clone = cohort == NULL ? NULL : cohort_clone(cohort);
    cohort_destroy(clone);
    cohort_destroy(cohort);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    assert(outstanding == 0);
    if (!failure_happened) {
      assert(clone != NULL);
      break;
    }
    assert(fail < 500);
  }
  student_destroy(student);
}

static void test_copy(void) {
  Cohort* source = make_cohort(20);
  for (int64_t fail = 0;; fail++) {
    Cohort* dest = make_cohort(2);
    Cohort* backup = cohort_clone(dest);
    counting_start(fail);
    Cohort* result = cohort_copy(dest, source);
    counting_stop();
    if (failure_happened) {
      assert(result == NULL && cohort_equals(dest, backup));
    } else {
      assert(result == dest && cohort_equals(dest, source));
    }
    cohort_destroy(dest);
    cohort_destroy(backup);
    if (!failure_happened) {
      break;
    }
    assert(fail < 500);
  }
  cohort_destroy(source);
}

static void test_set_scale(void) {
  Cohort* cohort = make_cohort(1);
  Scale* scale = scale_create_default();
  scale_set_max_weight(scale, 3);
  for (int64_t fail = 0;; fail++) {
    Cohort* backup = cohort_clone(cohort);
    counting_start(fail);
    Cohort* result = cohort_set_scale(cohort, scale);
    counting_stop();
    if (failure_happened) {
      assert(result == NULL && cohort_equals(cohort, backup));
    } else {
      assert(result == cohort);
    }
    cohort_destroy(backup);
    if (!failure_happened) {
      break;
    }
  }
  scale_destroy(scale);
  cohort_destroy(cohort);
}

static void test_to_string(void) {
  Cohort* cohort = make_cohort(3);
  cohort_init();
  counting_start(0);
  assert(cohort_to_string(cohort) == NULL);
  counting_stop();
  assert(cohort_to_string(cohort) != NULL);
  for (int64_t fail = 0; fail < 6; fail++) {
    counting_start(fail);
    (void)cohort_to_string(cohort);
    counting_stop();
  }
  cohort_finish();
  cohort_destroy(cohort);
}

static void test_read(void) {
  Cohort* source = make_cohort(12);
  FILE* stream = tmpfile();
  cohort_fwrite(source, stream);
  for (int64_t fail = 0;; fail++) {
    rewind(stream);
    Cohort* dest = make_cohort(1);
    Cohort* backup = cohort_clone(dest);
    counting_start(fail);
    Cohort* result = cohort_fread(dest, stream);
    counting_stop();
    if (failure_happened) {
      assert(result == NULL && cohort_equals(dest, backup));
    } else {
      assert(result == dest && cohort_equals(dest, source));
    }
    cohort_destroy(dest);
    cohort_destroy(backup);
    if (!failure_happened) {
      break;
    }
    assert(fail < 1000);
  }
  /* a truncated file leaks nothing */
  int64_t size = ftell(stream);
  char* content = malloc((size_t)size);
  rewind(stream);
  assert(fread(content, 1, (size_t)size, stream) == (size_t)size);
  for (int64_t length = 0; length < size; length += 11) {
    FILE* cut = tmpfile();
    fwrite(content, 1, (size_t)length, cut);
    rewind(cut);
    Cohort* dest = make_cohort(1);
    counting_start(-1);
    Cohort* result = cohort_fread(dest, cut);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    assert(result == NULL && outstanding == 0);
    cohort_destroy(dest);
    fclose(cut);
  }
  free(content);
  fclose(stream);
  cohort_destroy(source);
}

int main(void) {
  test_create_add();
  test_copy();
  test_set_scale();
  test_to_string();
  test_read();
  return EXIT_SUCCESS;
}
