/**
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */

#include "grades/app-utils.h"

#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grades/cohort.h"
#include "grades/csv.h"

/** Prints `program: message` on the standard error stream. */
void report_error(const char* program, const char* format, ...) {
  va_list arguments;
  (void)fprintf(stderr, "%s: ", program);
  va_start(arguments, format);
  // Flawfinder: ignore (the format is given by the callers, as literals)
  (void)vfprintf(stderr, format, arguments);
  va_end(arguments);
  (void)fputc('\n', stderr);
}

/** Tells if `path` ends with `extension` (case is ignored). */
bool has_extension(const char* path, const char* extension) {
  size_t path_length = strlen(path);
  size_t extension_length = strlen(extension);
  if (path_length < extension_length) {
    return false;
  }
  const char* end = path + path_length - extension_length;
  for (size_t i = 0; i < extension_length; i++) {
    char a = end[i];
    char b = extension[i];
    if (a >= 'A' && a <= 'Z') {
      a = (char)(a - 'A' + 'a');
    }
    if (a != b) {
      return false;
    }
  }
  return true;
}

/**
 * Opens a file for reading ("-" is the standard input), reporting the error.
 *
 * @return the stream, or `NULL` on failure
 */
FILE* open_input(const char* program, const char* path, const char* mode) {
  if (strcmp(path, "-") == 0) {
    return stdin;
  }
  FILE* stream = fopen(path, mode);
  if (stream == NULL) {
    report_error(program, "cannot open '%s' for reading: %s", path,
                 strerror(errno));
  }
  return stream;
}

/**
 * Opens a file for writing ("-" is the standard output), reporting the error.
 *
 * @return the stream, or `NULL` on failure
 */
FILE* open_output(const char* program, const char* path, const char* mode) {
  if (strcmp(path, "-") == 0) {
    return stdout;
  }
  FILE* stream = fopen(path, mode);
  if (stream == NULL) {
    report_error(program, "cannot open '%s' for writing: %s", path,
                 strerror(errno));
  }
  return stream;
}

/**
 * Closes a stream opened by open_input or open_output (the standard streams
 * are kept open). Reports an error if closing fails.
 *
 * @return `true` on success
 */
bool close_stream(const char* program, const char* path, FILE* stream) {
  if (stream == stdin || stream == stdout) {
    return fflush(stream) == 0 || stream == stdin;
  }
  if (fclose(stream) != 0) {
    report_error(program, "cannot write '%s': %s", path, strerror(errno));
    return false;
  }
  return true;
}

/**
 * Loads a cohort from a CSV file, reporting the error.
 *
 * @return the cohort, or `NULL` on failure
 */
Cohort* load_csv(const char* program, const char* path) {
  FILE* stream = open_input(program, path, "r");
  if (stream == NULL) {
    return NULL;
  }
  char error[512];
  Cohort* cohort = csv_read_cohort(stream, error, sizeof(error));
  if (cohort == NULL) {
    report_error(program, "%s: %s", path, error);
  }
  (void)close_stream(program, path, stream);
  return cohort;
}
