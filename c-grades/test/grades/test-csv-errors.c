/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Every invalid file is refused with a message that tells where and why.
 */

#include <inttypes.h>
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

#include "test-support.inc"

typedef struct {
  const char* file;
  const char* message; /* a part of the expected message */
} Case;

static const Case cases[] = {
    {"empty-file.csv", "file is empty"},
    {"only-header.csv", "second line (coefficients) is missing"},
    {"too-few-columns.csv", "line 1: found 2 column"},
    {"inconsistent-header-coefficients.csv",
     "line 2: inconsistent number of columns (found 5, expected 6)"},
    {"inconsistent-student-short.csv",
     "line 3: inconsistent number of columns (found 5, expected 6)"},
    {"inconsistent-student-long.csv",
     "line 3: inconsistent number of columns (found 7, expected 6)"},
    {"negative-coefficient.csv",
     "line 2, column 3 (CC2): the coefficient must be strictly positive"},
    {"zero-coefficient.csv",
     "line 2, column 3 (CC2): the coefficient must be strictly positive"},
    {"coefficient-not-number.csv", "the coefficient 'abc' is not a number"},
    {"empty-coefficient.csv", "line 2, column 3 (CC2)"},
    {"grade-above-20.csv",
     "line 3, column 4 (Exam): the grade '20.01' is outside [0, 20]"},
    {"grade-negative.csv", "the grade '-0.5' is outside [0, 20]"},
    {"grade-not-number.csv", "the grade 'fourteen' is not a number"},
    {"grade-nan.csv", "the grade 'nan' is not a number"},
    {"grade-decimal-comma.csv", "the grade '14.5x' is not a number"},
    {"max-weight-negative.csv",
     "line 2, column 6: the maximal weight must be strictly positive"},
    {"max-weight-zero.csv", "the maximal weight must be strictly positive"},
    {"max-weight-not-number.csv", "the maximal weight 'six' is not a number"},
    {"max-weight-missing.csv", "the maximal weight '' is not a number"},
    {"binary-garbage.csv", "not a text file"},
};

int main(void) {
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char name[128];
    snprintf(name, sizeof(name), "invalid/%s", cases[i].file);
    FILE* stream = open_data(name);
    char error[512];
    snprintf(error, sizeof(error), "%s", "not modified");
    counting_start(-1);
    Cohort* cohort = csv_read_cohort(stream, error, sizeof(error));
    int64_t outstanding = counting_outstanding();
    counting_stop();
    fclose(stream);
    if (cohort != NULL || strstr(error, cases[i].message) == NULL ||
        outstanding != 0) {
      fprintf(stderr, "%s: unexpected result (%s) leak=%" PRId64 "\n", name,
              cohort == NULL ? error : "accepted", outstanding);
      return EXIT_FAILURE;
    }
    /* the message is optional, and truncated to the buffer */
    stream = open_data(name);
    assert(csv_read_cohort(stream, NULL, 0) == NULL);
    rewind(stream);
    char tiny[8];
    assert(csv_read_cohort(stream, tiny, sizeof(tiny)) == NULL);
    assert(strlen(tiny) == sizeof(tiny) - 1);
    fclose(stream);
  }
  return EXIT_SUCCESS;
}
