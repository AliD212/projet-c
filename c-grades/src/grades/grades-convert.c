/**
 * @file       grades/grades-convert.c
 * @brief      Application converting a cohort between CSV and binary formats.
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 *
 * Usage: `grades-convert grades.csv grades.dat` or
 * `grades-convert grades.dat grades.csv`
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "grades/cohort.h"
#include "grades/csv.h"
#include "grades/grades.h"

#include "grades/app-utils.h"

/** Reads a cohort in the binary format, reporting the error. */
static Cohort* load_binary(const char* program, const char* path) {
  FILE* stream = open_input(program, path, "rb");
  if (stream == NULL) {
    return NULL;
  }
  Cohort* cohort = cohort_create_default();
  if (cohort == NULL) {
    report_error(program, "out of memory");
  } else if (cohort_fread(cohort, stream) == NULL) {
    report_error(program, "%s: invalid binary file", path);
    cohort_destroy(cohort);
    cohort = NULL;
  }
  (void)close_stream(program, path, stream);
  return cohort;
}

/** Writes a cohort in the binary format, reporting the error. */
static bool save_binary(const char* program, const Cohort* cohort,
                        const char* path) {
  FILE* stream = open_output(program, path, "wb");
  if (stream == NULL) {
    return false;
  }
  bool written = cohort_fwrite(cohort, stream) != NULL;
  if (!written) {
    report_error(program, "cannot write '%s'", path);
  }
  return close_stream(program, path, stream) && written;
}

/** Writes a cohort in the CSV format, reporting the error. */
static bool save_csv(const char* program, const Cohort* cohort,
                     const char* path) {
  FILE* stream = open_output(program, path, "w");
  if (stream == NULL) {
    return false;
  }
  bool written = csv_write_cohort(cohort, stream, false) != NULL;
  if (!written) {
    report_error(program, "cannot write '%s'", path);
  }
  return close_stream(program, path, stream) && written;
}

int main(int argc, char** argv) {
  if (argc != 3) {
    (void)fprintf(stderr,
                  "Usage: %s input output\n"
                  "Converts between the CSV format and the binary format "
                  "(extension .dat). The format of the output is given by "
                  "its extension; the input is read in the other format "
                  "unless its own extension is .csv or .dat.\n",
                  argv[0]);
    return EXIT_USAGE;
  }
  bool output_binary = has_extension(argv[2], ".dat");
  if (!output_binary && !has_extension(argv[2], ".csv")) {
    report_error(argv[0], "the extension of '%s' must be .csv or .dat",
                 argv[2]);
    return EXIT_USAGE;
  }
  bool input_binary = !output_binary;
  if (has_extension(argv[1], ".dat")) {
    input_binary = true;
  } else if (has_extension(argv[1], ".csv")) {
    input_binary = false;
  }
  int status = EXIT_FAILURE;
  grades_init();
  Cohort* cohort =
      input_binary ? load_binary(argv[0], argv[1]) : load_csv(argv[0], argv[1]);
  if (cohort != NULL) {
    bool saved = output_binary ? save_binary(argv[0], cohort, argv[2])
                               : save_csv(argv[0], cohort, argv[2]);
    status = saved ? EXIT_SUCCESS : EXIT_FAILURE;
  }
  cohort_destroy(cohort);
  grades_finish();
  return status;
}
