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
#include "grades/student.h"

#include "test-support.inc"

static const double grades[] = {12, STUDENT_ABSENT, 14.5, 16};

static void test_create(void) {
  for (int64_t fail = 0;; fail++) {
    counting_start(fail);
    Student* full = student_create_full("1", 4, grades);
    Student* empty = student_create("2", 4);
    Student* clone = full == NULL ? NULL : student_clone(full);
    student_destroy(clone);
    student_destroy(empty);
    student_destroy(full);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    assert(outstanding == 0);
    if (!failure_happened) {
      assert(full != NULL && empty != NULL && clone != NULL);
      return;
    }
    assert(fail < 100);
  }
}

static void test_copy_fill_set(void) {
  Student* source = student_create_full("source", 4, grades);
  for (int64_t fail = 0;; fail++) {
    Student* dest = student_create("dest", 2);
    Student* backup = student_clone(dest);
    counting_start(fail);
    Student* copied = student_copy(dest, source);
    counting_stop();
    if (failure_happened) {
      assert(copied == NULL && student_equals(dest, backup));
    } else {
      assert(copied == dest && student_equals(dest, source));
    }
    student_destroy(dest);
    student_destroy(backup);
    if (!failure_happened) {
      break;
    }
  }
  for (int64_t fail = 0;; fail++) {
    Student* dest = student_create("dest", 2);
    Student* backup = student_clone(dest);
    counting_start(fail);
    Student* filled = student_fill_full(dest, "new", 4, grades);
    counting_stop();
    if (failure_happened) {
      assert(filled == NULL && student_equals(dest, backup));
    } else {
      assert(filled == dest);
    }
    student_destroy(dest);
    student_destroy(backup);
    if (!failure_happened) {
      break;
    }
  }
  Student* dest = student_create("dest", 2);
  counting_start(0);
  assert(student_set_id(dest, "other") == NULL);
  counting_stop();
  assert(strcmp(student_get_id(dest), "dest") == 0);
  student_destroy(dest);
  student_destroy(source);
}

static void test_to_string(void) {
  const char* labels[] = {"A", "B", "C", "D"};
  const double coefficients[] = {1, 1, 1, 1};
  Scale* scale = scale_create_full(4, labels, coefficients, 3);
  Student* student = student_create_full("1", 4, grades);
  student_init();
  counting_start(0);
  assert(student_to_string(student) == NULL);
  counting_stop();
  assert(student_to_string(student) != NULL);
  for (int64_t fail = 0; fail < 4; fail++) {
    counting_start(fail);
    (void)student_to_string_kept(student, scale);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    /* only the persistent buffer of the module may remain */
    assert(outstanding <= 2);
  }
  student_finish();
  student_destroy(student);
  scale_destroy(scale);
}

static void test_read(void) {
  Student* source = student_create_full("source", 4, grades);
  FILE* stream = tmpfile();
  student_fwrite(source, stream);
  for (int64_t fail = 0;; fail++) {
    rewind(stream);
    Student* dest = student_create("dest", 2);
    Student* backup = student_clone(dest);
    counting_start(fail);
    Student* read = student_fread(dest, stream);
    counting_stop();
    if (failure_happened) {
      assert(read == NULL && student_equals(dest, backup));
    } else {
      assert(read == dest && student_equals(dest, source));
    }
    student_destroy(dest);
    student_destroy(backup);
    if (!failure_happened) {
      break;
    }
  }
  fclose(stream);
  student_destroy(source);
}

int main(void) {
  test_create();
  test_copy_fill_set();
  test_to_string();
  test_read();
  return EXIT_SUCCESS;
}
