/**
 * @file       grades/grades-display.c
 * @brief      Application displaying the grades kept for a student.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Usage: `grades-display grades.csv 21000001`
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "grades/cohort.h"
#include "grades/grades.h"
#include "grades/student.h"

#include "grades/app-utils.h"

int main(int argc, char** argv) {
  if (argc != 3) {
    (void)fprintf(stderr,
                  "Usage: %s grades.csv student-number\n"
                  "Displays the grades kept in the average of a student, "
                  "with their coefficients.\n",
                  argv[0]);
    return EXIT_USAGE;
  }
  int status = EXIT_FAILURE;
  grades_init();
  Cohort* cohort = load_csv(argv[0], argv[1]);
  if (cohort != NULL) {
    const Student* student = cohort_find(cohort, argv[2]);
    if (student == NULL) {
      report_error(argv[0], "student '%s' not found in '%s'", argv[2], argv[1]);
    } else {
      const char* text =
          student_to_string_kept(student, cohort_get_scale(cohort));
      if (text == NULL) {
        report_error(argv[0], "out of memory");
      } else if (printf("%s\n", text) > 0 && fflush(stdout) == 0) {
        status = EXIT_SUCCESS;
      } else {
        report_error(argv[0], "cannot write the result");
      }
    }
  }
  cohort_destroy(cohort);
  grades_finish();
  return status;
}
