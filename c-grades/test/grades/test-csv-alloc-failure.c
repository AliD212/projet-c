/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Makes each allocation fail while reading a CSV file: the reading must fail
 * with a message and leak nothing.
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
#include "grades/csv.h"
#include "grades/scale.h"

#include "test-support.inc"

static void test_cohort(const char* name) {
  for (int64_t fail = 0;; fail++) {
    FILE* stream = open_data(name);
    char error[256] = "";
    counting_start(fail);
    Cohort* cohort = csv_read_cohort(stream, error, sizeof(error));
    cohort_destroy(cohort);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    fclose(stream);
    assert(outstanding == 0);
    if (!failure_happened) {
      assert(cohort != NULL);
      return;
    }
    assert(cohort == NULL);
    assert(strstr(error, "out of memory") != NULL);
    assert(fail < 2000);
  }
}

static void test_scale(void) {
  for (int64_t fail = 0;; fail++) {
    FILE* stream = open_data("valid/grades.csv");
    char error[256] = "";
    counting_start(fail);
    Scale* scale = csv_read_scale(stream, error, sizeof(error));
    scale_destroy(scale);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    fclose(stream);
    assert(outstanding == 0);
    if (!failure_happened) {
      assert(scale != NULL);
      return;
    }
    assert(scale == NULL && strstr(error, "out of memory") != NULL);
  }
}

/** The errors of format also leak nothing, whatever the allocator. */
static void test_invalid_files(void) {
  const char* files[] = {"invalid/grade-above-20.csv",
                         "invalid/inconsistent-student-short.csv",
                         "invalid/negative-coefficient.csv",
                         "invalid/max-weight-zero.csv",
                         "invalid/empty-file.csv",
                         "invalid/only-header.csv"};
  for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
    FILE* stream = open_data(files[i]);
    counting_start(-1);
    assert(csv_read_cohort(stream, NULL, 0) == NULL);
    int64_t outstanding = counting_outstanding();
    counting_stop();
    fclose(stream);
    assert(outstanding == 0);
  }
}

int main(void) {
  test_cohort("valid/grades.csv");
  test_cohort("valid/absent-grades.csv");
  test_cohort("valid/many-columns.csv");
  test_scale();
  test_invalid_files();
  return EXIT_SUCCESS;
}
