/**
 * @file       grades/app-utils.h
 * @brief      Helpers shared by the applications (internal, not installed).
 * @author     The c-grades team
 * @date       2026
 * @copyright  BSD 3-Clause License
 */
#ifndef GRADES_APP_UTILS_H_
#define GRADES_APP_UTILS_H_

#include <stdbool.h>
#include <stdio.h>

#include "grades/cohort.h"

/** Exit status for a wrong command line. */
#define EXIT_USAGE 2

/** Prints `program: message` on the standard error stream. */
extern void report_error(const char* program, const char* format, ...);

/** Tells if `path` ends with `extension` (case is ignored). */
extern bool has_extension(const char* path, const char* extension);

/**
 * Opens a file for reading ("-" is the standard input), reporting the error.
 *
 * @return the stream, or `NULL` on failure
 */
extern FILE* open_input(const char* program, const char* path,
                        const char* mode);

/**
 * Opens a file for writing ("-" is the standard output), reporting the error.
 *
 * @return the stream, or `NULL` on failure
 */
extern FILE* open_output(const char* program, const char* path,
                         const char* mode);

/**
 * Loads a cohort from a CSV file, reporting the error.
 *
 * @return the cohort, or `NULL` on failure
 */
extern Cohort* load_csv(const char* program, const char* path);

/**
 * Closes a stream opened by open_input or open_output (the standard streams
 * are kept open). Reports an error if closing fails.
 *
 * @return `true` on success
 */
extern bool close_stream(const char* program, const char* path, FILE* stream);

#endif  // GRADES_APP_UTILS_H_
