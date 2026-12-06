/**
 * @file       grades/grades-average.c
 * @brief      Application computing the average of every student of a CSV file.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Usage: `grades-average grades.csv average.csv`
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "grades/cohort.h"
#include "grades/csv.h"
#include "grades/grades.h"

#include "grades/app-utils.h"

int main(int argc, char** argv) {
  if (argc != 3) {
    (void)fprintf(stderr,
                  "Usage: %s input.csv output.csv\n"
                  "Writes input.csv in output.csv with the average of each "
                  "student in the last column ('-' is the standard "
                  "input/output).\n",
                  argv[0]);
    return EXIT_USAGE;
  }
  int status = EXIT_FAILURE;
  grades_init();
  Cohort* cohort = load_csv(argv[0], argv[1]);
  if (cohort != NULL) {
    // The whole input is read before the output is opened: the output may
    // safely be the input file, and nothing is written if the input is wrong.
    FILE* output = open_output(argv[0], argv[2], "w");
    if (output != NULL) {
      bool written = csv_write_cohort(cohort, output, true) != NULL;
      if (!written) {
        report_error(argv[0], "cannot write '%s'", argv[2]);
      }
      if (close_stream(argv[0], argv[2], output) && written) {
        status = EXIT_SUCCESS;
      }
    }
  }
  cohort_destroy(cohort);
  grades_finish();
  return status;
}
